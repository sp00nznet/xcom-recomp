# Roadmap

## Next
- Sound on the Steam release: answer DIGPAK (`int 66h` 688h-6A0h, the effects) and MIDPAK
  (`MUSIC.COM`, XMIDI through an AdLib driver from `SOUND\DRIVERS.CAT`, the music) in the host,
  on pcrecomp's Sound Blaster and OPL3. `SOUND\SNDSTART.EXE` loads both before the game.
- Finish a mission and return to the Geoscape (`GEOSCAPE.EXE "1"`), then a
  second mission: the full loop.
- A conformance harness: boot, menu, new game, Geoscape, hand-off,
  Battlescape, as milestones with a pass count, driven through the mailbox.
- `INTRO.EXE`: lift and run it before the Geoscape, as `UFO.BAT` does.

## Then
- One window across the hand-off (today the tactical program opens its own).
- Linux and macOS.
