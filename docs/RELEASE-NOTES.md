# Verbal Sample 0.2.2 — zero-input instrument crash fix

Verbal by Paul Weigl, for Melodee by Kerem Kiliç (Ellic Studio).

Fixes the crash while loading/starting Verbal Instrument: the zero-input synth adapter incorrectly inspected a second audio input pointer. Melodee may supply a one-slot dummy input table for an instrument with zero inputs; reading beyond it caused the reported SIGSEGV. The instrument now never reads audio input pointers. The two-input effect retains its normal audio path.

A guarded-memory regression test reproduces the old crash and passes with this correction, alongside MIDI/DSP/state/UI tests. IDs `VbSi`/`VbSm`, 31 parameter positions and project state remain compatible. All native UI, mixer, oscillator and Grid features are retained.

**Firmware 1.4 is not required for this fix.** The integration continues to target MPC Sample base firmware 1.3.0.12 as well as supported 1.4 builds.

For an existing integrated v0.11.0-verbal.2 setup, shut down and replace the `Verbal Instrument` folder under `Melodee/Plugins/` with the one from this ZIP. A complete matching [Melodee SD package](https://github.com/MartialsArt82/melodee-sample/releases/tag/v0.11.0-verbal.3) is also supplied. Installing these plugins alone does not add automatic Grid recording to unmodified Melodee.

Automated native/ARM64 verification does not substitute for checking the correction on the user's physical unit. Keep your working card backup. No firmware flash, SSH or root commands are involved.

[Support development on Ko-fi](https://ko-fi.com/paulweigl/tip)
