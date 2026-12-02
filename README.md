# Verbal Sample 0.2.2

Verbal for **MPC Sample / Melodee**, based on Verbal by Paul Weigl. Two independent ARM64 plugins:

- **Verbal Instrument** (`VbSi`): MIDI-playable, two oscillators, 16 synth voices, four hardware-control pages. In the integrated Melodee fork it uses native Melodee controls and the eight-octave keyboard; other SDK hosts retain the compatibility screen. Load it as the sound of a **Plugin** track.
- **Verbal Sample effect** (`VbSm`): microphone/audio pitch tracking, scales, chords and synth/voice mix. Its existing identity and parameter positions remain unchanged.

[Downloads](https://github.com/MartialsArt82/verbal-sample/releases/tag/v0.2.2) · [Instrument guide](docs/INSTRUMENT-GUIDE.md) · [Effect guide](docs/USER-GUIDE.md)

**Experimental builds; hardware testing pending for the instrument.** The user confirmed the effect's MIDI-track microphone-return route on Melodee 0.11.0. No automatic MIDI recording is added by installing the plugins alone.

The [complete SD package and illustrated handbook](https://github.com/MartialsArt82/melodee-sample/releases/tag/v0.11.0-verbal.3) provide the direct Voice2MIDI track shortcut and voice/synth monitoring.

The [Melodee integration fork](https://github.com/MartialsArt82/melodee-sample/tree/verbal-integration), based on **Melodee by Kerem Kiliç (Ellic Studio)**, supplies the separate native VOICE MIDI recording/analysis page. That host feature is required to sing into the instrument and have notes inserted automatically into its pattern. Unmodified Melodee 0.11.0 still supplies no mic input to ordinary instrument plugins.

## Install

Extract the package and copy the **Verbal Instrument** and/or **Verbal Sample** folders into `Melodee/Plugins/` on the microSD card. The instrument is picked from a Plugin track; the effect is picked in a track effect chain. No root/SSH installer is included.

The earlier Audio-track live-monitor instructions were incorrect: live Audio monitoring bypasses that track's effects. The corrected effect route is a **MIDI** track's **B3 EDIT → B2 MAP → Audio → INPUT Mic / MONITOR On**, followed by **SHIFT + KNOB FX** for that track's effect chain. See the effect guide and [host findings](docs/HOST-INTEGRATION.md).

## Build and test

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements-build.txt
scripts/build.sh native
scripts/build.sh aarch64
scripts/test.sh
.venv/bin/python scripts/previews.py
.venv/bin/python scripts/package.py
```

Both plugin variants build from the same source. Native ABI, MIDI instrument note-on/off, state, detector-rate and guarded screen tests are included. ARM64 output is cross-built with Zig 0.13.0. Tests do not establish device CPU headroom or real singing accuracy.

[License](LICENSE) · [Third-party credits](THIRD_PARTY.md) · [Support on Ko-fi](https://ko-fi.com/paulweigl/tip)
