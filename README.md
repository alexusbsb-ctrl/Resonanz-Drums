# Resonanz Drums

JUCE-based physical-modeling drum instrument (VST3 and Standalone).

## MIDI drum map (General MIDI)

The instrument accepts MIDI notes and includes an on-screen keyboard spanning MIDI notes 35–59.

| MIDI note | Drum voice |
|---:|---|
| 35–36 | Kick |
| 37–38, 40 | Snare / side stick |
| 41, 43 | Low tom |
| 45, 47 | Mid tom |
| 48, 50 | High tom |
| 42, 44 | Closed hi-hat |
| 46 | Open hi-hat |
| 49, 57 | Crash |
| 51, 53, 59 | Ride |

The on-screen drum pads and keyboard can be played with the mouse. External MIDI keyboards and MIDI clips are also supported.

## Sound engine

Drum voices use modal resonators, velocity-sensitive excitation, a tuned membrane-body component for kick/toms/snare, snare-wire noise, and inharmonic metallic modes/noise for cymbals. This is synthesized drum modeling, not a collection of recorded acoustic samples.

## Build

The project uses JUCE 8.0.4 and CMake. GitHub Actions builds VST3 and Standalone targets on Windows 2022.
