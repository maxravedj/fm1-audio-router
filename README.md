<h1 align="center">FM-1 Audio Router</h1>

<p align="center">
  USB audio interface and Bluetooth audio receiver firmware for M-VAVE FM-1
</p>

<p align="center">
  <img src="assets/github/mixer.png" width="240" height="240" alt="Mixer screenshot">
  <img src="assets/github/waveforms.png" width="240" height="240" alt="Waveforms screenshot">
  <img src="assets/github/spectrum.png" width="240" height="240" alt="Spectrum screenshot">
  <img src="assets/github/eq.png" width="240" height="240" alt="EQ screenshot">
  <img src="assets/github/limiter.png" width="240" height="240" alt="Peak limiter screenshot">
</p>

<p align="center">
  <a href="https://github.com/maxravedj/fm1-audio-router/actions/workflows/firmware.yml"><img src="https://img.shields.io/github/actions/workflow/status/maxravedj/fm1-audio-router/firmware.yml?label=build" alt="build"></a>
  <a href="https://github.com/maxravedj/fm1-audio-router/releases/latest"><img src="https://img.shields.io/github/v/tag/maxravedj/fm1-audio-router?label=version&amp;color=blue" alt="version"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/maxravedj/fm1-audio-router" alt="License"></a>
</p>

# Features
- 2in/2out 16/44100 USB audio interface
- Bluetooth multipoint receiver with SBC, AAC, aptX, aptX HD and LDAC support
- FX chain of 5-band parametric EQ and dynamics (Peak Limiter or LM-Maximizer), with 8 independent presets for each processor
- Mixer
- MIDI controller functionality
- 4 visualizers: meters, waveforms, 40-band spectrum and vectorscope

# Installation
1. Flash m-bootloader with [M-Flasher](https://github.com/jvitkauskas/m-flasher)
2. Turn off FM-1 and turn on while holding **REC** button
3. Flash [latest firmware](https://github.com/maxravedj/fm1-audio-router/releases/latest/download/fm1-audio-router-v0.7.1.fwsc) with M-Flasher

See additional [installation instructions](docs/INSTALL.md)

# Usage and controls
### USB audio
Plug your FM-1 to computer and it should be deteceted as class compliant 2in/2out audio interface. Incoming audio will be played through speaker or headphones output. You can send audio back to computer using USB OUT feature to have loopback or pass incoming bluetooth audio feed, raw or post-FX.

### Bluetooth
Enable bluetooth in settings and hold **OCT+** to enter or exit pairing mode. BT badge in status bar is yellow during pairing mode.
Connect up to two devices; the last device to start playback takes over and pauses the previous one.

### FX chain
Hold **FX** button to enable or disable FX chain. Press **SEL** on specific FX screen to bypass that FX
- EQ: use **SELECT** to cycle through five bands and post-EQ gain, **ALGORITHM** to select filter type, **K1** for frequency, **K2** for gain or slope, **K3** for Q or resonance
- Dynamics: choose Peak Limiter or the LoudMax-inspired LM-Maximizer in Settings. Peak Limiter uses **K1** for input gain, **K2** for release and **K3** for ceiling. LM-Maximizer uses **K1** for threshold and **K3** for ceiling, with automatic release; **K2** is unused.

Use **PRESETS** knob to scroll presets. EQ, Peak Limiter and LM-Maximizer each have 8 independent slots; Dynamics bypass is shared between its two modes. Use **SAVE** to store changes to the current preset. See [dynamics details](docs/DYNAMICS.md).

### Mixer
Press **GLO** to open mixer. Use **K1**-**K3** to trim volumes on inputs and USB output. Use **MASTER** knob to control Master volume. Press **PLAY/STOP** to mute Master (works on any screen).
Use **F3**/**G3**/**A3**/**B3** to mute and **F4**/**G4**/**A4**/**B4** to solo.

### Settings
Press **EDIT** to open settings, use **SELECT** to scroll, **ALGORITHM** to change parameters and **SAVE** to save and apply settings.
- Bluetooth: enable/disable bluetooth
- Bluetooth codecs: **SEL** opens a checklist; **SELECT** scrolls, **SEL** toggles, **OCT−** cancels and **OCT+** confirms the draft. Press **SAVE** in Settings to apply it.
- Waveform auto scale: automatically fit the selected USB IN, BT IN, USB OUT or MASTER waveform to the display.
- USB OUT: send audio back to USB, select source here.

### MIDI controller
Enable MIDI in settings.
With USB connected, press **REC** to enter or leave MIDI mode. Encoders send absolute CCs (0–127) with gentle acceleration; keys send notes. **OCT−/OCT+** shift up to three octaves; press both to reset. Leaving MIDI saves encoder positions and octave shift for the next boot. **MASTER** keeps controlling audio.

### Visualizers
Press **HOME** to open visualizers screen and cycle through different visualizers.
 - Meters: **SELECT** chooses a source for the stereo meter, peak and RMS readings
 - Waveforms: **SELECT** knob scrolls through audio sources to visualize, use **K1** to choose window size
 - Spectrum: **SELECT** for source, **K1** and **K2** for minimum and maximum displayed dB, **K3** controls decay rate
 - Vectorscope: **SELECT** for source; mono is vertical and out-of-phase stereo spreads horizontally. Change Vectorscope color in Settings.

AAC uses meters during playback to free decoder memory. LDAC supports stereo 44.1/48 kHz; spectrum yields memory first, and waveforms/vectorscope remain available when SRAM allows.

## Other usefull stuff

[Controls](docs/CONTROLS.md) · [Build, tests and releases](docs/BUILD.md) ·
[Architecture](docs/ARCHITECTURE.md) · [Debugging](DEBUG.md)

Built on fm1-base and felucca-bsp. See [credits](CREDITS.md) and
[licensing](LICENSING.md). Host tests cover DSP, protocols and UI behavior;
hardware RF interoperability, sound quality and CPU headroom need device checks.
