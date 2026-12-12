/* SPDX-License-Identifier: MPL-2.0
 * Original LoudMax-inspired, linked sample-peak maximizer. No plugin code,
 * binary, PCM or empirical release-curve tables are included.
 *
 * The black-box observations underpinning this implementation are described in
 * docs/DYNAMICS.md. Charging/capture is a causal approximation, not a claim of
 * exact LoudMax equivalence. State is per route, fixed-size and audio-owned.
 */
#pragma once
#define LM_LOOK 55u       /* 1.247 ms at the actual ALNK clock. */
#define LM_BUCKET 90u     /* Non-extending peak admission window, about 2.05 ms. */
#define LM_HOLD 5515u     /* Approximately 125 ms. */
#define LM_HOLD_TICKS (LM_HOLD/LM_LOOK)
#define LM_CHARGE_TIME (100u*LM_LOOK)
#define LM_PAUSE (60u*LM_LOOK) /* ~75 ms. */
#define LM_FLOOR 0.45563453f
typedef struct {
    float inverse,target,slope,slew,hold_peak;
    float charge_s,charge_f,medium,history_peak,captured,long_env;
    float held,reference,visible,recent_peak;
    uint32_t bucket,quiet,age,pause,visible_hold;
    uint32_t medium_hold,long_hold; /* In LM_LOOK ticks, not samples. */
    uint32_t tick,middle_age,low_age;
    uint8_t ramping,borrowed,armed,stage;
} lm_state_t;
static void lm_reset(lm_state_t *s)
{
    memset(s,0,sizeof *s);s->inverse=s->target=s->medium=s->long_env=1.0f;
}
/* Keep the slower control clock out of the per-sample processing loop. */
static __attribute__((noinline)) void lm_release_tick(lm_state_t *s,float upcoming)
{
    s->tick=0;s->reference=s->reference>1?s->reference*0.70710678f:0;
    /* The true window peak spans each tick, including below threshold.
     * Track falling peaks quickly (~20 ms) during initial charging,
     * then more slowly (~190 ms) to bridge peaks in sustained audio. */
    float decay=s->age<LM_CHARGE_TIME?0.94f:0.99345833f;
    s->recent_peak=fm_maxf(LM_FLOOR,fm_maxf(upcoming,s->recent_peak*decay));
    if(s->medium_hold)s->medium_hold--;
    else if(!s->pause){
        float target=fm_minf(s->medium,s->recent_peak);
        /* Short gaps between strong hits slow recovery but never stop
         * it. A full quiet interval restores the normal release rate. */
        int gap=s->low_age<LM_PAUSE && upcoming<s->history_peak*0.01024f &&
                s->recent_peak>s->history_peak*0.31622777f;
        float rate=gap?0.000202116f:0.00404232f;
        s->medium=fm_maxf(1,s->medium+(target-s->medium)*rate);
    }
    if(s->long_hold)s->long_hold--;
    /* Stage age advances independently of a quiet input's decay pause. */
    if(s->stage==1 && ++s->middle_age>=398u)s->stage=2;
    if(s->captured && !s->long_hold && !s->pause){
        float floor=fm_maxf(LM_FLOOR,0.16417916f*s->captured);
        if(!s->stage){
            s->long_env=floor+(s->long_env-floor)*0.99595768f;
            if(s->long_env<=0.3572f*s->captured){s->stage=1;s->middle_age=0;}
        }else if(s->stage==1){
            floor=fm_maxf(floor,0.95311287f);
            s->long_env=floor+(s->long_env-floor)*0.99682633f;
        }else s->long_env=fm_maxf(s->long_env*0.99829163f,
            0.95311287f+(s->long_env-0.95311287f)*0.99682633f);
        if(s->long_env<=1.00001f){s->long_env=1;s->captured=0;s->stage=0;}
    }
}

static float lm_gain(lm_state_t *s,float raw,float upcoming)
{
    /* Peak admission never extends an existing bucket for equal/smaller input.
     * Larger peaks may preempt it. This avoids counting every sample as a
     * separate charging event, and bridges short gaps without an audio ring. */
    int admitted=raw>1.0f && ((s->bucket && raw>s->held) || (!s->bucket && raw>=s->reference*0.70710678f));
    if(admitted){
        if(!s->age || raw>s->history_peak*3.16227766f){
            s->charge_s=s->charge_f=0;s->history_peak=raw;s->age=1;s->armed=0;
            /* A larger new transient does not erase an already captured tail. */
        }
        if(s->armed && s->age>=LM_CHARGE_TIME && raw>s->captured){
            s->captured=raw;s->long_env=fm_maxf(s->long_env,s->medium);s->stage=0;s->middle_age=0;
        }
        s->history_peak=fm_maxf(s->history_peak,raw);
        s->held=s->reference=raw;s->bucket=LM_BUCKET;
    }
    if(s->age && s->age<LM_CHARGE_TIME)s->age++;
    if(s->bucket){
        float drive=s->held-LM_FLOOR;
        s->charge_s+=(drive-s->charge_s)*0.0006966904f;
        s->charge_f+=(drive-s->charge_f)*0.0027315006f;
        float charge=LM_FLOOR+0.15153f*drive+0.89648f*s->charge_s-0.04801f*s->charge_f;
        /* Only a charge that reaches the envelope can renew its hold.
         * A quieter passage may still be above threshold indefinitely. */
        if(charge>=s->medium){s->medium=charge;s->medium_hold=LM_HOLD_TICKS;}
        if(charge>=s->history_peak*0.94f)s->armed=1;
        if(s->captured && charge>=s->long_env){s->long_env=charge;s->long_hold=LM_HOLD_TICKS;}
        s->bucket--;
    }else{
        /* Leaking producer history distinguishes closely split bursts from
         * the same total loud duration separated by long quiet intervals. */
        s->charge_s-=s->charge_s*0.00011332691f;s->charge_f-=s->charge_f*0.00011332691f;
        if(s->charge_s<0.01f && s->medium<=1 && !s->captured){s->age=s->armed=0;s->history_peak=0;s->charge_s=s->charge_f=0;}
    }
    /* Require one continuous quiet interval after a hold. Summing separate
     * zero crossings repeatedly froze both gain and hidden recovery. */
    if(raw<s->history_peak*0.01024f){
        if(!s->visible_hold && s->low_age<LM_PAUSE)s->low_age++;
    }else{
        if(s->low_age>=LM_PAUSE && raw<1.0f){
            if(raw>=s->history_peak*0.01455f)s->pause=LM_PAUSE;
            if(s->stage<2 || s->pause){s->visible=s->inverse;s->visible_hold=s->stage<2?LM_HOLD:LM_PAUSE;}
        }
        s->low_age=0;
    }
    if(s->pause)s->pause--;
    if(++s->tick==LM_LOOK)lm_release_tick(s,upcoming);
    /* Inverse-gain lookahead ramp with retained slew for overlapping attacks.
     * A final shared stereo ceiling guard also covers startup/live edits. */
    if(upcoming>s->target+0.000001f && upcoming>s->inverse+0.000001f){
        float requested=(upcoming-s->inverse)*(0.99501706f/LM_LOOK);
        float slope=fm_maxf(requested,fm_maxf(s->slew,s->ramping?s->slope:0));
        s->borrowed=slope>requested*1.001f;s->slope=slope;
        if(!s->borrowed)s->slew=slope;
        s->target=upcoming;s->ramping=1;s->hold_peak=upcoming;
    }
    if(s->ramping || upcoming>=s->inverse-0.000001f)s->quiet=0;
    else if(s->quiet<LM_HOLD+1u)s->quiet++;
    if(s->ramping){
        /* Finish a step that rounds back to the same float. Otherwise the
         * attack keeps resetting quiet and release can never begin. */
        float next=s->inverse+s->slope;
        s->inverse=next>s->inverse?fm_minf(s->target,next):s->target;
        if(s->inverse>=s->target-0.000001f){s->ramping=0;if(s->borrowed)s->slew=s->slope*0.748331f;}
    }else if(upcoming<s->inverse && s->inverse>1.0f){
        unsigned hold=upcoming>=s->hold_peak*0.015625f?2u*(LM_LOOK+1u):
                      upcoming>=s->hold_peak*0.01024f?20u*(LM_LOOK+1u):LM_HOLD;
        float target=fm_maxf(upcoming,fm_maxf(s->medium,s->long_env));
        if(s->quiet>hold)s->inverse+=(target-s->inverse)*0.010451474f;
        s->target=1;
    }
    if(s->visible_hold){s->visible_hold--;s->inverse=fm_maxf(s->inverse,s->visible);}
    s->inverse=fm_maxf(1,s->inverse);
    return 1.0f/s->inverse;
}
