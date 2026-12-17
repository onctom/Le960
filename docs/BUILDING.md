# Building Le960

## Common requirements

- A C++20 compiler.
- CMake **3.22 or newer**.
- Git, if CMake needs to fetch JUCE.
- JUCE **9.0.7**, downloaded automatically unless `JUCE_DIR` is supplied.

The default build enables VST3, Standalone, and the sequencer tests. macOS also builds AU. Plug-ins are **not** copied into system folders automatically; this keeps builds reproducible and avoids administrator permissions.

To use a local JUCE checkout in any of the commands below, add:

```sh
-DJUCE_DIR=/absolute/path/to/JUCE
```

---

## macOS

### 1. Install tools

Install **Xcode** and its command-line tools. CMake and Ninja are available from Homebrew:

```sh
xcode-select --install
brew install cmake ninja
```

The project targets macOS 11 or newer and defaults to the `arm64;x86_64` architecture list. For a faster local build, select only your machine's architecture as shown below.

### 2A. Native build with Ninja

Apple Silicon:

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Intel:

```sh
cmake -S . -B build-intel -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build-intel --parallel
ctest --test-dir build-intel --output-on-failure
```

### 2B. Universal build with Xcode

```sh
cmake -S . -B build-universal -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build-universal --config Release --parallel
ctest --test-dir build-universal -C Release --output-on-failure
```

You can also open `build-universal/Le960.xcodeproj` in Xcode, select the **Le960_VST3**, **Le960_AU**, or **Le960_Standalone** scheme, and build with **Product → Build**.

### 3. Built products

JUCE writes products below `build/Le960_artefacts/` (or the corresponding build directory). Multi-configuration generators add `Release/`:

```text
VST3/Le960.vst3
AU/Le960.component
Standalone/Le960.app
```

Copy the desired bundles to your per-user plug-in folders:

```sh
cp -R build/Le960_artefacts/Release/VST3/Le960.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/Le960_artefacts/Release/AU/Le960.component ~/Library/Audio/Plug-Ins/Components/
```

For an Xcode build, include the `Release` directory in those source paths. Restart or rescan plug-ins in the DAW afterwards.

The AU target has MIDI-processor type `aumi`, manufacturer code `Onct`, and plug-in code `L960`. It can be inspected with:

```sh
auval -a
auval -v aumi L960 Onct
```

### 4. Distribution signing

A local, unsigned development build can normally be used on the machine that built it. Public distribution should use a valid Developer ID signature and an appropriately signed/notarized delivery package. Do not use ad-hoc signatures as a substitute for a distribution signature.

---

## Windows

### 1. Install tools

Install:

- **Visual Studio 2022** with **Desktop development with C++** and a current Windows SDK.
- **CMake 3.22+** (the Visual Studio CMake component is sufficient).
- **Git for Windows**, needed only when JUCE is fetched.

Use a **Developer PowerShell for VS 2022** so the compiler and SDK are available.

### 2. Configure and build

From the repository root:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

To open the IDE instead, load `build/Le960.sln`, choose **Release / x64**, and build `Le960_VST3`, `Le960_Standalone`, or `ALL_BUILD`.

An ARM64 generator can be selected with `-A ARM64` on an ARM64 Windows development machine with the corresponding Visual Studio tools installed. Separate build directories are recommended when switching architectures.

### 3. Built products

Visual Studio writes products below:

```text
build/Le960_artefacts/Release/VST3/Le960.vst3
build/Le960_artefacts/Release/Standalone/Le960.exe
```

Install VST3 for the current user by copying the whole `Le960.vst3` **folder** to:

```text
%LOCALAPPDATA%\Programs\Common\VST3
```

The system-wide location is `C:\Program Files\Common Files\VST3`, but copying there requires suitable administrator permissions. Keep the bundle directory intact; do not copy only its inner DLL. Restart or rescan plug-ins in the DAW.

For public releases, sign the VST3 DLL and Standalone executable with a trusted code-signing certificate. Windows SmartScreen treatment depends on signing and distribution reputation.

---

## Linux

### 1. Install tools

Debian/Ubuntu package names:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build git pkg-config \
  libasound2-dev libfreetype6-dev libfontconfig1-dev \
  libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev \
  libgl1-mesa-dev
```

Package names differ on other distributions. JACK development packages are optional and only needed for JACK support in the Standalone application.

### 2. Build and test

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Add LV2 if desired:

```sh
cmake -S . -B build-lv2 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DLE960_ENABLE_LV2=ON
cmake --build build-lv2 --parallel
```

### 3. Install

Typical per-user locations are:

```text
~/.vst3/Le960.vst3
~/.lv2/Le960.lv2
```

Copy the complete bundle directories from `build/Le960_artefacts/`. The Standalone executable can be run directly from its build directory.

---

## Tests and interface preview

Enable or disable tests at configure time:

```sh
-DLE960_BUILD_TESTS=ON
```

Build the off-screen renderer with:

```sh
-DLE960_BUILD_PREVIEW=ON
```

Then build target `Le960Preview` and run it with an output PNG path:

```sh
cmake --build build --config Release --target Le960Preview
./build/Le960Preview_artefacts/Release/Le960Preview docs/le960-panel.png 1500 790
```

For Visual Studio or Xcode, the preview executable is normally under `build/Le960Preview_artefacts/Release/` or its platform subdirectory. The renderer does not open a window.

## Reproducible clean builds

Use a new build directory or remove only the generated build tree:

```sh
cmake -S . -B build-clean -DCMAKE_BUILD_TYPE=Release
cmake --build build-clean --config Release --parallel
```

Build directories are ignored by Git. Source assets, documentation, and tests should always be committed.
