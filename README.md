# PJES COMP 1217

A 64-bit stereo dynamics compressor plugin for macOS (Universal Apple Silicon/Intel; VST3 and Audio Unit) and Windows x64 (VST3). Linux, AAX, and Standalone targets are intentionally not configured.

## Build

Requirements: CMake 3.22+, a C++17 toolchain, Git/network access for JUCE FetchContent, and the platform SDK/toolchain.

### macOS (Universal)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target PJES_COMP_1217_VST3 PJES_COMP_1217_AU
```

Install/copy the resulting `.vst3` and `.component` bundles from `build/PJES_COMP_1217_artefacts/Release/` to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components` respectively, then rescan in the host. For distribution, codesign and notarize the bundles using your Developer ID credentials.

### Windows x64 (Visual Studio 2022)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PJES_COMP_1217_VST3
```

Install the generated `.vst3` bundle from `build\\PJES_COMP_1217_artefacts\\Release\\VST3` into the user's VST3 folder (commonly `%ProgramFiles%\\Common Files\\VST3`), then rescan in a DAW.

JUCE is fetched at configure time. On macOS, the CMake target sets the deployment target to 11.0 and requests arm64 and x86_64. CMake deliberately fails on Linux.

## Validation

1. Load the plugin in a DAW and verify stereo I/O, automation, preset recall, external sidechain routing, bypass, and latency reporting for each oversampling setting.
2. Run [pluginval](https://github.com/Tracktion/pluginval) against both formats where available (AU on macOS, VST3 on both platforms), starting at strictness level 5 and increasing after correcting any host-validation findings.
3. Compare output at unity settings and check for clicks during parameter automation and bypass transitions. Test at multiple sample rates and small block sizes.

## DSP and UI notes

The processor uses APVTS parameters, smoothed continuous controls, a stereo-linked RMS/peak detector, a sidechain high-pass, soft-knee compression, optional external sidechain/listen, parallel mix, gentle nonlinear saturation, oversampling, and atomic meter snapshots. Audio-thread scratch and oversampling buffers are prepared in `prepareToPlay`. Factory presets cover Vocal, Drums, Guitar, Afrobeat, Piano, and Synth; Save writes the current parameter state as XML via a file chooser.

The faceplate uses navy and brushed-gold styling with dual-channel LED meters, a GR meter, rotary controls, sidechain HP slider, category filters, utility switches, and format/status labels.
