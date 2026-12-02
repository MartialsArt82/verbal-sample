# Direct microphone instrument track: host integration required

Checked against Melodee **v0.11.0** and its pinned ellic-core **b1dd7d6633162a84dfbcac0ff815bb4f646f1b64** on 2026-12-02. No host code or firmware was changed.

## Why a plugin-only instrument conversion does not solve microphone input

[PluginHandle::run](https://github.com/keremimo/melodee-sample/blob/v0.11.0/src/melodee/plugin/plugin_rack.cpp#L537) clears the process buffer and copies incoming track audio only when `!instrument`. Instrument instances therefore do not receive microphone audio, even when they declare audio inputs. Instrument idle handling also ignores incoming audio, so merely forwarding a buffer would not fully implement microphone instruments.

The screen SDK exposes screen/control callbacks, not raw capture-device access, a host microphone selector or pattern editing. Opening a second capture stream inside a plugin would conflict with the host's ownership/routing of the ADC and is not a supported solution.

## Correction to the original effect guide

[EngineHost input monitoring](https://github.com/keremimo/ellic-core/blob/b1dd7d6633162a84dfbcac0ff815bb4f646f1b64/src/melodee/engine/engine_host.cpp#L4203) adds monitored Audio-track input to the master after track processing. It does not traverse that Audio track's own effect chain. Consequently the original live-microphone Audio-track instructions were wrong.

The existing [MIDI-track audio return](https://github.com/keremimo/ellic-core/blob/b1dd7d6633162a84dfbcac0ff815bb4f646f1b64/src/melodee/engine/engine_host.cpp#L2891) supplies its engine's buffers from the chosen input, including Mic, before track effects. The [Melodee manual](https://github.com/keremimo/melodee-sample/blob/v0.11.0/docs/guide/instrument-and-midi-tracks.md#hear-the-instrument-through-the-track) documents the selector as B3 EDIT, B2 MAP, Audio, K1 INPUT, K2 MONITOR and K3 LEVEL. This is the corrected existing effect route, still awaiting a physical-device test.

## Proposed direct instrument design — not implemented

To obtain one **Plugin** track loaded with Verbal and an **Input: Mic** selector, Melodee would need to:

1. Offer/persist audio-source, monitor and gain settings for audio-input-capable instrument plugins.
2. Reuse its ADC/USB input routing and input-conflict management, including speaker muting for the built-in mic.
3. Deliver those samples to the instrument process callback instead of clearing its inputs, while retaining zero-input behavior for other synths.
4. Wake/run the instrument when monitored input is present, including when transport is stopped or another track's page is open.
5. Save/restore routing, manage per-instance ownership and handle bypass/unload safely.

Verbal could then offer an instrument variant with its own screen and synth engine, without an effect insert. Users could install a compatible Melodee build through its ordinary SD-card update flow; this would not require a plugin to patch firmware or run root/SSH commands. It would, however, be a Melodee host change, not compatibility with unchanged 0.11.0.

MIDI-track note recording and offline note insertion remain separate work: input routing alone does not grant sequencer-write access.
