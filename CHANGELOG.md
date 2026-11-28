# Changelog

## Unreleased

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

## v0.1.0 (2026-11-23)

- `GEOSCAPE.EXE` and `TACTICAL.EXE` lifted, 0 errors, each in a host of its own.
- The language screen, the manual check (restored where the copy had it
  defeated), the main menu, a new game, the Geoscape with a base, time,
  UFOs, craft, saving and loading.
- The `GO.COM` loop in the host: a mission hands off to the Battlescape, which
  loads the map and moves soldiers.
- Headless runs, the mailbox, `tools/livecheck.py` for live input.
