# Tonebench Mastering VST3 Plugin

This archive contains the complete C++/JUCE source project for **Tonebench**, configured with your current active settings (**Pop Radio**) and all **8 presets** baked directly into the plugin.

## Option 1: Build automatically in the cloud (No C++ compiler needed)
1. Unzip this archive and upload its contents to a new GitHub repository.
2. Open the **Actions** tab on GitHub and run **Build Tonebench VST3**.
3. Wait a few minutes, then download the compiled `Tonebench.vst3` bundle for **Windows**, **macOS**, or **Linux** from the workflow Artifacts.

## Option 2: Build locally with CMake
Requires CMake 3.22+ and a C++17 compiler (Visual Studio 2022 on Windows, Xcode Command Line Tools on macOS, or GCC/Clang on Linux).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Tonebench_VST3
```

The compiled plugin will appear at:
`build/Tonebench_artefacts/Release/VST3/Tonebench.vst3`

## Where to install Tonebench.vst3
- **Windows:** `C:\Program Files\Common Files\VST3\Tonebench.vst3`
- **macOS:** `/Library/Audio/Plug-Ins/VST3/Tonebench.vst3` (or `~/Library/Audio/Plug-Ins/VST3/`)
- **Linux:** `~/.vst3/Tonebench.vst3`

Rescan plugins in your DAW (Ableton Live, FL Studio, Cubase, Reaper, Studio One, Bitwig, etc.) and insert **Tonebench** on your Master Bus.

## Included DSP Signal Chain (12 Fine-Tunable Parameters)
1. **Low & Sub EQ:** Sub Cut HPF, Low Shelf (85 Hz), Low-Mid Body (320 Hz)
2. **Tone & Tape:** Presence (2.8 kHz), Air Shelf (11.5 kHz), Tape Warmth saturation
3. **Bus Compressor:** Threshold, Ratio, Release
4. **Width & Limiter:** Mid/Side Stereo Width, Output Drive, Peak Ceiling Limiter
