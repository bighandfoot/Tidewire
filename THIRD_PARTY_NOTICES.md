# Third-party notices

Tidewire itself is Copyright (C) 2026 bighandfoot and licensed under the GNU Affero General Public License v3.0 (see `LICENSE`).
The built plugin and standalone app include the components below, all of them bundled inside JUCE 8.0.9, the version pinned in `CMakeLists.txt`.

| Component | License | Copyright / source | Full text |
|---|---|---|---|
| JUCE 8.0.9 | AGPLv3 (JUCE's open-source option) | (c) Raw Material Software Limited, https://juce.com | `LICENSE` |
| Steinberg VST3 SDK | GPLv3 option of its dual licence, compatible with AGPLv3 (section 13); some files are BSD-style | (c) Steinberg Media Technologies GmbH, https://github.com/steinbergmedia/vst3sdk | `docs/licenses/VST3-SDK.txt`, `VST3-SDK-public.txt`, `VST3-SDK-pluginterfaces.txt`, `GPL-3.0.txt` |
| libFLAC | BSD-3-Clause | (c) Josh Coalson, Xiph.Org Foundation | `docs/licenses/FLAC.txt` |
| libogg / libvorbis | BSD-3-Clause | (c) Xiph.Org Foundation | `docs/licenses/Ogg-Vorbis.txt` |
| zlib | zlib licence | (c) Jean-loup Gailly and Mark Adler | `docs/licenses/zlib.txt` |
| libpng | libpng licence | (c) PNG Reference Library Authors | `docs/licenses/libpng.txt` |
| libjpeg | IJG licence | (c) Thomas G. Lane. This software is based in part on the work of the Independent JPEG Group. | `docs/licenses/IJG-jpeg.txt` |
| HarfBuzz | Old MIT licence | (c) its contributors | `docs/licenses/HarfBuzz.txt` |
| SheenBidi | Apache License 2.0 | (c) Muhammad Tayyab Akram | `docs/licenses/SheenBidi.txt` |

The complete source of these components is in the JUCE 8.0.9 repository: https://github.com/juce-framework/JUCE/tree/8.0.9

## Fonts, sounds and images

No font files, samples or bitmap artwork are included. Text uses fonts already installed in Windows, the wavetables are calculated, and the themes are drawn by code. The pictures in `docs/images` are screenshots of Tidewire.

## Trademarks

VST is a registered trademark of Steinberg Media Technologies GmbH. FL Studio is a trademark of Image-Line. Serum is a trademark of Xfer Records. Other names belong to their owners. Tidewire is independent and isn't affiliated with or endorsed by any of them.
