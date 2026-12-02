# Verbal Instrument 0.2.0

The MIDI-playable instrument variant uses the same Verbal synth sounds and second oscillator as the microphone effect. Its VST2 identity is `VbSi`, independent of effect `VbSm`; both may be installed. It takes MIDI note-on/off, supports chords with up to 16 synth voices and saves its own parameters.

Copy **Verbal Instrument** to `Melodee/Plugins/`, then create a **Plugin** track and load `VerbalInstrument.so`. Play the pads to verify the sound. Encoder browse/push selects pages; K1–K3 edit them. Four pages cover Oscillator 1, Oscillator 2, Tone/Detune/Glide and Attack/Release/Expression. Oscillator 2 Blend starts at zero.

Under unchanged Melodee 0.11.0 this instrument receives MIDI, not microphone audio. The [Melodee Verbal integration branch](https://github.com/MartialsArt82/melodee-sample/tree/verbal-integration) adds a native **VOICE MIDI** recording page: select this instrument track, hold the encoder, choose HERE → VOICE MIDI. The host captures the mic, monitors the instrument from detected notes, analyses after Stop and writes notes to its pattern. This requires the custom host build; installing the instrument alone does not add that function.

The original effect remains available for the source-verified MIDI-track audio return route. See USER-GUIDE.md for that separate effect.

Device validation is required for this first instrument build. Do not infer native voice-to-pattern support from the plugin version or its instrument flag.
