First experimental **Verbal Sample 0.1.0** for **MPC Sample running Melodee 0.11.0**, based on Verbal 0.2.1.

This is an **ARM64 audio effect** for the microphone/audio track's FX chain. It plays Verbal's own synth; it is not an instrument-track MIDI recorder.

- Native Sample display: nine pages, live input meter, detected note and chord-tone keyboard.
- Three controls per page on K1–K3, with pot pickup indication.
- Encoder browse / push to confirm. Melodee retains B1–B3; these cannot be reassigned by the current screen SDK.
- Existing voice tracking, scales, generated chords and synth/voice mix.
- Second oscillator with eight sounds, octave, detune and normalized blend. Raise Blend on OSCILLATOR 2 to enable it.
- ARM64 VST2 plugin, fallback parameter pages, English guide, actual screen renders, tests and checksums.

## Install

Extract **Verbal-Sample-0.1.0-mpc-sample.zip** and copy its **Verbal Sample** folder into **Melodee/Plugins/** on the microSD card. Create/select an **Audio** track, choose **Mic** and **Monitor On** on INPUT, then open **B3 → FX** and load `VerbalSample.so` in a Plugin slot. Use headphones. Push the encoder to open the full plugin page, then push to confirm a page; K1–K3 edit it.

The included guide describes installation, all controls, monitoring, troubleshooting and removal. No root/SSH installer is included; an existing Melodee setup is required. This is not a stock Sample Knob FX or Live III package.

## Validation and limits

Native DSP/ABI and ASan/UBSan tests passed; the ARM64 binary was built and its ELF dependencies checked. **Not yet tested on an MPC Sample.** Please test loading, microphone monitoring, pot pickup, oscillator 2 and project save/reload first.

Automatic MIDI-pattern creation, offline pitch cleanup, post-record quantization and separate instrument-track routing are **not included**. They require a Melodee host extension beyond this screen SDK. The original Live III Verbal project is unchanged.

---
[Support development on Ko-fi](https://ko-fi.com/paulweigl/tip)
