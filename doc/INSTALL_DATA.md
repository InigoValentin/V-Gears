# <picture><source media="(prefers-color-scheme: dark)" srcset="../logo/doc/v-gears-alt.png"/><img src="../logo/doc/v-gears.png" alt="V-Gears" width="50"/></picture> V-Gears Data Installation Guide

V-Gears doesn't include any of the data of Final Fantasy VII. `v-gears-installer` reads it from your own copy of the game and converts it to the formats V-Gears uses. It can be used with a window or from the command line, and both install in the same way.

## TL;DR

You need the ISO image of the PC install disk, and FFmpeg and TiMidity for the audio (for example `sudo apt install ffmpeg timidity`).

**With the window:** run `v-gears-installer`, select the ISO in **Final Fantasy VII ISO file**, and click **Install data**.

**From the command line:**

```Bash
v-gears-installer --iso ff7install.iso
```

Either way, everything is installed to the directory the game reads (`~/.v-gears/`, or `%USERPROFILE%\v-gears\` on Windows), and you can [run V-Gears](RUN.md "Run V-Gears") when it finishes. For the videos, run it again with each of the game disks 1, 2 and 3 (see [Extract the videos](#extract-the-videos)).

## Contents

- [What you need](#what-you-need)
- [The installation directory](#the-installation-directory)
- [Install with the window](#install-with-the-window)
- [Install from the command line](#install-from-the-command-line)
- [What can be installed](#what-can-be-installed)
- [Options](#options)
- [Extract the videos](#extract-the-videos)
- [Verify an installation](#verify-an-installation)
- [Copy to Android](#copy-to-android)
- [Troubleshooting](#troubleshooting)

## What you need

- **The ISO image of the install disk** of the PC version of the game. The installer reads the image directly: there is nothing to extract by hand. The disks of the PlayStation versions are not supported.
- **The ISO images of the PC game disks 1, 2 and 3**, only if you want the videos (see [Extract the videos](#extract-the-videos)).
- **FFmpeg and TiMidity**, for the sound effects, the music and the videos (see [FFmpeg and TiMidity](#ffmpeg-and-timidity)).
- **Free disk space:** a full installation uses about 1.5 GB, without the videos. While installing, the installer needs about 3 GB plus the size of the ISO, and it checks that the space is there before it starts.

### FFmpeg and TiMidity

The installer converts the audio and the videos with two external programs:

- [FFmpeg](https://ffmpeg.org/download.html "FFmpeg") converts the sound effects, encodes the music and converts the videos. It must be able to write Ogg files (it needs the Vorbis encoder).
- [TiMidity](https://timidity.sourceforge.net/#download "TiMidity") plays the original MIDI music so FFmpeg can encode it. Only the music needs it.

In most GNU/Linux distributions both are available as packages:

| Distribution | Command |
|---|---|
| Debian, Ubuntu | `sudo apt install ffmpeg timidity` |
| Fedora | `sudo dnf install ffmpeg timidity++` |
| Arch | `sudo pacman -S ffmpeg timidity++` |
| macOS (Homebrew) | `brew install ffmpeg timidity` |

On Windows, download a build of FFmpeg and copy `ffmpeg.exe` to a `tools` folder next to the installer, or in the installation directory. TiMidity++ also needs its `timidity.cfg` and the instrument files next to `timidity.exe`.

The installer looks for each program in this order:

1. The program you chose: with **Locate…** in the window (the choice is remembered), or with `--ffmpeg` and `--timidity` in the command line.
2. A `tools` folder in the installation directory, then one next to the installer, then the folder of the installer itself.
3. The system `PATH`.

Every program is run once to check that it works. If one that the installation needs is missing, the installer says so before it starts, and what you would lose without it. The rest can be installed without the audio. To add it later, install the programs and run the installer again with only the sound effects and the music selected.

The silence at the end of each music track (the reverberation that TiMidity renders after the last note) is removed when the music is encoded. Otherwise, the scripts that wait for a track to end, such as the jingle of the inns, would wait for the silence too.

## The installation directory

The installation directory holds the configuration, the converted game data and the saves, and it is where the game runs. By default it is the one the game reads its data from:

| System | Default directory |
|---|---|
| GNU/Linux, macOS | `~/.v-gears/` |
| Windows | `%USERPROFILE%\v-gears\` |

It is created if it doesn't exist. After an installation it has:

| Path | What it is |
|---|---|
| `plugins.cfg`, `resources.cfg` | The configuration of Ogre. |
| `engine/` | The files that come with V-Gears: scripts, screens, fonts, texts... They are replaced on every installation, so changes made there are lost. |
| `defaults/` | The initial game configuration. |
| `game/` | The data converted from the original game, by area (see below). |
| `game/video/` | The videos, if you extracted them. |
| `user/config.cfg` | The configuration of the game. It is created from `defaults/` if it doesn't exist, and never replaced. |
| `user/controls.cfg` | The controls chosen in the game. |
| `user/saves/` | The saved games. |
| `user/screenshots/` | The screenshots taken in the game. |
| `logs/` | `v-gears.log` is the log of the game, `installer.log` the one of the last installation, and `ogre.log` the one of Ogre during it. |
| `install.info` | The record of the installations: the parts installed, with which version of the installer, and whether the last installation finished. See [Verify an installation](#verify-an-installation). |

The converted data in `game/` is grouped by the part of the game that uses it:

| Folder | What it has |
|---|---|
| `kernel/` | Items, materia, characters, the initial savemap and the rest of the kernel data. |
| `field/` | `maps/` and `models/`. |
| `battle/` | `enemies/`, `attacks/`, `formations/`, `models/`, `effects/` (the data of the battle effects), `images/` (their textures) and `scripts/` (the scripts of the models). |
| `world/` | `maps/`, `textures/` (the terrain), `models/`, `scripts/` and the encounters. |
| `ui/` | `images/` and `fonts/`. |
| `audio/` | `music/` and `sounds/`. |
| `video/` | The videos. |

### Installations made by older versions

Older versions kept the files in other places. The game and the installer move them the first time they run: the saves, the controls, the game configuration, the console history and the screenshots to `user/`, and the videos to `game/video/`. Nothing is overwritten. The converted game data has to be installed again. The old `data/` folder is no longer used: delete it, or install with [Clean install](#clean-install), which does it.

During the installation the installer also extracts the install disk to `original_data/`, and writes temporary files to `temp/`. They are deleted at the end, unless you keep them with [Preserve original data](#preserve-original-data).

## Install with the window

Start the installer without arguments:

```Bash
~/V-Gears/build/bin/v-gears-installer
```

It can be started from any directory.

1. In **Final Fantasy VII ISO file**, select the ISO image of the install disk. The installer tells you if the image is valid and supported.
2. In **VGears installation directory**, select where to install (see [The installation directory](#the-installation-directory)). The installer remembers it.
3. Optionally, select **Show advanced options** to choose what to install and how (see [What can be installed](#what-can-be-installed) and [Options](#options)). The defaults install everything, and the estimate under the options shows about how much disk space it will use.
4. Click **Install data**.

The **Audio tools** line shows whether FFmpeg and TiMidity were found, with a **Locate…** link for each.

Before extracting anything, the installer checks that everything is in place: that the ISO is valid, that the directory is writable and has enough free space, that the V-Gears data files and the Ogre plugins can be found, and that the audio tools work. If something is wrong, it tells you what and doesn't start.

The progress bar and the log show how the installation goes. Problems are shown in color: red for errors, orange for warnings. Some warnings about skipped fields or models are expected: they are known limitations of the converter. The installation is finished when the bar reaches 100%.

When it finishes:

- **Verify install** checks that the directory has everything the game needs (see [Verify an installation](#verify-an-installation)).
- **Copy to Android** copies the installation to a phone (see [Copy to Android](#copy-to-android)).
- **Launch game** starts V-Gears from the installation directory.

You can install again, or extract the videos of another disk, without closing the window.

## Install from the command line

Any installation option makes the installer work from the command line, without its window. The simplest installation installs everything to the default directory:

```Bash
v-gears-installer --iso ff7install.iso
```

The command line installer doesn't need a display, so it can be used over SSH, in a container or in a script. In a terminal it shows a progress bar with what it is doing, and writes the warnings (in orange) and the errors (in red) above it. When the output goes to a file or a pipe, it writes a line for each percent and every message, without colors. Set `NO_COLOR` to turn the colors off in a terminal too.

When it finishes, it writes the number of errors and warnings, the first errors, and where the full log is.

### Examples

```Bash
# Everything, to another directory.
v-gears-installer --iso ff7install.iso --output ~/games/v-gears

# Only the field maps and their models (and the kernel data they need).
v-gears-installer --iso ff7install.iso --preset fields

# The battle data, plus the music.
v-gears-installer --iso ff7install.iso --preset battle --with music

# Everything except the music.
v-gears-installer --iso ff7install.iso --without music

# Only some parts.
v-gears-installer --iso ff7install.iso --preset custom --with kernel,fields,field-models

# Start again from nothing, and don't stop on warnings (for scripts).
v-gears-installer --iso ff7install.iso --clean --yes

# Add the videos of a game disk to an installation.
v-gears-installer --iso FF7DISC1.iso

# Check an installation.
v-gears-installer --verify --output ~/games/v-gears
```

### Arguments

| Argument | What it does |
|---|---|
| `-i`, `--iso <file>` | The disk image. The install disk installs the game; game disks 1, 2 and 3 only add their videos to an installation. |
| `-o`, `--output <dir>` | The installation directory. Default: the one the game reads (see [The installation directory](#the-installation-directory)). |
| `-p`, `--preset <name>` | What to install: `everything` (the default), `fields`, `world-map`, `battle`, `media` or `custom`. `custom` starts with nothing. See [Presets](#presets). |
| `--with <parts>` | Install these parts too, separated by commas. See [Parts](#parts). |
| `--without <parts>` | Don't install these parts, separated by commas. The parts that need them are left out too. |
| `--clean` | Delete the data of a previous installation first. See [Clean install](#clean-install). |
| `--keep-originals` | Keep the extracted disk, the temporary files and the original audio and images. See [Preserve original data](#preserve-original-data). |
| `--no-copy-data` | Don't copy the V-Gears data files. See [Copy V-Gears data files](#copy-v-gears-data-files). |
| `--data-dir <dir>` | The V-Gears `data` folder to copy. Default: looked for next to the installer and in the system. |
| `--ffmpeg <file>` | Path to FFmpeg. Default: looked for as explained in [FFmpeg and TiMidity](#ffmpeg-and-timidity). |
| `--timidity <file>` | Path to TiMidity. Looked for like FFmpeg. |
| `-y`, `--yes` | Continue when there are warnings or the audio tools are missing. Without it, the installer stops where the window would ask. |
| `--strict` | End with exit status 3 if the installation finished with errors in its log. Useful in scripts that must not accept a partial installation. |
| `--verify` | Check an installation instead of installing. See [Verify an installation](#verify-an-installation). |
| `--copy-to-android` | Copy the installation to an Android phone connected with USB, with adb (the same as the "Copy to Android" button). The V-Gears app must be installed on the phone. See [Android port](ANDROID.md). |
| `--device <serial>` | With `--copy-to-android`: the phone to copy to, when more than one is connected (see `adb devices`). |
| `--package <name>` | With `--copy-to-android`: the app to copy to, `com.inigovalentin.vgears` (release) or `com.inigovalentin.vgears.debug`. Default: the one that is installed; with both installed it must be given. |
| `--no-user` | With `--copy-to-android`: don't copy the settings and the saved games, which replace the ones on the phone. |
| `--list-parts` | List the parts that can be installed. |
| `--cli` | Use the command line, not the window. Any of the options above already implies it. |
| `-h`, `--help` | Show the usage. |
| `-v`, `--version` | Show the version. |

`--option=value` works too, for example `--preset=fields`.

The window and the command line don't share settings: the command line doesn't use the FFmpeg and TiMidity programs you chose with **Locate…** in the window.

### Exit status

| Status | Meaning |
|---|---|
| `0` | The installation, the extraction or the verification went well. An installation that finished with some errors in its log still returns 0, unless `--strict` is given. |
| `1` | It failed, or it stopped because of a warning or a missing audio tool (use `--yes` to continue anyway), or the verification found something missing. |
| `2` | The command line is wrong. |
| `3` | With `--strict`: the installation finished, but there are errors in its log. |
| `130` | The installation was interrupted (Ctrl+C). The installation directory is incomplete until you install again. |

## What can be installed

### Parts

| Window option | Command line part | What it is | Needs |
|---|---|---|---|
| Extract game data | `kernel` | The kernel data: items, materia, characters, the initial savemap. | |
| Extract field maps | `fields` | The field maps, their scripts, backgrounds and texts. | |
| Extract field 3D models | `field-models` | The models of the characters in the fields, and the data of the minigames (the motorbike chase, the snowboard, the submarine and the chocobo race) and of the reels of the arena, read from `ff7.exe` and the game data. | `fields` |
| Extract world map data | `world-map` | The world map. | the field maps, installed now or before |
| Extract world map 3D models | `world-map-models` | The models of the world map. | `world-map` |
| Extract battle data | `battle-data` | The battle scenes, enemies, formations, attacks and encounters. | |
| Extract battle models | `battle-models` | The battle models and animations, and the meshes, textures and sprites of the effects. | |
| Extract battle effects | `battle-effects` | The effects of the spells, summons, enemy skills and attacks, limits and impacts, recorded from `ff7.exe`. It takes much longer than the other battle parts. | |
| Extract images | `images` | The images of the menus and the windows. | |
| Extract sound effects | `sounds` | The sound effects. | FFmpeg |
| Extract music tracks | `music` | The music. | FFmpeg and TiMidity |
| Extract videos | `videos` | The videos. They are not on the install disk: see [Extract the videos](#extract-the-videos). | FFmpeg |

The fonts are not a part: they are built from the game files in every installation from the install disk, because the game can't show text without them.

A part can't be chosen without what it needs. In the window its option is disabled, and in the command line `--with field-models` alone is an error. When a part is removed, the parts that need it are removed too.

### Presets

| Window | Command line | Parts |
|---|---|---|
| Everything | `everything` | All of them. |
| Field maps and models | `fields` | `kernel`, `fields`, `field-models` |
| World map only | `world-map` | `world-map`, `world-map-models` |
| Battle data | `battle` | `kernel`, `battle-data`, `battle-models`, `battle-effects` |
| Media only (images, sounds, music, videos) | `media` | `images`, `sounds`, `music` |
| Custom | `custom` | None: choose them yourself. |

In the window the options can only be changed by hand with *Custom*. In the command line, `--with` and `--without` change any preset. For a later installation it's useful to install only what you need: for example, leaving out the battle effects saves most of the time of a battle installation.

The world map scripts need the field maps. To install only the world map, install the fields first, or together with it.

## Options

### Copy V-Gears data files

Window: **Copy V-Gears data files** (on by default). Command line: on unless `--no-copy-data`.

Copies the files that come with V-Gears (configuration, scripts, screens, fonts...) to the installation directory. They are taken from the `data/` folder of the repository, or `share/v-gears/` in an installed package. In the command line, `--data-dir` chooses another folder.

The `engine/` and `defaults/` folders of the installation are replaced. Your files in `user/` are not touched: `user/config.cfg` is only created if it doesn't exist. Without this option, the installation directory must already have the V-Gears files.

### Clean install

Window: **Clean install** (off by default). Command line: `--clean`.

Before installing, deletes what a previous installation wrote: the converted game data in `game/`, the V-Gears files in `engine/` and `defaults/`, the temporary files in `temp/`, the extracted disk in `original_data/` and the `data/` folder of older versions. A new installation then starts from nothing, without old files of parts you don't install this time.

It keeps:

- Your files in `user/`: saved games, controls, configuration and screenshots.
- The logs, and the files in the root of the installation directory, such as `plugins.cfg`.
- The videos (`game/video/`), because they come from the game disks and the install disk can't put them back.

It needs **Copy V-Gears data files**, because the V-Gears files are deleted too. It only deletes in a directory that is a V-Gears installation (it has `plugins.cfg` and `resources.cfg`). The window asks before deleting anything.

### Preserve original data

Window: **Preserve original data** (off by default). Command line: `--keep-originals`.

To convert the game, the installer extracts the install disk and some original files: the WAV sound effects, the MIDI music, the TEX images and the temporary files of the models. V-Gears doesn't use them, so they are deleted when the installation is complete. This option keeps them, for example to study the original files. It uses about 1 GB more.

## Extract the videos

The videos are not on the install disk, but on the PC game disks 1, 2 and 3. To get them, run the installer once for each disk, with the same installation directory:

- In the window, select the disk's ISO and click **Install data**.
- In the command line, run `v-gears-installer --iso FF7DISC1.iso` (and the same for the other two disks).

The installer detects a game disk, extracts only its videos to `game/video/` and doesn't touch anything else. Several disks have the same videos, so those already installed are skipped. The options don't apply to a game disk, and `--clean` can't be used with one.

The engine can't decode the original AVI files (Duck TrueMotion 2 codec), so the installer uses FFmpeg to convert each video to a folder of JPEG frames, an `.ogg` sound track (if the video has sound) and a `movie.xml` with the frame count and the frame rate. The videos that carry camera data for the field background also get a `camera.cam` file. The engine's movie player draws the frames and plays the sound. FFmpeg is therefore needed to install the videos.

<!-- TODO(review): confirm the exact output layout under game/video/ (folder per movie, file names) after a fresh install, and which movies play in game. -->

## Battle data

The battle installation has three parts, that can be installed separately:

- **Battle data** (`battle-data`): the battle scenes, the enemy and formation data, the attacks, and the field and world map encounter tables.
- **Battle models** (`battle-models`): the models and animations of the battles, the scripts that play them, the cameras, and the meshes, textures and sprites of the effects (`magic.lgp`).
- **Battle effects** (`battle-effects`): the effects of the spells, summons, enemy skills, enemy attacks, limit breaks and physical hits. The installer runs the code of each one in `ff7.exe`, in an x86 emulator, and writes down what it draws and sounds.

Recording the effects is by far the slowest step of the installation (about 25 minutes with a debug build of the installer), so leave it out to reinstall the other battle parts quickly. To get all three, select the *Battle data* preset in the window, or use `--preset battle`.

While recording, the log says which effects aren't exact, and warns about the few that can't be recorded. Both are expected: see [TODO](TODO.md#battle-effects-that-are-missing) for what is missing.

## Verify an installation

**Verify install** in the window, or `v-gears-installer --verify` in the command line (with `--output` for a directory other than the default), checks that the installation directory has everything the game needs. It lists what is missing, grouped by part.

It only checks that the files exist, it doesn't open them. If you skipped a part on purpose (for example the music), its files are expected to be missing. The Ogre plugins listed in `plugins.cfg` are looked for where the game looks for them: the installation directory, the directory of the game, and the Ogre directories of the system.

It also reads `install.info`, the record that the installer keeps of the installations, and reports:

- An installation that didn't finish, because it was interrupted (Ctrl+C, closing the window) or it failed.
- The parts that were converted by an older installer: when a new version of the installer converts something differently, the parts that convert it have to be installed again. Installing only those parts is enough, and the others stay as they are.
- An installation without a record, made before the installer kept one. Its data may be outdated.

The game checks the same record when it starts, and writes a warning if the data has to be installed again.

## Copy to Android

The Android app has no installer: the data is installed on the computer as usual and then copied to the phone, which takes about 2 GB per app. **Copy to Android** (next to **Verify install**), or `v-gears-installer --copy-to-android` (see [the arguments](#arguments)), does it with `adb`.

Before copying:

1. Install the V-Gears APK on the phone (`com.inigovalentin.vgears` for the release app, `com.inigovalentin.vgears.debug` for the debug one; both can be installed). The installer doesn't install it.
2. Open the app once, so Android creates its folder. Without data it shows a message that says to install it from a computer.
3. Install `adb` on the computer (on Debian, `sudo apt install adb`), enable the developer options of the phone, turn on **USB debugging** in them, connect the phone with a USB cable and accept the question about trusting the computer.

The window looks for `adb` and for the phone, and explains what is missing. With more than one phone connected it asks for one, and with both apps installed it asks which one to copy to (in the command line, `--device` and `--package`). Then press **Copy to the phone** and wait for it to end. The settings and the saved games of the computer are copied too and replace the ones on the phone, unless you untick **Copy the settings and the saved games** (`--no-user`). Copying again updates the data after installing parts again.

The files are copied as the `shell` user of adb, and some phones (seen on Android 16) don't let the app use them. The installer opens their permissions when the copy ends, so nothing else has to be done.

## Troubleshooting

- **The installation can't start.** The installer lists what is wrong. The most common problems are an ISO that isn't the PC install disk, a directory without enough free space, and missing Ogre plugins.
- **The sounds or the music are missing.** FFmpeg or TiMidity were not found or didn't work. Install them and run the installer again with only the sound effects and the music.
- **The battles have no effects.** The *battle effects* part wasn't installed, or the log says that they can't be recorded: the installer needs the `ff7.exe` of the install disk, and only knows the one of the supported PC version. `--verify` reports missing effects.
- **Warnings and errors in the log.** Some fields and models are skipped by known limitations of the converter, and some original files are dummies. A few dozen warnings and errors are normal. The full log is in `logs/installer.log`, and the log of Ogre in `logs/ogre.log`.
- **Copy to Android doesn't find the phone.** `adb devices` has to list it as `device`: not `unauthorized` (accept the question on the phone) or empty (USB debugging is off, or the cable only charges).
- **The Android app says it has no game data, or stops with "Permission denied".** The app has to be installed and opened once before copying, and the copy has to finish (it opens the permissions at the end). Copy again.
- **Old or wrong files after reinstalling.** Install again with **Clean install** (`--clean`).
- **The game says the data must be installed again.** The last installation didn't finish, or some parts were installed by an older installer. Run `v-gears-installer --verify` to see which, and install them again.

## Next steps

- [Run V-Gears](RUN.md "Run V-Gears")
