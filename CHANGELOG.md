# Changelog

## 0.2.0 — 2026-12-02

- Add independently identified MIDI instrument with a 16-voice synth and second oscillator. Retain the microphone effect.
- Document the matching native Melodee Voice MIDI host integration separately from vanilla compatibility.


## Documentation correction — 2026-12-02

- Correct the live microphone route: Audio-track monitoring bypasses the track FX; document the MIDI-track AUDIO return and the host work required for a true microphone instrument. Plugin binaries are unchanged.

## 0.1.1 — 2026-12-02

- Improve spacing in the compact effect-strip selector and parameter cards; keep the minimum-height fallback readable.

## 0.1.0 — 2026-12-02

First experimental MPC Sample / Melodee 0.11.0 port, based on Verbal 0.2.1.

- Native Sample own-screen interface with nine parameter pages, K1–K3 pot pickup, encoder browse/confirm, compact effect strip and fallback parameter pages.
- Microphone pitch tracking, scales, generated chords and the existing synth/voice mix.
- Second oscillator: eight sounds, octave, detune and normalized blend, applied to all generated chord tones.
- Separate VbSm plugin identity, project state, independent instances and ARM64 build.
- No ALSA/shared-patch routing, root installer, Melodee modifications or claimed MIDI-pattern recording.
- Native ABI, sanitizer, source-engine regression and framebuffer tests. Hardware validation pending.
