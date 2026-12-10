# PJES COMP 1217

A 64-bit stereo dynamics compressor plugin for macOS High Sierra 10.13 or newer (Universal Apple Silicon/Intel; VST3 and Audio Unit) and Windows x64 (VST3).

## Build

Requirements: CMake 3.22+, a C++17 toolchain, Git/network access for JUCE FetchContent, and the platform SDK/toolchain. Use Xcode Command Line Tools (or Xcode) on macOS and Visual Studio 2022 with the Desktop development with C++ workload on Windows.

### macOS (Universal)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target PJES_COMP_1217_VST3 PJES_COMP_1217_AU
```

Install/copy the resulting `.vst3` and `.component` bundles from `build/PJES_COMP_1217_artefacts/Release/` to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components` respectively, then rescan in the host. Confirm that both architectures are present with `lipo -archs` on the plugin binary. For distribution, codesign and notarize the bundles using your Developer ID credentials.

### Windows x64 (Visual Studio 2022)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PJES_COMP_1217_VST3
```

Install the generated `.vst3` bundle from `build\\PJES_COMP_1217_artefacts\\Release\\VST3` into the user's VST3 folder (commonly `%ProgramFiles%\\Common Files\\VST3`), then rescan in a DAW.

JUCE is fetched at configure time. On macOS, the CMake target sets the deployment target to 10.13 and requests arm64 and x86_64.

## Validation

1. Run the configure/build commands above and install the generated format bundle(s). On macOS, test AU and VST3; on Windows, test VST3.
2. Install [pluginval](https://github.com/Tracktion/pluginval), then validate each built bundle at strictness level 5. For example:

   ```sh
   pluginval --strictness-level 5 --validate-in-process "/path/to/PJES COMP 1217.vst3"
   ```

   Repeat with the `.component` bundle on macOS. Increase strictness after addressing any validation findings.
3. In a DAW, verify stereo I/O, automation, preset recall, external sidechain routing, SC Listen, bypass, and reported latency with oversampling Off, 2x, and 4x.
4. Compare unity-setting output, listen for clicks during automation and bypass transitions, and test multiple sample rates and small host block sizes.

## DSP and UI notes

The processor uses APVTS parameters, sample-smoothed continuous controls, a stereo-linked RMS/peak detector, a sidechain high-pass, soft-knee compression, optional external sidechain/listen, parallel mix, gentle nonlinear saturation, oversampling, and atomic meter snapshots. Audio-thread scratch and oversampling buffers are prepared in `prepareToPlay`; processing is chunked to that prepared capacity if a host supplies a larger block. Factory presets cover Vocal, Drums, Guitar, Afrobeat, Piano, and Synth. Save writes XML user presets to `Documents/PJES COMP 1217 Presets`, where they are loaded into the preset menu on startup.

The faceplate uses navy and brushed-gold styling with dual-channel LED meters, a GR meter, rotary controls, sidechain HP slider, category filters, utility switches, and format/status labels.
