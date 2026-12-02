# Verbal Sample 0.2.2 — Validation report

Date: 2026-12-02. Target: Melodee 0.11.0, MPC Sample ARM64.

**Status: desktop tests passed, ARM64 cross-build passed; no physical MPC Sample test yet.**

## Checks performed

- Native GCC/G++ build with `-Wall -Wextra -Werror`.
- ARM64 Linux build with Zig 0.13.0 targeting glibc 2.31. ELF checked as AArch64, with exported `VSTPluginMain`; imported glibc symbol versions are 2.17 / 2.29. Uses libc, libm, libpthread and libdl; no ALSA dependency or separate C++ runtime library.
- AddressSanitizer and UndefinedBehaviorSanitizer integration tests; leak detection disabled in this environment.
- Real shared-object `dlopen` / `VSTPluginMain` / screen-contract discovery, microphone-to-synth processing and destruction.
- Synthetic A3 at 44.1, 48 and 96 kHz with host blocks cycling through 1, 17, 64, 127, 255 and 512 frames. Detected approximately 220.04 Hz at each rate; output finite and bounded.
- Inherited Verbal DSP regression: eight tones from 82.4 to 784 Hz, input selection, noise rejection, silence, enable/disable, waveform changes, scale/octave correction and engine state round trip.
- Oscillator 2 audibly changes rendered samples in the numerical comparison; independent instance defaults remain unchanged; silent release settles to zero.
- Plugin state round trip restores Oscillator 2 and Pitch Free. Malformed size, wrong magic and non-finite/out-of-range parameter inputs are rejected. Custom scale changes and preset changes synchronize the visible Key/Pitch values.
- All nine screen pages map K1–K3 to the intended parameter indices. Encoder browse/confirm and extreme positive/negative deltas tested; no soft-key interception is claimed.
- Guarded framebuffer tests at widths 240/320, heights 96/144/160/218/240 and padded strides: no writes outside visible pixels. Unchanged frames return false. Actual screen callbacks generate preview images.

## Remaining device checks

Load on Melodee 0.11.0, effect-chain input monitoring, full-screen and strip behavior, physical pot pickup, project save/reload, CPU load under a real project, audio-device compatibility and measured end-to-end tracking latency. Synthetic tests do not establish singing accuracy for all voices or prove real-time CPU headroom on the device.

There is no offline-analysis / MIDI-grid recording test because those features are not included. No MPC Sample, firmware, Melodee installation, paid synth or original Verbal installation was modified.

## Instrument variant 0.2.2

The shared object exports a separate VbSi identity and advertises a MIDI synth with no audio input. A native ABI test sends note-on and note-off through the real VST event callback, verifies finite audible output and a release to silence. Both ARM64 variants compile. The new host-native recording workflow is tested in the Melodee fork rather than claimed as a plugin SDK feature.

## Native UI / usability update 0.2.2

Native and ARM64 builds pass. SDK fallback drawing guards, DSP regression, ABI and MIDI note-on/off tests pass; the instrument test also verifies reduced amplitude at Express 0.25x. The integration fork negotiates native controls, supplies the separate microphone monitor, direct track shortcut and eight-octave host keyboard. Physical validation of the new host monitoring/UI remains pending.

## Zero-input crash regression 0.2.2

The supplied crash points to `VerbalInstrument.so+0x2004`, a read through `in[1]` in the old instrument processing adapter. A zero-input instrument is not entitled to access this channel. The new test places Melodee's single dummy input pointer at a readable page boundary and protects the next page. The old native binary fails with SIGSEGV (exit 139); the corrected binary passes the same test and also accepts nullptr inputs. The instrument never inspects the input table; the two-input effect is unchanged. No uploaded crash log or user action history is included in this repository.
