# Architecture
- Keep the plugin as a Windows x64 JUCE VST3 CMake target; a single platform and format keeps GitHub packaging predictable.
- Keep physical synthesis in a JUCE-independent, allocation-free C++17 engine; its behaviour can be tested without a DAW or plugin SDK.
- Transfer editor pad hits through an atomic bit mask and read automation through APVTS atomic values; the audio callback must never wait for the UI.
- Represent membranes and cymbals with damped modal resonators plus filtered procedural wire/strike noise; do not add sample playback as a substitute for physical modelling.
- Keep all rendering/editor colours in the editor Palette; a central palette avoids inconsistent UI colours.
- Pin the JUCE source commit in CMake and package the entire VST3 directory; reproducible dependency selection and the full bundle are required for host discovery.
- Apply per-instrument EQ and compression in the JUCE-free ChannelStrip on per-instrument buses from DrumEngine; keeps the DSP testable and each drum independently shaped.
- Keep parameter IDs (e.g. splashLevel) stable when renaming an instrument; renaming IDs would break saved DAW sessions.
