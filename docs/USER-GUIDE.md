# Verbal Sample 0.1.1 — User guide

## Compatibility

- MPC Sample, Melodee **0.11.0**. This first build needs device testing.
- ARM64 VST2 **audio effect**, two inputs and two outputs. Select it in a track's effect chain, not as the track's plugin instrument.
- Existing Melodee installation required; the package makes no system changes.
- Stock Sample firmware's six-control Knob FX host cannot provide this interface.

## Installation

Download the ARM64 package from this repository's v0.1.1 prerelease. Extract it and copy **Verbal Sample** to `Melodee/Plugins` on the card. Keep its `.so` and `.sample-pages.json` files together. Melodee scans subfolders. Use the extracted folder for this first build, rather than relying on automatic ZIP installation.

To remove it, remove the effect from its track, save the project, stop Melodee and delete that folder. Existing Live III Verbal installations and projects are unaffected.

## Input-routing correction — 2026-12-02

The first release guide incorrectly directed the live microphone through an Audio track's effect chain. Melodee 0.11.0 monitors that source into the master after the individual track chains. Selecting Mic on that Audio track therefore does not supply live input to Verbal there. A recorded take can play through the track's effects, but the live monitoring path is different.

The source exposes a microphone return on **MIDI tracks** that does pass through their track effects. The steps below describe that existing route. They are source-verified and still require an MPC Sample test. A true Plugin instrument track with Mic as its source needs a host extension; simply changing Verbal's instrument flag will not work.

## Hear your voice through the existing effect build

1. Connect headphones.
2. Select an empty track using **PAD BANK + pad**. Choose **MIDI** and push the main encoder. An external MIDI synth is not required for this audio-return use; avoid routing note output to external gear unnecessarily.
3. On the MIDI track's Stage press **B3 EDIT**, then **B2 MAP**, turn to **Audio** and push. Set **K1 INPUT → Mic**, **K2 MONITOR → On**, and a moderate **K3 LEVEL**.
4. Open **that same MIDI track's FX chain** (its FX page in Stage). Choose an empty slot, open the effect picker and select **Plugin**, then `VerbalSample.so` in `Melodee/Plugins/Verbal Sample`. Do not put Verbal on an unrelated effect bus.
5. The plugin draws a compact view below the effect slots. **Push the encoder once** to open Melodee's full plugin page. **Push again** to open Verbal's selected INPUT page.
6. K1–K3 now adjust the three displayed parameters. If a pot has not picked up its stored value yet, a small coloured pickup dot shows its current position outside the knob. Turn toward the displayed value until it engages.
7. Sing or hum a clear held note. The note readout, input meter and keyboard should respond. Avoid speaker bleed into the microphone.
8. Press **B3** to return from the full page to Melodee's effect chain. B1–B3 retain Melodee's labelled actions.

If no sound arrives: verify the MIDI track's AUDIO return input/monitor/level, track mute/level, FX bypass and the plugin's Input channel. If Mic says IN USE, release rear-input use on other tracks/loops first. LEFT is the default; try STEREO for an unfamiliar source. Set Mixer Mix to 0% VOX for synth only and raise Level moderately. Then adjust Gate and Conf only if the input is too quiet or noisy.

## Pages and navigation

The main encoder browses the page selector; push confirms. While editing, pushing returns to the selector. Turning the encoder while editing also opens the selector. Minus/Plus select pages when Melodee forwards them to the screen. K1–K3 are deliberately unbound while the selector is open.

**B1 = previous / B2 = confirm / B3 = next cannot be assigned by this SDK version.** The SDK explicitly reserves the host's three soft keys. No firmware patch is installed to intercept them.

| Page | K1 | K2 | K3 |
|---|---|---|---|
| Input | Input Gain | Gate | Confidence |
| Tracking | Fast / Normal / Stable | Stability | Octave |
| Scale | Custom Root | Custom Scale | Chord |
| Key | Key preset / Custom | Pitch Snap / Free | Input channel |
| Oscillator 1 | Sound | Synth Level | Expression |
| Oscillator 2 | Sound | Octave | Blend |
| Tone and Tune | Tone cutoff | Oscillator 2 detune | Glide |
| Envelope | Attack | Release | Expression |
| Mixer | Synth/Voice Mix | Voice Level | Synth Level |

- To use **Custom Root / Scale**, adjust those controls; Key then becomes CUSTOM. A Key preset overrides the custom scale. CHROM allows every semitone; FREE disables pitch snapping. Pitch FREE retains continuous tracking rather than snapping it.
- Chord defaults to **MONO**. Other choices generate harmonies from a single sung root; this is not polyphonic voice recognition. Both oscillators follow all generated chord tones.
- Oscillator 2 Blend defaults to **0** (off). Raise it to hear the second oscillator. Octave ranges −2 to +2; Detune ranges −50 to +50 cents. Blending is normalized to limit level jumps; it does not promise equal perceived loudness for all sounds.
- Mix **0% VOX** gives synth only; **100% VOX** gives microphone only. Voice Level controls that dry path. To mute all plugin audio set both Synth Level and Voice Level to zero. There is no misleading MIDI Only switch because this host path cannot record generated notes.
- INPUT GAIN is plugin gain, separate from Melodee's input gain. The meter displays the detector input after plugin gain, approximately −60 to 0 dBFS, green to amber/red. Reduce gain if it reaches red.
- Start with **Fast**. Increase Stability only as needed: it trades responsiveness for rejection of unstable transitions. Filtering cannot perfectly distinguish every sung attack from a pitch error.
- The highlighted keyboard shows chord pitch classes across one octave. The readout above gives the detected root's actual octave.

## Recording and saving

Save the Melodee project normally to retain plugin parameters. The adapter implements a versioned plugin state chunk; it does not read or overwrite the Live III plugin's chunks. If you record the Audio track using Melodee's normal SEQ RECORD + PLAY, the take is an audio recording. **It does not become an editable MIDI pattern.**

Offline analysis, a progress bar, timing correction and automatic note insertion are a separate future host-integration task. The SDK used here exposes screen drawing, controls and parameter pages, not track enumeration or pattern writes.

## Device check for this first build

Please check loading, microphone monitoring, page selection, pickup on all three pots, oscillator 2, chord playback, project save/reload and stable audio with your other tracks running. The supplied report contains desktop/ABI tests; it cannot substitute for this hardware check.

Melodee reference: [0.11.0 audio tracks](https://github.com/keremimo/melodee-sample/blob/v0.11.0/docs/guide/audio-tracks.md), [0.11.0 plugin screens](https://github.com/keremimo/melodee-sample/blob/v0.11.0/docs/guide/plug-ins.md#a-plug-ins-own-screen).
