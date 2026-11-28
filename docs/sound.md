# Sound

X-COM has no sound library: its own code drives a Sound Blaster for its effects and the AdLib's
FM chip for its music (or a Roland LAPC-1 through an MPU-401). pcrecomp's `runtime/dos32/sb.c`
puts a Sound Blaster Pro on the bus, with its FM chip on ymfm's OPL3, and the host's mixer plays
it (pcrecomp#220). The addresses below are GEOSCAPE.EXE's.

## What the game does

| | |
|---|---|
| `SOUND.CFG` | ten bytes, read at start (0x436BE8) into 0x45F3E6: the effects card (word: 0 Sound Blaster, 1 Gravis, 2 none), the base port (word, 220h), the IRQ (byte, 7), the DMA channel (byte, 1), the music card (word: 0 AdLib/Sound Blaster, 1 Roland LAPC-1, 2 none). The installer's choices, `SETUP.EXE`'s menus |
| Effects | the DSP reset at 220h, the speaker on, a time constant of 84h (8,064 Hz), then 1 KB single-cycle blocks (14h) on DMA channel 1, one after another: the game polls the 8237 for the end of each block rather than taking the card's IRQ, and fills the buffer between blocks |
| Music | an FM write function at 0x437C46 (index to 388h, data to 389h, with the delay loops of reads an AdLib needs); `sub_0043740B(0x80 + n)` asks for track n of `SOUND\ADLIB.CAT`, and the timer's handler (int 8, 80 Hz) plays it: the main menu's theme once the manual check is passed, then the Geoscape's music, and other tracks as events call for them (eight call sites) |

The intro (INTRO.EXE) plays its film's music and effects the same way, from `SOUND\AINTRO.CAT`
and `INTRO.CAT`.

## The card and the manual check

With the card on the bus, start-up takes longer, and the manual check (whose page comes from the
game's random numbers) asks a different page each run, where a run with no card asks page 37
with `DOS32_EPOCH` pinned. A player reads the page off the screen; the scripted runs in
[testing.md](testing.md) can't, so a headless run has no card unless `--wav` asks for one, and
`--nosound` takes it away in a window (`tools/livecheck.py` uses it). A run driven through the
mailbox can read the page instead: `where` gives the stack pointer, and with `peek` the check's
frame is its 20-byte input buffer, zero until a key is typed, then the page.

## Checking it

`--wav FILE` (with `--headless` or `--mute`) writes what the card played. The intro, headless for
150 s: RMS 600-6,600 through every scene (silent only between two scenes and after the end),
17,397 FM writes and 1,543 DSP blocks; its spectrogram shows the music's note lines and chord
changes and the effects' broadband hits. The Geoscape program, driven through the mailbox past
the manual check to a new game, for 330 s: the menu's theme from 36 s, then music without a
break through the new game's screens and the Geoscape (RMS 300-3,000), with the effects over it.
`SB_LOG=1` traces the DSP's commands, the DMA set-up and
the FM writes each second:

```
set SB_LOG=1
build\intro.exe --headless --seconds 150 --wav intro.wav
```
