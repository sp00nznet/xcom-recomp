# X-COM: UFO Defense — Static Recompilation

Static recompilation of **UFO: Enemy Unknown** / **X-COM: UFO Defense**
(Mythos Games / MicroProse, 1994), the DOS version, to native Windows
programs. The game is three 32-bit Watcom C/C++ programs run under DOS/4GW:
`GEOSCAPE.EXE` (the menus, the globe, the bases), `TACTICAL.EXE` (the
Battlescape) and `INTRO.EXE`. Each is lifted to C and built into a host of its
own. The batch file that loops them, `GO.COM`, becomes a few lines in the
host. No emulator, no DOSBox.

Built on the [pcrecomp](https://github.com/sp00nznet/pcrecomp) toolchain
(main, from pcrecomp#205): its LE front end lifts the programs, and its DOS/4GW host
(`runtime/dos32`) answers DOS, DPMI, the BIOS, the VGA, the timer, the
keyboard and the mouse. The lift driver and the host window come from the
[Gabriel Knight recomp](https://github.com/sp00nznet/gk1-recomp).
This is not [OpenXcom](https://openxcom.org/), a separate engine that
reimplements the game: this runs MicroProse's own code, recompiled.

![The Geoscape: a base in Africa, time running](docs/screenshots/geoscape.png)

## What the remaster adds

- **Its own window**: pcrecomp's shared presenter, Direct3D 11 (GDI if that is missing),
  resizable, or borderless fullscreen with F11 or Alt+Enter; sharp at any size and on high-DPI
  screens, and it opens where you left it.
- **Scaling** (F12): sharp-bilinear by default, smooth, CRT, nearest, or whole multiples only;
  **vivid color** with F9.
- **A settings menu** (F10, or right-click beside the picture): scaling, color, fullscreen and
  the pad, kept in `xcom.ini` for the Geoscape and the Battlescape alike.
- **An Xbox pad**: the left stick is the mouse, A and B its buttons; `controller.ini` beside
  the exe maps the rest.
- **Sound**: not yet. The Steam release plays its effects and music through DIGPAK and MIDPAK,
  sound drivers that stay resident in DOS (`int 66h`), and the host doesn't answer them yet, so
  the game runs silent.
- **A headless mode** for tests: `--headless` with scripted keys, clicks and screen grabs, and
  `--wav` for what the card played.

The game is shown at 4:3, as its monitors did, 320x200 with tall pixels. The Battlescape opens
its window where the Geoscape's was, and the Geoscape's is hidden while it is up. The window is
pcrecomp's `runtime/present`, shared with the other recompiled DOS games.

## Getting Started

You need **your own copy** of *X-COM: UFO Defense* from Steam (2K Games'
re-release: the DOS game in its `XCOM` folder, which Steam runs in DOSBox).
GOG sells the same re-release; its files should match, but only Steam's have
been tried. Nothing from
the game is in this repository or downloaded for you; everything is built on
your machine from your copy. It asks no code from the manual: the re-release
took the check out.

### The installer

1. Download `XCOM-Recomp-Installer-windows-x64.exe` from the
   [latest release](https://github.com/sp00nznet/xcom-recomp/releases). It isn't
   signed: if Windows SmartScreen asks, click **More info**, **Run anyway**.
2. It finds X-COM in your Steam libraries (or choose its folder,
   `steamapps\common\XCom UFO Defense`), then **Build**. It downloads this repository and pcrecomp, installs Python, Git
   and the Visual Studio Build Tools if they are missing, and runs the setup
   script below with a progress bar.
3. Click **Play**.

It is [recomp-launcher](https://github.com/sp00nznet/recomp-launcher) with
this repository's `launcher/launcher.json`; nothing of the game is in it.

### The setup script

1. Download this repository (the green **Code** button, then **Download ZIP**)
   and unzip it somewhere with 1 GB free.
2. Windows: double-click **`Setup.cmd`**. Linux and macOS: not yet
   (`setup.sh` says so and stops).
3. Play with the **`X-COM`** shortcut in that folder.

The script checks for Python 3.10+ (with `pefile` and `capstone`), Git, the
pcrecomp toolkit (cloned beside this folder) and Visual Studio 2022 with
clang-cl, and asks before installing any of them (`-Yes` answers yes to every
install). It finds the game in your Steam libraries, or asks where it is
(`Setup.cmd -GameDir "D:\Steam\steamapps\common\XCom UFO Defense"` skips the
question), copies its `XCOM` folder into `game\`, lifts `GEOSCAPE.EXE` and `TACTICAL.EXE`
and builds them as below. A rerun skips finished steps; if it stops, it says
why in one sentence and the details are in `setup.log`.

### Building by hand

1. Install Python 3.10+ with `pefile`, `capstone` and `Pillow`, Visual Studio
   2022 with clang-cl, CMake and Ninja.
2. Clone [pcrecomp](https://github.com/sp00nznet/pcrecomp) beside this folder.
3. Copy Steam's `XCom UFO Defense\XCOM` folder to `game\` (so
   `game\UFOEXE\GEOSCAPE.EXE` exists).
4. Lift and build:

   ```
   py -3 run_lift.py geoscape
   py -3 run_lift.py tactical
   build.cmd
   ```

5. Play: `build\geoscape.exe`. The first run copies `game\` to `data\`; the
   game runs there, so saves and mission hand-off files never touch your copy.

## Status

**v0.1.0, early alpha: a new game to the Geoscape, and a Battlescape mission
in which soldiers move; no sound yet.** Both main programs lift with 0 errors.

| Stage | State |
|---|---|
| Version recompiled | X-COM: UFO Defense, the Steam release (SHA-1s pinned in `run_lift.py`) |
| Lift: `GEOSCAPE.EXE` | 1,878 functions, 0 errors |
| Lift: `TACTICAL.EXE` | 1,647 functions, 0 errors |
| Lift: `INTRO.EXE` | `run_lift.py intro` builds `build\intro.exe`; the Geoscape doesn't run it first yet |
| Language screen, main menu | ✅ (the Steam release asks no manual code) |
| New game: difficulty, base placement and naming | ✅ |
| Geoscape: the globe, day and night, time at every speed, UFO detection, craft launches, saving and loading | ✅ |
| Hand-off: the Geoscape writes `MISSDAT\`, exits 2, the host runs the tactical program | ✅ |
| Battlescape: the equip screen, the turn screen, the map, selecting and moving soldiers | ✅ |
| Back to the Geoscape after a mission | untested |
| Live mouse and keyboard in the window | ✅ (`tools/livecheck.py`) |
| Sound and music | not yet: the Steam release's DIGPAK (effects) and MIDPAK (music) drivers, `int 66h`, aren't answered, and the game runs silent |
| Linux, macOS | not yet |

[docs/bringup.md](docs/bringup.md) is the log of each wall and its fix,
[docs/survey.md](docs/survey.md) the programs and how they hand off, and
[ROADMAP.md](ROADMAP.md) what comes next.

## Screenshots

Real output of the recompiled programs, saved from the game's own
framebuffer:

| | |
|---|---|
| ![The language screen](docs/screenshots/language.png) | ![The main menu](docs/screenshots/main-menu.png) |
| ![Placing the first base](docs/screenshots/base-site.png) | ![A UFO detected](docs/screenshots/ufo-detected.png) |
| ![The Skyranger lands](docs/screenshots/begin-mission.png) | ![The briefing](docs/screenshots/briefing.png) |
| ![Equipping a soldier](docs/screenshots/equip.png) | ![The Battlescape](docs/screenshots/battlescape.png) |

## Documentation

- [docs/survey.md](docs/survey.md): the executables, the extender and memory model, the hand-off, interrupts and ports, sound
- [docs/bringup.md](docs/bringup.md): every wall so far and its fix
- [docs/testing.md](docs/testing.md): headless runs, the mailbox, scripted input, the live input check
- [docs/sound.md](docs/sound.md): how the game drives its sound, and what the host still lacks
- [ROADMAP.md](ROADMAP.md), [CHANGELOG.md](CHANGELOG.md), [CONTRIBUTING.md](CONTRIBUTING.md)

## Contributors

See **[CONTRIBUTORS.md](CONTRIBUTORS.md)** for who did what. Thank you, all of
you.

## License

MIT for this repository's own code ([LICENSE](LICENSE)). UFO: Enemy Unknown /
X-COM: UFO Defense is © 1994 MicroProse (now Take-Two Interactive); none of
its files, and nothing generated from them, is in this repository
([NOTICE.md](NOTICE.md)).
