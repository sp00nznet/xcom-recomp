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

## v0.1.0 (2026-11-23)

- `GEOSCAPE.EXE` and `TACTICAL.EXE` lifted, 0 errors, each in a host of its own.
- The language screen, the manual check (restored where the copy had it
  defeated), the main menu, a new game, the Geoscape with a base, time,
  UFOs, craft, saving and loading.
- The `GO.COM` loop in the host: a mission hands off to the Battlescape, which
  loads the map and moves soldiers.
- Headless runs, the mailbox, `tools/livecheck.py` for live input.
