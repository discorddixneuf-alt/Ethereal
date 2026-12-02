# Ethereal – a VST3 synth that can only sound ethereal

## Build (Windows / macOS / Linux)
Requires: CMake 3.22+, Git, and a C++17 compiler (Visual Studio 2022, Xcode, or g++).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target Ethereal_VST3

The first configure downloads JUCE automatically. The finished plugin is copied to your
system VST3 folder (COPY_PLUGIN_AFTER_BUILD). Otherwise find `Ethereal.vst3` under
`build/Ethereal_artefacts/`. A standalone app target (`Ethereal_Standalone`) is also available for testing.
On Linux install: libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libgl1-mesa-dev

## Controls
Bloom (attack 0.6-10s) | Fade (release 2-15s) | Drift (detune) | Shimmer (high partials)
Veil (filter) | Motion (slow filter drift) | Halo (chorus) | Space (reverb) | Volume

## No compiler? Let GitHub build it
1. Create a free GitHub repo, upload everything in this folder (keep the `.github` folder).
2. Open the **Actions** tab -> "Build Ethereal" -> wait ~10-15 min.
3. Download `Ethereal-Windows-VST3` (or macOS / Linux) from the finished run.
4. Windows: copy the `Ethereal.vst3` folder to `C:\Program Files\Common Files\VST3\`.
   macOS: copy to `/Library/Audio/Plug-Ins/VST3/`, then run `xattr -cr` on it (unsigned plugin).
