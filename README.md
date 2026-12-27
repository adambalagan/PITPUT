# PITPUT

A text to speech instrument (VST3, plus AU on Mac) that reads Hebrew and English in a crunchy 1980s computer voice. It works offline.

Every push builds and tests the Mac and Windows versions. Open the **Actions** tab, pick the latest run and download **PITPUT-Mac** or **PITPUT-Windows** at the bottom. Then follow INSTALL.txt inside.

- `Source/Params.h`: parameters and patches
- `Source/Voice.h`: the voice, as the plugin uses it
- `Source/Processor.cpp`: MIDI, text, saving
- `Source/Editor.cpp`: the window
- `Tests/test.cpp`: automatic checks
- `Data/`: the Hebrew vowel model and the English dictionary

## About `Source/voice/`

`pit.c` is machine-made. The voice's original C++ source was lost, so this file was converted from the WebAssembly engine of the PITPUT beta page with wasm2c. It sounds identical to that page, but it isn't practical to edit by hand. Changing how the voice itself speaks means rewriting that part first. Everything else here is normal source code.

## Licences

See `LICENSES.txt` for the vowel model, the dictionary and the helper code. Built with [JUCE](https://juce.com), which has its own licence terms if you share or sell the plugin.
