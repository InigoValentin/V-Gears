# Third-party licenses

V-Gears is free software under the [GNU General Public License v3](COPYING.txt). The Windows package also contains other
people's software, listed here with its license. The full text of each license is in `licenses/windows/<component>/`
(in the Windows package, in the `licenses/` folder).

V-Gears does not include any data of Final Fantasy VII. The data installer extracts it, on the user's machine, from the
user's own copy of the game.

## Libraries linked into the executables

| Component | Version | License | Where |
|--|--|--|--|
| [Ogre](https://www.ogre3d.org/) (OgreMain, Overlay, Bites, RTShaderSystem, RenderSystem_GL, Codec_STBI, Plugin_ParticleFX) | 1.12.13 | MIT | DLLs. Includes Dear ImGui (MIT) and stb_image (public domain / MIT). |
| [LuaJIT](https://luajit.org/) | 2.1 | MIT | `lua51.dll` |
| [OpenAL Soft](https://openal-soft.org/) | 1.25 | LGPL 2 or later | `libopenal-1.dll` |
| [libvorbis](https://xiph.org/vorbis/), [libogg](https://xiph.org/ogg/) | 1.3.7, 1.3.6 | BSD 3-clause | `libvorbis-0.dll`, `libvorbisfile-3.dll`, `libogg-0.dll` |
| [OIS](https://github.com/wgois/OIS) | 1.6.0 | zlib | `libOIS.dll` |
| [TinyXML](https://sourceforge.net/projects/tinyxml/) | 2.6.2 | zlib | `libtinyxml-0.dll` |
| [Boost](https://www.boost.org/) | 1.92 | Boost Software License 1.0 | Linked statically |
| [libx86emu](https://github.com/wfeldt/libx86emu) | git master | MIT-style (see its `LICENSE`) | Linked statically in the installer |
| [sol2](https://github.com/ThePhD/sol2) | | MIT | Header-only, compiled in (`src/third_party/sol`) |
| [libarchive](https://www.libarchive.org/) | 3.8 | BSD 2-clause | `libarchive-13.dll` (installer) |
| [zlib](https://zlib.net/) | 1.4 | zlib | `libz-1.dll`, `zlib1.dll` |
| [Qt 5](https://www.qt.io/) (Core, Gui, Widgets, and the `platforms/qwindows.dll` plugin) | 5.15 | LGPL 3 | `Qt5*.dll` (installer) |
| [ZZIPlib](https://github.com/gdraheim/zziplib) | 0.13 | LGPL 2.1 or later, or MPL 1.1 | `libzzip.dll`, used by Ogre |
| [FreeType](https://freetype.org/) | 2.15 | FreeType License or GPL 2 | `libfreetype-6.dll`, used by Ogre |

## Libraries those ones depend on

| Component | License | Files |
|--|--|--|
| GCC runtime (libgcc, libstdc++) | GPL 3 with the GCC Runtime Library Exception | `libgcc_s_seh-1.dll`, `libstdc++-6.dll` |
| winpthreads | MIT / BSD-style | `libwinpthread-1.dll` |
| ICU | Unicode License | `libicudt78.dll`, `libicuin78.dll`, `libicuuc78.dll` |
| GLib | LGPL 2.1 or later | `libglib-2.0-0.dll` |
| HarfBuzz | MIT | `libharfbuzz-0.dll` |
| Graphite2 | LGPL 2.1 or later, MPL, GPL | `libgraphite2.dll` |
| libpng | PNG Reference Library License | `libpng16-16.dll` |
| Brotli | MIT | `libbrotlicommon.dll`, `libbrotlidec.dll` |
| bzip2 | BSD-style | `libbz2-1.dll` |
| xz (liblzma) | 0BSD / public domain | `liblzma-5.dll` |
| Zstandard | BSD 3-clause or GPL 2 | `libzstd.dll` |
| LZ4 | BSD 2-clause | `liblz4.dll` |
| libb2 (BLAKE2) | CC0 / OpenSSL / Apache 2 | `libb2-1.dll` |
| PCRE2 | BSD 3-clause | `libpcre2-8-0.dll`, `libpcre2-16-0.dll` |
| libiconv, gettext runtime | LGPL 2.1 or later | `libiconv-2.dll`, `libintl-8.dll` |
| double-conversion | BSD 3-clause | `libdouble-conversion.dll` |
| md4c | MIT | `libmd4c.dll` |

## What the LGPL asks for

Qt, OpenAL Soft, ZZIPlib, GLib, libiconv and gettext are under the LGPL. V-Gears uses them as separate DLLs, next to the
executables, so you can replace any of them with a different build of the same library (same major version): copy it over
the file of the same name. Their source code is available from the project sites linked above, and the packages the DLLs
were taken from are the ones of [MSYS2](https://www.msys2.org/) (`mingw-w64-ucrt-x86_64-*`), whose sources are at
<https://github.com/msys2/MINGW-packages>. Ogre and libx86emu were built from the sources at
<https://github.com/OGRECave/ogre> (tag `v1.12.13`) and <https://github.com/wfeldt/libx86emu>.

## What is not included

- **Data of the original game.** Not distributed, in any form.
- **FFmpeg and TiMidity++.** The installer calls them, if the user has them installed, to convert the sounds, the music and the
  videos. They are not part of the package. They have their own licenses.

The texts for LuaJIT, libvorbis, LZ4 and TinyXML, which don't ship a license file with their packages, were written from
the standard texts of those licenses. If you spot an error in any of the notices, please open an issue.
