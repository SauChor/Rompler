# Rompler

A JUCE 8 rompler VST3/AU for macOS (universal arm64 + x86_64).

## Sounds

- Init — empty sampler. Load WAV/AIFF/FLAC/MP3 via button or drag-and-drop.
- Rhodes — procedural modal electric piano, 3 velocity layers.
- PWM Pad — PolyBLEP pulse pad, seamless 4 s stereo loops.
- P-Bass — plucked electric bass.
- Upright — pizzicato upright bass with body resonance.
- Dead Kit — heavily damped, low-passed drums.

Factory sounds are synthesised procedurally at 48 kHz, not recorded.

## Install

1. Download the zip from the GitHub Actions artifact.
2. Copy Rompler.vst3 to ~/Library/Audio/Plug-Ins/VST3/
3. Copy Rompler.component to ~/Library/Audio/Plug-Ins/Components/
4. Rescan plugins in Reaper.

If macOS blocks the unsigned plugin:
    xattr -cr ~/Library/Audio/Plug-Ins/VST3/Rompler.vst3
    xattr -cr ~/Library/Audio/Plug-Ins/Components/Rompler.component

## Effects

Two Airwindows insert slots via airwin2rack. Only effects with 10 or fewer
parameters are shown. Defaults: ToTape9 (slot 1), Galactic3 (slot 2), bypassed.
