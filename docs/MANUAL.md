# Le960 user manual

## Signal flow

Le960 is a **MIDI effect**, not an audio effect or a synth. It accepts MIDI, passes that input through, and adds generated note and controller events. Connect its MIDI output to the next synth on the track. Its audio buffers remain silent and it declares no audio buses.

Generated notes and controllers use the selected **MIDI CH**. Incoming MIDI keeps its original channel and content. If incoming performance notes overlap generated notes of the same pitch and channel, use a different generated channel to avoid note-off interactions.

## Stage controls

Each of the eight columns represents one stage. The red lamp above a column shows the selected or playing stage.

### Row A — notes

The top eight knobs select semitone-quantized MIDI notes. **ROOT** sets the lowest note. Row A's range selector sets the total span:

| Selector | Span above root |
| --- | --- |
| X1 | 24 semitones / 2 octaves |
| X2 | 48 semitones / 4 octaves |
| X4 | 96 semitones / 8 octaves |

Notes outside MIDI's 0–127 range are clipped. The readout beneath each knob shows the generated note name; root-note choices also display their MIDI note number to remove octave-convention ambiguity.

### Row B — CC 1

The middle eight knobs generate **MIDI continuous controller 1** at each played stage. Many synths use this as a modulation input, but its destination depends on the receiving instrument.

### Row C — CC 74 or time

The lower eight knobs generate **MIDI continuous controller 74** when third-row timing is off. When timing is on, they instead control stage duration and no CC 74 event is emitted.

For both controller rows:

| Selector | Output range |
| --- | --- |
| X1 | 0–32 |
| X2 | 0–64 |
| X4 | 0–127 |

### Stage mode

The large three-position selector in each column controls sequence flow:

- **SKIP** — bypasses the stage immediately. It emits no data and consumes no time.
- **NORMAL** — plays the stage and advances after its duration.
- **STOP** — selects the stage and halts the sequence when reached. No new stage note is emitted.

If every stage is Skip, the sequencer stops rather than spinning indefinitely.

### Set

Press the red **SET** cap to select a stage immediately:

- During playback, the stage is triggered and the sequence continues from it.
- While stopped, the stage's note and controllers are auditioned with a short preview gate.

Set also restarts a sequence halted by a Stop stage.

## Timing controls

### Third Row Control of Timing

The rocker at the lower right switches row C between CC 74 output and timing control.

With timing enabled, each row C knob sets that stage's duration relative to the current base division or free-clock period:

- Fully anti-clockwise: **4× longer**.
- Centre: **1× / unchanged**.
- Fully clockwise: **¼× / four times shorter**.

The response is continuous and exponential, making musical intermediate ratios easy to dial in. The readout beneath each row C knob shows its multiplier. Gate length remains proportional to the resulting stage duration.

### Shift

The red **SHIFT** cap advances immediately to the next stage. It auditions that stage while stopped and restarts a sequence halted by a Stop stage.

### Oscillator On

The red oscillator lamp switches the sequencer on or off. Switching off closes an active generated note. Switching on restarts from stage 1. In host-sync mode, playback still follows the DAW transport.

### Host Sync

- **On** — stage timing follows host tempo and PPQ position. Notes start when host transport starts. Transport jumps and loops restart the pattern cleanly. Use **STEP DIVISION** to select the base stage length: 1/4, 1/8, 1/8 triplet, 1/16, 1/16 triplet, 1/32, or 1/32 triplet.
- **Off** — the internal clock runs whenever Oscillator On is active, independently of DAW transport.

If a host cannot provide valid tempo/position information, the engine falls back to its internal clock. For deterministic DAW playback, use a host that provides transport information to MIDI effects.

### Frequency Range and Frequency Vernier

These controls set the free-running clock and are used when Host Sync is off or host timing is unavailable. Range selects one of six BPM windows; Vernier sweeps logarithmically within that window.

| Range | BPM window |
| --- | --- |
| 1 | 20–60 |
| 2 | 40–120 |
| 3 | 60–180 |
| 4 | 80–240 |
| 5 | 120–360 |
| 6 | 160–480 |

## MIDI strip

- **MIDI CH** — output channel 1–16 for generated events.
- **ROOT** — lowest row A note.
- **VELOCITY** — note-on velocity, 1–127.
- **GATE** — note duration as a percentage of stage duration, 5–100%. A following stage always closes the previous generated note before starting a new one.

## Automation and state

All stage values, modes, ranges, clock options, and MIDI settings are plug-in parameters. They can be automated where the host supports MIDI-effect parameter automation and are stored in the DAW session. The current transient playback position is intentionally not saved.

## Standalone use

Open the audio/MIDI settings in the Standalone application and choose a MIDI output. Select a virtual MIDI port to feed another application, or a hardware port to feed an external synth. Turn Host Sync off for the free-running clock. The exact MIDI-device options depend on the operating system and installed drivers.
