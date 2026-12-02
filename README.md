# Verbal Sample 0.1.1

A microphone-controlled, two-oscillator synth effect for **Akai MPC Sample running Melodee 0.11.0**. Based on [Verbal 0.2.1](https://github.com/MartialsArt82/Verbal), with a native 320 × 218 display page, a compact effect-chain view and controls for the Sample's three pots.

**Experimental first build. Built for ARM64 and tested offline; not yet tested on an MPC Sample.** This is a separate project. The existing Live III Verbal plugin is unchanged.

[Download the test build](https://github.com/MartialsArt82/verbal-sample/releases/tag/v0.1.1) · [User guide](docs/USER-GUIDE.md) · [Test report](docs/TEST-REPORT.md)

![Actual plugin screen renders](preview/all-pages.png)

These images come from the plugin's real screen callback, with a synthetic A3 input. They are desktop renders, not photographs of the device. Melodee draws its own B1–B3 header above the plugin.

## Included

- Verbal's monophonic singing/humming detector, Fast / Normal / Stable tracking, gate, confidence and stability.
- Scale correction, octave shift and chord generation. Sing one note at a time; chords are generated from that root.
- Eight oscillator sounds, plus a second oscillator with its own sound, octave, detune and blend. Oscillator 2 starts at zero blend to preserve the original sound.
- Tone, glide, attack, release, expression, synth level, microphone gain and synth/voice mix.
- Nine pages, live input meter, detected note and chord-tone keyboard highlights.
- Host parameter and project/preset chunk persistence. Independent instances; no shared patch files or ALSA ports.
- A dedicated ARM64 Linux VST2 effect (`VbSm`), using the Sample Plugin SDK's own-screen contract. No proprietary VST2 SDK is distributed.

## Important limits

This version plays **its own synth from audio input**. It does **not** create MIDI notes in Melodee tracks, drive a separate instrument track, perform offline cleanup/quantization or add a new recording interface. Melodee 0.11.0's screen SDK has no sequencer-write API; those features require a host extension. There is no hidden MIDI-loopback or transport workaround in this package.

Melodee owns **B1–B3** and does not forward these buttons to plugins. Consequently the requested left / confirm / right layout cannot be assigned to them in an ordinary plugin. Use the **main encoder to browse, encoder push to confirm**, then **K1–K3** to edit the visible parameters. Push again to return to page selection. Minus/Plus also browse where Melodee forwards them. This is an explicit host limitation, not an implemented B1–B3 mapping.

## Input-routing correction

**The original Audio-track live-monitoring instructions were incorrect.** In Melodee 0.11.0 the live Audio-track monitor joins the master after track effects. It does not feed this plugin on that track. A Plugin instrument track also receives cleared audio input, so changing the VST type alone cannot supply the microphone.

The existing host path that explicitly supplies microphone input before track effects is a **MIDI track's AUDIO return**. This is source-verified, not yet tested on hardware. See the corrected guide below. A direct microphone-powered **Plugin instrument track** needs a Melodee host extension; see [Host integration](docs/HOST-INTEGRATION.md).

## Install and start

1. Run **Melodee 0.11.0** on your MPC Sample. Its supported underlying firmware builds are 1.3.0.12, 1.4.0.7 and 1.4.0.8. Verbal Sample does not install or modify Melodee or firmware.
2. Extract `Verbal-Sample-0.1.1-mpc-sample.zip`. Copy the enclosed **Verbal Sample** folder to `Melodee/Plugins/` on the microSD card:
   ```text
   Melodee/Plugins/Verbal Sample/VerbalSample.so
   Melodee/Plugins/Verbal Sample/VerbalSample.sample-pages.json
   ```
3. For the existing effect build, select a **MIDI** track. From its Stage open **B3 EDIT → B2 MAP → Audio** and push the encoder.
4. Set **K1 INPUT → Mic**, **K2 MONITOR → On** and a moderate **K3 LEVEL**. Use headphones. Do not select the rear input on another track/loop at the same time.
5. Open that same track's **FX** chain and add **Plugin → VerbalSample.so** from the folder above. This uses the MIDI track's audio-return route; it does not create MIDI notes. See the corrected [guide](docs/USER-GUIDE.md) and its hardware-test caveat.

No SSH/root commands are needed to copy or use this plugin on an existing Melodee installation. Melodee itself requires its normal Developer Mode/SD-card setup. This build is **not** a stock MPC Sample Knob FX, Live III package or desktop MPC plugin.

## Build and verify

Linux, GCC/G++, Python 3; Zig 0.13.0 for ARM64 and Pillow for preview conversion:

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements-build.txt
scripts/build.sh native
scripts/build.sh aarch64
scripts/test.sh
.venv/bin/python scripts/previews.py
.venv/bin/python scripts/package.py
```

Tests exercise the actual shared-library entry point, microphone-to-synth processing, the screen callbacks, nine pages, parameter mappings, guarded framebuffer strides, state round trips, oscillator 2, silence and pitch at 44.1/48/96 kHz. The adapter adds about **2.9 ms** of buffering; that is additional to detection, Melodee and audio-device latency. Higher stability can still increase detector latency. No hardware latency or CPU-load claim is made.

[Source provenance and SDK contract](THIRD_PARTY.md) · [License](LICENSE)

[Support development on Ko-fi](https://ko-fi.com/paulweigl/tip). No donation UI is included in the plugin.
