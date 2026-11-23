# Notice

The MIT license in [LICENSE](LICENSE) covers what is ours in this repository:
the lift driver (`run_lift.py`), the host window (`src/runtime/main.c`), the
build scripts, the tools and the documentation. It does not cover the game.

*UFO: Enemy Unknown* / *X-COM: UFO Defense* is © 1994 MicroProse (now
Take-Two Interactive), developed by Mythos Games, and is not ours to license.
Its programs, data, music and films are not in this repository and are
excluded by `.gitignore`.

- You need your own copy of the game, and its manual, to use any of this.
- Lifted code is a derivative work of the binary it came from. Anything the
  pipeline writes into `work/`, `analysis/`, `data/` or `src/recomp/gen/`
  carries whatever license the original carries, not this one.
- No crack is used. The copy this was developed against had its manual check
  defeated; `run_lift.py` restores the original check (docs/bringup.md).

## Where the code comes from

| Path | From | License |
|---|---|---|
| `run_lift.py`, `build.cmd`, `src/runtime/main.c`, `tools/disas.py` | our [Gabriel Knight recomp](https://github.com/sp00nznet/gk1-recomp), from Wacky Wheels and Theme Park | MIT (ours) |
| `tools/livecheck.py` | ours, after Johnny Castaway's `hiddenrun.py` | MIT (ours) |
| the DOS/4GW host and the LE lifter (not vendored; built from a checkout beside this one) | [pcrecomp](https://github.com/sp00nznet/pcrecomp), `xcom` branch | MIT (ours) |

There is no third-party code in this repository. The game is lifted from
MicroProse's own programs, not reimplemented: nothing here is taken from
[OpenXcom](https://openxcom.org/) (GPL-3), whose code was not read.

## References

- [UFOpaedia](https://www.ufopaedia.org/), the X-COM wiki's file format pages
  (saves, `MISSDAT\`), for reading the hand-off files by hand. No tables or
  code were copied from them.
