# Tidewire: free wavetable synth VST3 for FL Studio

**A free, open-source wavetable synthesizer for Windows, in the style of Serum 2.** Two morphing oscillators, drag-a-wire modulation, nine effects, 548 presets and 31 themes, in one VST3 plugin. No subscription and no sign-up: [download it here](../../releases/latest).

⭐ **If you like Tidewire, please star this repo and share it with whoever might need it. It really helps other producers find it. Thank you!**

![Tidewire's Sound page: two wavetable oscillators, filter, sub, noise and an LFO being edited](docs/images/sound.png)

**What you can do with it:**

- **Play right away.** 548 free synth presets: 808s, garage and heavy basses, supersaws, future bass, hyperpop, chiptune, keys, pads, drums and risers.
- **Modulate anything** by dragging a wire from an envelope, LFO or macro onto a control.
- **Make your own wavetables** by drawing them, or drop in an audio file.
- **Make it yours** with 31 themes, 29 of them with a moving background.
- **Use it in FL Studio**, in any DAW that loads VST3 plugins on Windows, or on its own as a standalone app.

> Tidewire is an independent project. It isn't affiliated with or endorsed by Xfer Records (Serum), Image-Line (FL Studio) or Steinberg (VST). It has its own code, wavetables, presets and design, and it can't open Serum presets.

---

## Features

### Sound

- **Two wavetable oscillators** with morphing tables, up to 16 stereo unison voices each, and 9 warp modes, including FM, AM and RM from the other oscillator.
- **Sub oscillator** (6 shapes) and **noise** (5 types).
- **Filter** with 13 types, from clean low-pass to ladder, comb, vowel and phase. It has drive, key tracking and mix, and you can drag its curve.
- **Up to 24 voices**, or mono with legato and glide.

### Modulation

![Dragging a wire from an LFO onto a control](docs/images/wiring.png)

- **Drag a wire** from the list on the left onto any control. A ring shows the range and a dot shows the live value. Drag the ring to change the amount.
- **Sources:** 3 envelopes, 4 LFOs you can draw, 4 macros, velocity, note, mod wheel, pressure and random.
- **32 connections**, and each one can be scaled by a second source.
- The **Routing** page shows every connection in one list.

### Effects

![The Effects page](docs/images/effects.png)

- Drive, phaser, chorus, spread, EQ, compressor (single or multiband), filter, delay and reverb, **in any order you like**.

### Wavetable editor

![The wavetable editor](docs/images/wavetable.png)

- Draw a wave or set its harmonics, then add, reorder and morph between frames.
- Import a WAV, AIFF, FLAC or OGG file as a wavetable, and export yours as WAV.

### Presets

![The preset browser](docs/images/preset-browser.png)

- **Six sections:** Bass, Saws & Leads, Hyperpop & Chip, Keys & Plucks, Pads & Space, Rhythm & FX.
- **Search and filters** such as *Buzzy*, *Bright*, *Dark* and *Wide*, plus favorites.
- Every preset has four named macros ready to turn.

### Themes

| | |
|---|---|
| ![Neon Grid](docs/images/theme-neon-grid.png) | ![Sakura Dusk](docs/images/theme-sakura.png) |
| ![Summer Sky](docs/images/theme-summer-sky.png) | ![Torii Dusk](docs/images/theme-torii-dusk.png) |

<details>
<summary><b>See all 31 themes</b></summary>

![Themes, page 1](docs/images/themes-1.png)
![Themes, page 2](docs/images/themes-2.png)
![Themes, page 3](docs/images/themes-3.png)

</details>

The backgrounds are drawn live and react to the sound. You can switch the motion off in the **Themes** window.

---

## Download & install

1. Download **`Tidewire-Windows.zip`** from the [**Releases**](../../releases/latest) page and unzip it.
2. Close FL Studio and double-click **`Install Tidewire.bat`**. Click *Yes* when Windows asks for permission.
3. In FL Studio, open **Options → Manage plugins → Find installed plugins**.
4. Add **Tidewire** as a generator.

Requirements: Windows 10/11, 64-bit, and a VST3 host (built for and used in FL Studio). Nothing else needs to be installed.

> Windows may show *"Windows protected your PC"* because the files aren't code-signed. Click **More info → Run anyway**. You can read the installer in Notepad first; it's about 40 lines.

To install by hand instead, copy the `Tidewire.vst3` folder into `C:\Program Files\Common Files\VST3\`. To try it without a DAW, open **`Tidewire (standalone).exe`**.

---

## Quick start

1. Click the **preset name** at the top, pick a section and click a sound.
2. Turn the **four macros** on the left. They're set up differently for every preset.
3. Drag a wire from **LFO 1** onto any knob to make it move.

**Handy controls**

| Action | How |
|---|---|
| See what a control does | Hover over it and read the line at the bottom |
| Reset a control | Double-click it |
| Type a value or remove modulation | Right-click it |
| Fine adjustment | Hold Shift while dragging |
| Modulate a control | Drag a wire onto it from the list on the left |
| Change the modulation amount | Drag the ring around the control |
| Use your own audio as a wavetable | Drop the file on an oscillator |
| Go to the next or previous sound | ↑ / ↓ while the browser is open, also while searching |
| Keep a sound under Favorites | Click its star in the browser |
| Change the window size | **Options → Window size** (75 % to 200 %), or drag the corner |

Your own presets are saved in `Documents\Tidewire\Presets`.

---

## Building from source

**Requirements:**

- Windows with **Visual Studio 2022** or the *Build Tools* ("Desktop development with C++").
- **CMake 3.22+** and **Git**.
- **JUCE 8.0.9** is downloaded automatically.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Tidewire_VST3 Tidewire_Standalone
```

The plugin is built to `build/Tidewire_artefacts/Release/VST3/Tidewire.vst3`. Run `install-plugin.bat` to install it, or `scripts/make-package.ps1` to build the shareable zip.

- **Using your own JUCE copy:** pass `-DJUCE_DIR=path/to/JUCE`.

### Tests

Three console programs check the synth. Build them with `--target TidewireTests TidewireShot TidewireHost`.

| Program | What it checks |
|---|---|
| `TidewireTests [osc\|fx\|engine\|output]` | Tuning, aliasing, clicks, filters, effects, voices, modulation, and the level and macros of every preset |
| `TidewireShot --drive` | The interface: dragging, menus, browser and themes |
| `TidewireHost vst3 <path to Tidewire.vst3>` | The built plugin, loaded through a real VST3 host |
| `TidewireHost presets <from> <to>` | That presets play and reload correctly |

After changing presets, refresh the browser filters: set `TW_ENGINE_PART=presets` and `TW_WRITE_TRAITS=<full path>\Source\PresetTraits.h`, run `TidewireTests engine`, then rebuild.

---

## How it works

Everything is calculated on your computer. There are no samples inside, and the plugin never connects to the internet.

| Part | Technique |
|---|---|
| Wavetables | Generated from maths when first used, with band-limited copies for each octave to prevent aliasing |
| Oscillators | Interpolated between frames, octaves and samples, with half-band filtering |
| Reverb | 16-line feedback delay network with a Hadamard matrix |
| Effects order | Changes cross-fade in about 10 ms, so they don't click |
| Audio thread | Never allocates memory; a test checks this |

Project layout:

| Folder | Contents |
|---|---|
| `Source/dsp` | Oscillators, wavetables, filter, envelopes and LFOs, effects |
| `Source/SynthEngine.*` | Voices, MIDI and modulation |
| `Source/Presets*.cpp` | The factory sounds |
| `Source/ui` | Editor, pages, preset browser, themes |
| `Tests` | The test programs |
| `scripts` | Packaging for the release zip |

---

## Limitations

- **Wavetable synthesis only.** Unlike Serum 2, it has no sample, granular or spectral oscillators.
- **Windows only** for now. A macOS build would need compiling on a Mac.
- **VST3 and standalone only.** There's no VST2, AU, AAX or CLAP version.
- **Glide is set when a note starts.** Moving a glide macro in the middle of a slide affects the next note.

## Support Tidewire

Tidewire is free and always will be. If it helps your music and you'd like to support its development, you can do that here: **[Support Tidewire](https://ko-fi.com/bighandfoot)**.

Starring the repo and sharing Tidewire with other producers helps a lot too. You might also like [NoteForge](https://github.com/bighandfoot/NoteForge), my free auto-tune and pitch correction plugin.

## Contact

- **Bugs and feature requests:** please [open an issue](../../issues), so others can see and follow it too.
- **Anything else** (questions, feedback, collaborations): email [noteforgeplugin@gmail.com](mailto:noteforgeplugin@gmail.com).

## Credits

- Built with [JUCE](https://juce.com).
- VST® is a registered trademark of Steinberg Media Technologies GmbH.

## License

Tidewire is free software under the **GNU Affero General Public License v3.0**. See [LICENSE](LICENSE). It uses JUCE under JUCE's AGPLv3 option. Third-party components are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
