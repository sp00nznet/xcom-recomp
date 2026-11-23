# Bring-up log

Each wall on the way, and its fix. Runs are headless (`--headless`), muted, and
screenshots come from the game's own framebuffer.

## 1. First lift: the language screen on the first run

`run_lift.py geoscape` (Gabriel Knight's driver, without its Sierra drivers):
2,030 functions, 0 errors. The first headless run reached the English /
Deutsche / Francais screen with nothing else changed.

## 2. The manual check, and a copy that came cracked

The game asks for an eight-digit code from page N of the manual. The page is
`13 + 2*(rand(48)+1)`, and the code is entry `(page-13)/2` of a table of 50 in
the program (entry 0 is the example on screen, page 13). The check is at
`0x405AC0`.

In the copy surveyed, the two branches after the comparison
(`0x405C3D`, `0x405C42`) were NOPs: someone had defeated the check, and any
code passed. This project does not run cracks. `run_lift.py` puts the
branches back (`je 0x405C4D`, `jne 0x405C4D`, the retry path; `UNCRACK`), so
the recompiled game asks and checks as MicroProse shipped it. A wrong code is
asked again, and the right one goes on to the menu. Both were checked.

The page comes from the clock, so tests pin it: `DOS32_EPOCH=<unix seconds>`
(new in pcrecomp's dos32) fixes the start date and time. With
`DOS32_EPOCH=788918400` the game asks for page 37.

## 3. The Geoscape ran at the speed of the CPU

At the slowest speed ("5 Secs") a day and a half went by in ten seconds. The
Geoscape steps game time between keyboard polls (`int 21h AH=0Bh`) with
nothing else holding it back. It ran too fast on fast PCs in 1994 as well.
dos32 now takes `dos32_kbhit_idle`, the seconds each poll takes, and the host
sets 20 ms for the Geoscape (`XCOM_PACE` overrides it; `0` is flat out, handy
for waiting out the calendar in tests).

## 4. Scripted input on a loaded machine

Fixed real-time `--keys` drifted from run to run on a busy machine (a click
for New Game landed on Load). dos32's virtual clock fixed the drift but ran
about six times slower than real time (every retrace poll costs a guest
microsecond). Instead, `--mailbox FILE` reads commands as they arrive (keys,
clicks, `shot`, `pace`, `where`, `quit`), so a test can look at the
screen before it acts. `work/` scripts drove every milestone this way.

## 5. Stuck on the way out: the CMOS clock

After the mission briefing the Geoscape froze. `where` (the lifted function
running) said `0x401C9D`: on exit the game puts the PIT back and waits for the
CMOS clock's second to turn over (`int 1Ah AH=02h`) so it can set the DOS
time. dos32 answered only `AH=00h`, so the second never changed. dos32 now
answers `AH=02h` and `04h` (time and date, BCD, from the guest clock) and
accepts `int 21h 2Bh/2Dh`.

## 6. Exit code 2 is the mission, not Quit

With the exit fixed, the Geoscape left with code 2. Quit to DOS leaves with 0.
The host's `GO.COM` loop had it backwards; it now runs the tactical program
while the Geoscape exits with 2.

## 7. The Battlescape

`run_lift.py tactical`: 1,807 functions, 0 errors. On the hand-off data it
runs the equip screen, the "Turn 1, Side Xcom" screen and the map: the
Skyranger at night beside the landed UFO, the squad aboard. Clicking a soldier
selects him; clicking a free tile walks him there, and his time units go down.

## 8. Live input

`tools/livecheck.py` starts the windowed host on a private desktop with a
unique name, posts real `WM_LBUTTONDOWN` and `WM_KEYDOWN` messages to the
window, and reads the result from the framebuffer: English, the code, the
main menu. It passes.
