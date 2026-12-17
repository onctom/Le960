# Le960

**Le960** is an eight-stage, three-row MIDI sequential controller with a tactile, vintage-styled interface. It is a MIDI effect: insert it before a software synth and route its MIDI output to that synth. It produces no audio.

![Le960 panel](docs/le960-panel.png)

## Highlights

- Eight stages with **Skip**, **Normal**, and **Stop** modes.
- Three independent control rows with **X1 / X2 / X4** range selectors.
- Row A emits semitone-quantized MIDI notes; rows B and C emit **CC 1** and **CC 74**.
- Optional third-row timing with continuously variable stage lengths.
- Sample-stamped MIDI output, host tempo/transport sync, and a six-range free-running clock.
- Manual **Set** and **Shift** controls with stopped-transport auditioning.
- Selectable MIDI channel, root note, velocity, gate length, and host division.
- Incoming MIDI passes through unchanged.
- Automatable parameters and complete DAW session state recall.
- Resizable, procedurally textured 3D-style panel with the small embedded oncTom logo.

## Quick start

1. Insert **Le960** in the MIDI-effect slot immediately before your synth, or route its MIDI output to the synth's MIDI input.
2. Turn **Host Sync** on and leave **Oscillator On** illuminated.
3. Choose a step division, MIDI channel, root note, velocity, and gate length.
4. Start the DAW transport.
5. Adjust the row A knobs to set notes. Use row B/C knobs to shape the two controller streams.

For a free-running sequence, turn **Host Sync** off and use **Frequency Range** and **Frequency Vernier**. See the [user manual](docs/MANUAL.md) for all control mappings and transport behaviour.

> MIDI-effect insertion and MIDI-output routing differ between hosts. A host must support MIDI effects or MIDI output from a no-audio plug-in. The Standalone version can instead send to a hardware or virtual MIDI output.

## Plug-in formats

| Platform | Formats |
| --- | --- |
| Linux | VST3, Standalone, optional LV2 |
| macOS | VST3, AU MIDI processor, Standalone |
| Windows | VST3, Standalone |

## Building

CMake fetches JUCE 9.0.7 automatically. To use an existing checkout, pass `-DJUCE_DIR=/path/to/JUCE`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Detailed, platform-specific instructions are in **[docs/BUILDING.md](docs/BUILDING.md)**, including macOS universal builds and Windows Visual Studio builds. Named configure/build/test presets are also provided in `CMakePresets.json` (`linux-ninja`, `macos-ninja`, `macos-universal`, and `windows-vs2022`).

Useful options:

| Option | Default | Purpose |
| --- | --- | --- |
| `LE960_BUILD_TESTS` | `ON` | Build sequencer regression tests |
| `LE960_BUILD_PREVIEW` | `OFF` | Build the off-screen panel renderer |
| `LE960_ENABLE_LV2` | `OFF` | Add LV2 on Linux |
| `JUCE_DIR` | empty | Use a local JUCE source tree instead of downloading it |

## Development layout

```text
Assets/                 Embedded logo and open-licensed typefaces
Source/                 Processor, parameters, sequencer, and editor
Source/ui/              Custom controls and look-and-feel
Tests/                  Sequencer timing and behaviour tests
Tools/                  Off-screen interface renderer
docs/                   Manual, build guide, and panel image
.github/workflows/      Linux, macOS, and Windows CI
```

The real-time engine is independent of the editor. Parameter values are read from lock-free atomic storage, stage state has fixed size, and MIDI events are stamped within each audio block.

To render the panel without opening a window:

```sh
cmake -S . -B build -DLE960_BUILD_PREVIEW=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Le960Preview
./build/Le960Preview_artefacts/Release/Le960Preview docs/le960-panel.png
```

On multi-configuration generators, the executable is under the target's configuration subdirectory, for example `build/Le960Preview_artefacts/Release/Le960Preview.exe` on Windows.

## Licence and dependencies

Project source is available under the [MIT licence](LICENSE). The included typefaces are distributed under the [SIL Open Font Licence](Assets/fonts/OFL.txt). JUCE is fetched as a build dependency and remains subject to its own licensing terms; it is not copied into this repository.
