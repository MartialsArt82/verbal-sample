# Verbal Sample 0.2.0 — instrument and effect

Adds **Verbal Instrument**, a MIDI-playable ARM64 synth for Melodee Plugin tracks, alongside the existing microphone effect. Both share the two-oscillator synth engine. The instrument has a separate VbSi identity, 16 synth voices and four native display pages.

For microphone recording directly into a pattern, use the matching custom Melodee Verbal integration build. This feature belongs to the host; installing these plugins alone on unchanged Melodee 0.11.0 does not enable it. See the instrument guide in the ZIP and the linked Melodee integration branch.

Native DSP/ABI and instrument MIDI tests pass. Hardware validation of the instrument and integrated host workflow remains pending. Existing effect VbSm projects and parameter positions are retained. The original Live III Verbal is unchanged.

Extract the ZIP and copy the Verbal Instrument / Verbal Sample folders into Melodee/Plugins. Load the instrument on a Plugin track; load the effect only in an FX chain.

Melodee is the work of **Kerem Kiliç (Ellic Studio)**.

[Support development on Ko-fi](https://ko-fi.com/paulweigl/tip)
