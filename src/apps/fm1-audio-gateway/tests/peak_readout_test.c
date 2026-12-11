/* SPDX-License-Identifier: MPL-2.0 */
#define main gateway_simulator_main
#include "../../../host/plat_host.c"
#undef main
#include <assert.h>
static uint16_t previous[240*58];
static void meter_frame(unsigned ms)
{
    now_ms+=ms;app_loop();app_frame();
}
static void detail_readouts(void)
{
    gateway_mode=GATEWAY_MODE_METERS;
    gateway_monitor=PLAT_MONITOR_USB;
    gateway_view_changed();app_loop();app_frame();
    /* A half-scale signal on one channel is -6.0 dBFS peak and -9.0
     * dBFS stereo RMS. Full-scale anti-phase PCM must not cancel. */
    const uint8_t usb[]={0,64,0,0};
    for(unsigned interval=0;interval<6;interval++){
        for(unsigned i=0;i<2205;i++)usb_input_meter_packet(usb,1,1);
        plat_audio_monitor_bt_sample(-8388608,8388607);
        meter_frame(50);
        if(!interval)assert(gateway_rms_level==1332); /* 50 ms of signal in 300 ms */
    }
    assert(abs((int)gateway_peak_drawn[0]-1440)<=1 && gateway_peak_drawn[1]==1410);
    assert(gateway_rms_bars[0]==540 && !gateway_rms_bars[1]);
    assert(!gateway_meter[1].level && !usb_input_wave_enabled && !usb_spectrum_enabled);
    assert(fb[227*240+22]==swap16(RGB(32,148,55)));
    assert(fb[227*240+81]==swap16(RGB(20,20,20)));

    enc_acc[EN_SELECT]=1;app_input_only();app_loop();app_frame();
    assert(gateway_monitor==PLAT_MONITOR_BT && !gateway_rms_level && !gateway_meter[0].peak);
    for(unsigned interval=0;interval<6;interval++){
        for(unsigned i=0;i<2205;i++)plat_audio_monitor_bt_sample(-8388608,8388607);
        usb_input_meter_packet(usb,1,1);
        meter_frame(50);
    }
    assert(gateway_peak_drawn[0]==1500 && gateway_peak_drawn[1]==1500);
    assert(fb[31*240+37]==swap16(RGB(255,48,48)) && fb[31*240+59]==swap16(RGB(255,48,48)));
    assert(!fb[31*240+23] && !fb[31*240+81] && !fb[34*240+37]);
    for(unsigned i=0;i<5;i++)meter_frame(48);
    assert(gateway_rms_level==1430); /* 60 ms remains, including part of oldest bucket. */
    meter_frame(60);assert(!gateway_rms_level && gateway_meter[0].clip_ms);
    meter_frame(700);assert(!fb[31*240+37] && !fb[31*240+59]);

    enc_acc[EN_SELECT]=1;app_input_only();app_loop();app_frame();
    assert(gateway_monitor==PLAT_MONITOR_OUT);
    int32_t *record=gateway_usb_out_alloc(GATEWAY_USB_LOOP);assert(record);
    gateway_usb_out_apply(record,GATEWAY_USB_LOOP);
    int32_t lr[2*APP_BLOCK];
    for(unsigned i=0;i<APP_BLOCK;i++){lr[2*i]=2097152;lr[2*i+1]=-2097152;}
    for(unsigned interval=0;interval<6;interval++){
        for(unsigned remain=2205;remain;){
            unsigned n=remain>APP_BLOCK?APP_BLOCK:remain;
            app_usb_out_begin(n,1);app_usb_out_usb(lr,n,0);app_usb_out_end(n);
            remain-=n;
        }
        meter_frame(50);
    }
    assert(abs((int)gateway_peak_drawn[0]-1380)<=1 && gateway_peak_drawn[1]==1380);
    for(unsigned y=30;y<228;y++){
        assert(!memcmp(fb+y*240+22,fb+y*240+81,12*sizeof(uint16_t)));
        assert(!memcmp(fb+y*240+37,fb+y*240+59,19*sizeof(uint16_t)));
    }
    uint32_t held=gateway_peak_drawn[0];
    meter_frame(300);
    assert(gateway_peak_drawn[0]==held && !gateway_peak_drawn[1]);
    gateway_usb_out_apply(0,0);

    enc_acc[EN_SELECT]=1;app_input_only();app_loop();app_frame();
    assert(gateway_monitor==PLAT_MONITOR_MASTER);
    /* A half-duty signal yields a further 3 dB drop with missing frames as silence. */
    for(unsigned interval=0;interval<6;interval++){
        for(unsigned remain=1102;remain;){
            unsigned n=remain>APP_BLOCK?APP_BLOCK:remain;
            master_meter_samples(lr,n);remain-=n;
        }
        meter_frame(50);
    }
    assert(abs((int)gateway_peak_drawn[0]-1380)<=1 && gateway_peak_drawn[1]==1349);
    gateway_mode=GATEWAY_MODE_FULL;gateway_view_changed();
    float power[2];master_meter_samples(lr,1);plat_audio_monitor_mean_square(power,0);
    assert(!power[0] && !power[1]);
    puts("PASS: Mode 1 rolling 300-ms stereo RMS from all four PCM taps, partial intervals, silence, selector and peak-only clip indicators");
}
static void label(uint32_t amplitude,const char *expected)
{
    gateway_meter_t m={0};char text[8];gateway_meter_step(&m,amplitude,48);
    gateway_peak_label(text,m.peak);assert(!strcmp(text,expected));
    assert(m.level==gateway_meter_level(amplitude) && m.held==m.level);
}
static void ldac_stream_peaks(void)
{
    btr_host_on=btr_host_connected=btr_host_ldac_ready=1;btr_host_codec=PLAT_BT_CODEC_LDAC;
    gateway_screen=GATEWAY_MAIN;gateway_mode=GATEWAY_MODE_FULL;gateway_monitor=PLAT_MONITOR_BT;
    gateway_view_changed();app_loop();app_frame();
    /* Go through the actual sample producer, snapshot and UI frame, rather
     * than seeding the meter. Both channels are already below the bar floor. */
    for(unsigned cycle=0;cycle<3;cycle++){
        plat_audio_monitor_bt_begin();plat_audio_monitor_bt_sample(100,-1000);
        now_ms+=48;app_loop();app_frame();
        assert(gateway_meter[0].peak==515 && gateway_meter[1].peak==715);
        assert(gateway_peak_drawn[0]==715 && !gateway_meter[1].level);
        gateway_meter_t before[2]={gateway_meter[0],gateway_meter[1]};
        uint32_t meter_ms=gateway_meter_ms,clears=lcd_changes-blits;
        /* CONFIGURED/OPEN/START/SUSPEND all use this main-thread hook before
         * the decoder is joined/reset. A reallocation is not a source change. */
        app_bt_ldac_prepare();app_loop();app_frame();
        assert(gateway_has_wave() && !memcmp(before,gateway_meter,sizeof before));
        assert(gateway_meter_ms==meter_ms && gateway_peak_drawn[0]==715);
        assert(lcd_changes-blits==clears); /* No clear/flash on the same view. */
    }
    /* Silence after a pause follows ordinary hold/decay below -60, without
     * the LDAC workspace transition erasing the remaining numeric peak. */
    for(unsigned i=0;i<6;i++){now_ms+=200;app_loop();app_frame();}
    assert(gateway_meter[1].peak>0 && gateway_meter[1].peak<715);
    for(unsigned i=0;i<35;i++){now_ms+=200;app_loop();app_frame();}
    assert(!gateway_meter[0].peak && !gateway_meter[1].peak);
    /* A fallback still displays the selected source's existing stereo pair. */
    for(unsigned source=0;source<4;source++){
        gateway_monitor=source;btr_host_ldac_ready=0;gateway_view_changed();app_loop();
        assert(gateway_wide_meters());
        gateway_meter_step(&gateway_meter[0],1000,48);
        gateway_meter_step(&gateway_meter[1],100,48);
        gateway_meter_t selected[2]={gateway_meter[0],gateway_meter[1]};
        btr_host_ldac_ready=1;app_loop();assert(gateway_has_wave());
        assert(!memcmp(selected,gateway_meter,sizeof selected));
        btr_host_ldac_ready=0;app_loop();assert(gateway_wide_meters());
        assert(!memcmp(selected,gateway_meter,sizeof selected));
    }
    btr_host_ldac_ready=1;
    btr_host_connected=0;app_loop();app_frame();
    puts("PASS: actual BT producer/snapshot/frame retains quiet peaks across LDAC pause/resume workspace changes, unchanged-view redraw skips clearing, silence holds/decays to --");
}
int main(void)
{
    label(0,"--");label(8388608,"0.0");label(8389,"-60.0");
    label(10000,"-58.5");label(1000,"-78.5");label(100,"-98.5");
    label(10,"-118.5");label(1,"-138.5");
    uint32_t previous_level=0;
    for(uint32_t p=1;p<=8388608;p+=p/100+1){
        gateway_meter_t m={0};gateway_meter_step(&m,p,48);
        double db=20*log10((double)p/8388608);
        assert(fabs((double)((int)m.peak-1500)/10-db)<0.12);
        assert(m.peak>=previous_level && m.peak<=1500);previous_level=m.peak;
        assert(m.level==gateway_meter_level(p) && m.held==m.level);
    }
    gateway_meter_t m={0};gateway_meter_step(&m,100,48);assert(m.peak==515 && !m.held && !m.level);
    gateway_meter_step(&m,0,500);assert(m.peak==515);
    gateway_meter_step(&m,0,500);assert(m.peak==455 && !m.held && !m.level);
    gateway_meter_step(&m,0,5000);assert(!m.peak);
    /* Text must continue updating when the graphical bar/hold stays at zero.
     * Check both footers and every source, using the real render cache. */
    palette_set(APP_PALETTE);now_ms=100;app_init();app_ui_init();
    for(unsigned mode=GATEWAY_MODE_FULL;mode<=GATEWAY_MODE_SPECTRUM;mode++)for(unsigned source=0;source<4;source++){
        gateway_mode=mode;gateway_monitor=source;gateway_view_changed();
        gateway_meter_step(&gateway_meter[0],1,48);gateway_meter_step(&gateway_meter[1],100,48);
        gateway_draw_meter(1);assert(gateway_peak_drawn[0]==515);
        memcpy(previous,fb+182*240,sizeof previous);
        uint16_t key[2]={gateway_meter_drawn[0],gateway_meter_drawn[1]};
        unsigned start=blits;
        gateway_meter_step(&gateway_meter[0],1000,48);gateway_draw_meter(0);
        assert(gateway_peak_drawn[0]==715 && !memcmp(key,gateway_meter_drawn,sizeof key));
        assert(blits==start+1); /* One 48x12 text transfer; no bar redraw. */
        assert(memcmp(previous,fb+182*240,sizeof previous));
        memcpy(previous,fb+182*240,sizeof previous);gateway_draw_meter(1);
        assert(!memcmp(previous,fb+182*240,sizeof previous));
        unsigned before=blits;gateway_draw_meter(0);assert(blits==before);
    }
    /* Shared numeric range also reaches Home-1, Mixer and the limiter. */
    gateway_mode=GATEWAY_MODE_METERS;gateway_view_changed();
    gateway_meter_step(&gateway_meter[0],10,48);gateway_draw_meter(1);assert(gateway_peak_drawn[0]==315);
    gateway_screen=GATEWAY_MIXER;gateway_view_changed();gateway_screenshot_painting=1;
    gateway_meter_step(&gateway_meter[0],10,48);gateway_mixer_draw(1);assert((gateway_mixer_peak_key[0]&65535u)==315);
    gateway_screenshot_painting=0;gateway_screen=GATEWAY_FX;gateway_fx_limiter=1;gateway_view_changed();
    gateway_fx.output_peak[0]=10;gateway_fx_status();assert(gateway_fx_status_drawn[1]==315);
    ldac_stream_peaks();
    gateway_screen=GATEWAY_MAIN;
    detail_readouts();
    assert(!cv_cuts && !cpu_work_depth);
    puts("PASS: numeric peaks below -60 through a 24-bit LSB, accurate/monotonic dB conversion, unchanged bars, hold/decay/silence and live cache updates on both visualizers/all sources, Home-1, Mixer and limiter");
}
