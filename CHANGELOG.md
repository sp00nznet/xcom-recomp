# Changelog

## Unreleased

- Builds against pcrecomp main: the `xcom` branch landed as pcrecomp#205 (the
  pinned clock, keyboard-poll pacing, the CMOS clock), with #203 (DOS
  functions that load ds) under it.

## v0.1.0 (2026-11-23)

- `GEOSCAPE.EXE` and `TACTICAL.EXE` lifted, 0 errors, each in a host of its own.
- The language screen, the manual check (restored where the copy had it
  defeated), the main menu, a new game, the Geoscape with a base, time,
  UFOs, craft, saving and loading.
- The `GO.COM` loop in the host: a mission hands off to the Battlescape, which
  loads the map and moves soldiers.
- Headless runs, the mailbox, `tools/livecheck.py` for live input.
