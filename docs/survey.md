# Survey: the programs and how they hand off

The copy surveyed is UFO: Enemy Unknown v1 (DOS, 1994; `README.TXT` says
"UFO: ENEMY UNKNOWN V1"), English, French and German in one install. The
executables were read as files and lifted; none were run, in DOSBox or
anywhere else.

## Executables

| File | What | Format |
|---|---|---|
| `GO.COM` | the game loop: a batch file compiled with BAT2EXEC 1.5 | DOS .COM |
| `INTRO.EXE` | the intro film (`UFOINTRO\UFOINT.FLI`) | Watcom C/C++ 32, LE, DOS/4GW stub |
| `UFOEXE\GEOSCAPE.EXE` | language screen, manual check, menus, the globe, bases, research, craft, saves | Watcom C/C++ 32, LE, DOS/4GW stub |
| `UFO2EXE\TACTICAL.EXE` | the Battlescape: map building, equip screen, turns, units, the AI | Watcom C/C++ 32, LE, DOS/4GW stub |
| `RUNEXE\RUN.EXE` | a Watcom runner that reads `missdat/code.dat`; `GO.COM` does not use it | Watcom C/C++ 32, LE |
| `DOS4GW.EXE` | Rational Systems' DOS/4GW 1.9x extender, loaded by each program's stub | — |
| `SETUP.EXE`, `INSTALL.EXE`, `MPSCOPY.EXE` | sound setup, installer | 16-bit DOS |

No packer: each LE image is stored plain after a standard Watcom stub (the
stub's `e_lfanew` points straight at the `LE` header). There is no bound
extender to strip.

`UFO.BAT` and `FULL.BAT` run `intro` and then `go`; `SMALL.BAT` runs `go` only.

## The hand-off (GO.COM)

Decoded from the compiled batch:

```
cls
set dos4g=quiet
UFOEXE\geoscape "0"
:BEGIN
if errorlevel 2 ... UFO2exe\tactical "1"
UFOEXE\geoscape "1"
... goto BEGIN
:END
```

What the programs do, read from the lifted code and checked in runs:

- `GEOSCAPE.EXE "0"` is a fresh start: the language screen and the manual
  check (the flag at `0x45635C` is set from the argument). `"1"` comes back
  from a battle.
- Quit to DOS exits with **0**. When a craft lands and the player begins a
  mission, the Geoscape writes `MISSDAT\` (`mission.dat`, `geodata.dat`,
  `uniref.dat`, `unipos.dat`, `obposref.dat` and the campaign state) and exits
  with **2**.
- `TACTICAL.EXE "1"` reads `missdat/mission.dat` and `missdat/saveinfo.dat`.
  If the word at offset 0x26 of `saveinfo.dat` is set, it loads a saved battle
  from the folder named in `missdat/direct.dat` (`game_N`); otherwise it builds
  a new battle from `mission.dat`.

The host plays `GO.COM`'s part (`src/runtime/main.c`): while the Geoscape
exits with 2 it runs `tactical.exe` beside it, then the Geoscape again with
`"1"`.

## Extender and memory model

Flat 32-bit, DOS/4GW: DPMI (`int 31h`) for memory and selectors, DOS
(`int 21h`) for files, the BIOS for video mode 13h (320x200x8), the mouse
through `int 33h`, the keyboard through IRQ 1 and port 60h, and the timer
reprogrammed (PIT channel 0, `int 08h` hooked). pcrecomp's `runtime/dos32`
answers all of it; the LE objects load at `0x400000`.

## Interrupts and ports seen

| | |
|---|---|
| `int 21h` | files, `0Bh` keyboard poll (the Geoscape's main loop, ~20,000 a second unpaced), `25h/35h` vectors, `2Ah/2Ch` date and time, `2Bh/2Dh` set date and time at exit, `4Ch` exit |
| `int 1Ah` | `02h` read the CMOS clock (at exit, to set the DOS time back after the timer was sped up) |
| `int 31h` | DPMI memory |
| `int 33h` | mouse |
| ports | `3DAh` retrace, `3C8h/3C9h` DAC, `40h/43h` PIT, `21h` PIC mask; `220h-22Fh` (Sound Blaster DSP reset), `388h` (AdLib detection) |

## Sound

`SOUND.CFG` (10 bytes, written by `SETUP.EXE`) as shipped selects a Sound
Blaster at port 220h, IRQ 7, DMA 1. The drivers are built into the programs
(no `.DRV` files); music is in `SOUND\*.CAT` for AdLib, Roland and the
General MIDI patches (`LAPC1.PAT`), samples in `SOUND1.CAT`/`SOUND2.CAT`.
dos32 has no sound card on the bus, so the DSP reset fails ("ResetDSP
Failed.") and the game carries on silent. Music would need an OPL emulator
under a permissive licence (MIT/BSD/zlib) in dos32; none is in pcrecomp yet,
so for now the game is muted.

## File formats

The game's own code reads its files; nothing here parses them. For reading
saves and `MISSDAT\` by hand, the [UFOpaedia](https://www.ufopaedia.org/)
file format pages were the reference (credited in [NOTICE.md](../NOTICE.md)).
