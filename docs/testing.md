# Testing: headless runs, the mailbox and scripted input

Runs are headless (no window) and muted; screenshots are the game's own
framebuffer. Pin the clock so the manual check asks for the same page:

```
set DOS32_EPOCH=788918400
rem the manual check (page 37) and the main menu, scripted by time
build\geoscape.exe --headless --seconds 60 --keys "<keys>" --shot 55 menu.bmp
```

`sh tools/keys.sh` prints the `--keys` from launch to the main menu (English,
the code for page 37, Enter); `sh tools/newgame.sh` goes on to a base on the
Geoscape. Timed keys are real seconds and can drift on a loaded machine; the
mailbox doesn't.

| Flag | |
|---|---|
| `--game DIR` | your copy of the game (default `game`) |
| `--data DIR` | the folder the game runs in, seen as `C:\` (default `data`; made from `--game` on first run) |
| `--args A` | the program's command tail (default `"0"` for the Geoscape, `"1"` for the tactical); given, the Geoscape does not chain |
| `--headless` | no window |
| `--scale MODE`, `--look natural\|vivid`, `--fullscreen`, `--windowed`, `--gdi`, `--no-pad` | the window (pcrecomp's presenter): the scaling, the color, fullscreen or not, GDI instead of Direct3D, the pad off |
| `--seconds S` | quit after S seconds |
| `--shot S FILE` | save the screen at S seconds (up to 16) |
| `--keys "S:what,..."` | at S seconds: a key (`enter`, `esc`, `0`..`9`, `a`..`z`, `f1`.., `key+S` holds it), or the mouse in 320x200 pixels: `click@X;Y`, `rclick@X;Y`, `move@X;Y` |
| `--tkeys`, `--tshot` | the same, passed to the tactical program when the Geoscape starts it |
| `--mailbox FILE` | read commands from FILE as they arrive (below) |
| `--log` | log the DOS host's calls |
| `--mute`, `--wav FILE` | no sound device (`PCRECOMP_MUTE=1` too); the mix into a WAV, with the card on the bus |
| `--nosound` | no Sound Blaster on the bus. A headless run has none unless `--wav` asks: with the card there, start-up takes longer and the manual check asks a different page, which the scripted keys can't foresee |

Environment: `DOS32_EPOCH` pins the clock; `XCOM_PACE` sets the seconds each
keyboard poll takes (default 0.02 in the Geoscape; 0 runs the calendar flat
out).

## The mailbox

With `--mailbox FILE`, the host reads FILE about five times a second, does
each line (0.4 s apart), and deletes it:

| Line | |
|---|---|
| a key or mouse action | as in `--keys`, without the time |
| `shot PATH` | save the screen |
| `pace S` | set the keyboard-poll pace |
| `where` | print the lifted function running and code addresses on the stack |
| `peek ADDR N` | print N guest dwords from ADDR (hex) |
| `quit` | stop |

The tactical program started by the Geoscape gets the same `--mailbox`, so
one file drives the whole game. The route to the Battlescape, from a save
made on 1 Jan with a base in central Africa: load it, `pace 0` and
1 Hour until UFO-1 is detected (8 Jan), `pace 0.02`, Centre, Intercept,
Skyranger-1, click the UFO, OK, and wait for "Begin Mission?". YES, the
briefing's OK, the equip screen's OK, a click past "Turn 1", then click a
soldier and a free tile.

## The live input check

```
py -3 tools/livecheck.py
```

Starts the windowed `geoscape.exe` on a private, invisible desktop with a
unique name, posts real window messages (a click on English, the code typed
key by key, Enter), and passes if the main menu comes up in the game's
framebuffer. The process is ended by its own handle.
