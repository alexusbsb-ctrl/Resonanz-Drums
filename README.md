# Resonanz-Drums

VST3 drum instrument using **Physical Modeling Synthesis** (modal synthesis), built with JUCE 8.

## Engine
- Membranes (kick, snare, toms): 16 resonators tuned to circular-membrane modes (Bessel zeros), tension pitch-drop on attack.
- Metals (hi-hats, crash): 32 inharmonic plate modes + high-passed sizzle; closed hat chokes open hat.
- Mallet model: raised-cosine force pulse; contact time follows hardness and velocity.
- Per-drum: Tune, Decay, Tone, Level. Global: Mallet hardness, Strike position, Master.

## MIDI map (General MIDI)
Kick 36 · Snare 38 · Tom Hi 48 · Tom Mid 45 · Floor 41 · HH Closed 42 · HH Open 46 · Crash 49

## Build on GitHub (Windows)
1. Create a repository and upload all files of this folder (keep `.github/`).
2. Open **Actions** → *Build Windows VST3* (runs on every push, or "Run workflow").
3. Download the artifact `Resonanz-Drums-VST3-Windows` and copy `Resonanz-Drums.vst3` to
   `C:\Program Files\Common Files\VST3\`.

## Local build (Windows)
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
