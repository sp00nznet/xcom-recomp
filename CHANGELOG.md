# Changelog

## [Unreleased]

### Fixed
- `build.cmd`, which Setup runs, takes a pcrecomp path with a space in it.

## [0.1.0] - 2026-12-04

- Built from X-COM: UFO Defense as sold on Steam (2K Games' re-release, its `XCOM` folder):
  `run_lift.py` pins its `GEOSCAPE.EXE`, `TACTICAL.EXE` and `INTRO.EXE`, which lift with 0
  errors (1,878 and 1,647 functions), and takes them as they are. The re-release asks no
  manual code (its start-up never calls the check), so neither does the recompiled game, and
  `run_lift.py --code` is gone.
  Its sound goes through DIGPAK and MIDPAK, resident drivers on `int 66h` that the host doesn't
  answer yet, so this build is silent; the Sound Blaster and OPL3 below are what they would play on.
  The setup finds the game in your Steam libraries; `launcher.json` names its Steam folder.

- `Setup.cmd` / `tools/setup.ps1`: checks and installs the tools (Python with pefile and
  capstone, Git, pcrecomp, Visual Studio 2022 with clang-cl), copies Steam's X-COM into `game\`,
  lifts `GEOSCAPE.EXE` and `TACTICAL.EXE`, builds them and leaves an `X-COM` shortcut.
  `setup.sh` (Windows only for now), `launcher/launcher.json` and the installer workflow (an
  installer on every push to `main`, a release file on a `v*` tag).

- Builds against pcrecomp main: the `xcom` branch landed as pcrecomp#205 (the
  pinned clock, keyboard-poll pacing, the CMOS clock), with #203 (DOS
  functions that load ds) under it.
- The window is pcrecomp's shared presenter (`runtime/present`, pcrecomp#213) in place of a
  plain GDI one, in both programs: Direct3D 11 with five scalings (F12), vivid color (F9),
  borderless fullscreen (F11, Alt+Enter), the F10 settings menu and `xcom.ini`, the picture at
  4:3, and an Xbox pad whose left stick is the mouse (`controller.ini`, pcrecomp#219). The
  Geoscape's window is hidden while the Battlescape's is up. `--scale`, `--look`,
  `--fullscreen`, `--windowed`, `--gdi` and `--no-pad`.
- Sound: the game's own code drives a Sound Blaster (its effects) and the AdLib's FM chip (its
  music); pcrecomp's `sb.c` puts one on the bus at 220h, IRQ 7, DMA 1, as SOUND.CFG names, on
  ymfm's OPL3 (pcrecomp#220): the menu's theme, the Geoscape's music and the effects, and the
  intro's (INTRO.EXE, now lifted too).
  `--mute` (or `PCRECOMP_MUTE=1`) keeps the sound device closed, `--wav FILE` writes the mix,
  and `--nosound` takes the card off the bus; a headless run has no card unless `--wav` asks.
- The mailbox's `peek ADDR N` (guest dwords), as Syndicate's.

- `GEOSCAPE.EXE` and `TACTICAL.EXE` lifted, 0 errors, each in a host of its own.
- The language screen, the main menu, a new game, the Geoscape with a base, time,
  UFOs, craft, saving and loading.
- The `GO.COM` loop in the host: a mission hands off to the Battlescape, which
  loads the map and moves soldiers.
- Headless runs, the mailbox, `tools/livecheck.py` for live input.
