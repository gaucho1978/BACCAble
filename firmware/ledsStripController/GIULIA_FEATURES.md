# Extra dashboard screens, warnings and watchdogs

Written for a Giulia 952 2.0 petrol (engine ECU Marelli IAW10JA). Based on V.3.9.4.

**State: partly tested on one car (Giulia 952 2.0 petrol), owner's report.** With the final code on C1 (BH and C2 on an earlier build of the branch) the engine starts with no new dashboard errors, the immobilizer status is as before, the new Setup entries and `SAVE&EXIT` work, and the rail pressure page, the three value pages and `Auto Scroll` work. On an earlier build the parameter pages showed values and the `Cold Alarm` entry worked. Values were not compared with a scan tool in these reports. Not tested: drive style page binding, `Hold Mode`, `Warnings` and the chime, `ECM Watch`, the OBD pages 61..64, diesel. DID scales marked "unverified" are working assumptions.

The new pages, `ECM DTC` and `Cold Alarm` need the engine type set to gasoline. The manuals do not describe these features yet.

## Boards

- C1: all features.
- BH: one fix, a new dashboard line is taken only between two writes, so a line arriving during a write (for example after quick menu presses) cannot mix two texts.
- C2: no functional change.

## New parameter pages (petrol)

| Pages | Screens | Notes |
|---|---|---|
| 47..53 | gearbox and water temp, DID 1C16 and intercooler air, MAP and boost, air mass and fuel flow, knock 1..4, gear and torque | 1C16 meaning and DID 1942 fuel flow are unverified |
| 54..60 | spark correction per cylinder (signed), knock (2 bytes), fuel rail pressure (DID 1946), oil and MultiAir oil, EGT and catalyst, idle target and rpm | rail pressure: whether DID 1946 is the measured or the target value is unverified |
| 61..64 | fuel trims, ambient and water temp, timing advance and load, lambda | OBD service 01, **functional requests on 0x18DB33F1** |
| 65, 66 | warm-up timer, instant L/h and L/100 km | |

After an update, pages 47..60 and 65, 66 are visible and 61..64 are hidden until enabled in Params Setup Menu. The default is applied with either fuel selected, and saving the page selection keeps the bits of all pages.

Both fuel types share one visibility bit per page number, as upstream already does. On a board set to diesel, pages 0..56 keep the diesel choice, so check pages 47..56 after a change to gasoline.

## Pages read from other ECUs

Eight pages after the 80-120 page (numbers 76..83, or 80..87 with `LARGE_DISPLAY`). The DIDs come from the AlfaOBD tables. On a Giulia 2.0 petrol of 2017 the engine, body computer, ABS, RF hub and instrument cluster answer from the C1 bus. The scales of `FUEL`, `OUTSIDE`, `ATM`, `SERVICE` and `OIL LVL` are checked against raw replies of that car. The scale of `DISC FL` is not checked: that car answers zero. A page stays blank when its ECU does not answer.

| Page | ECU | DID | Value |
|---|---|---|---|
| `MAX RPM: 6480` | engine `0x10` | `2005` | byte x 40, the highest engine speed stored by the ECU |
| `FUEL: 99 %` | instrument cluster `0x60` | `1001` | two bytes, per cent. 99 at a full tank. The body computer DID `013B` gave 40 at a full tank |
| `DISC FL: 12.5 %` | ABS `0x28` | `091B` | first two bytes x 0.001, front left brake disc. It may exist only with carbon ceramic brakes |
| `KEY 300   N.2` | RF hub `0xC7` | `0102` | first two bytes: signal strength of the last key press, third byte: number of programmed keys |
| `OUTSIDE: -1 °C` | body computer `0x40` | `013C` | byte x 0.5 - 40 |
| `ATM: 1005mbar` | RF hub `0xC7` | `0A42` | two bytes, mbar |
| `SERVICE: 12954Km` | instrument cluster `0x60` | `0101` | three bytes x 0.1, distance to the next service |
| `OIL LVL: 63.3 mm` | engine `0x10` | `3A48` | two bytes / 32, raw oil level |

The ABS and RF hub replies are longer than one frame. The value is taken from the first frame (`UDS_REPLY_FF`), and no flow control is sent, so the ECU drops the rest of the reply after its timeout.

`UDS_PAGES_MAX` is 88 now (was 80). The 24 character build uses all 88 pages. The visibility mark changed: a board saved by the 80 page build keeps its choices and shows the pages past 80.

## SNIFFER: frames sent on request of the usb host (C2 and BH)

While the SNIFFER function runs, the host can write 16 byte records to the same port and the board sends them on its bus. Layout and answer codes are in `Core/Inc/sniffer_host_tx.h`.

| Record | First byte | Bytes 1..3 | Bytes 4..7 | Bytes 8..15 |
|---|---|---|---|---|
| send one frame | `0xB0` + DLC | `BAC` | CAN id, little endian (above `0x7FF`: 29 bit) | payload |
| arm | `0xD1` | `BAC` | `ENTX` | zero |
| disarm | `0xD0` | `BAC` | any | any |

- Sending is refused until the arm record arrives. Every start of the function disarms it.
- A send is refused when no frame was received in the last second: on a silent bus the controller would repeat the frame forever.
- Once a second the board writes a status record (`0x7E10`: frames received in that second, `CAN->ESR`), also on a silent bus.
- A frame that was sent comes back in the stream as a `0xB` record, as every frame sent by the board does.
- C1 is left out: it has no RAM for it and its usb port belongs to the ELM327 interpreter.

Tested on the BH board in the car: one frame with an unused id was sent, the error word stayed zero and the stream went on.

Order of connection that works: usb cable first, then the adapter into the OBD socket. With the function saved as enabled and no host at power up, the usb may stay off until the next power cycle (usb irq storm protection). Powered from usb alone, the boards see no bus and C1 puts the others into reset after about 12 s.

## Three value pages and page order

| Page | Screen | Values |
|---|---|---|
| 67 | `U84 O86 W89 °` | UniAir oil, engine oil, water |
| 68 | `O86 W89 G71 °` | engine oil, water, gearbox |
| 69 | `M0.3 B1.02 T27` | manifold pressure, boost, intercooler air |
| 70 | `P2.2 O86 W89 °` | oil pressure, oil, water |
| 71 | `13.9V -2 A 85 %` | battery voltage, current, charge |
| 72 | `G4 T250 B1.8` | gear, torque, boost |
| 73 | `E585 C490 T27` | exhaust gas, catalyst, intercooler air |

Pages are shown with three value pages first, then two value pages, then single ones. Page numbers do not change, so saved visibility and drive style bindings stay. Params Setup Menu lists the combined pages, `SAVE & EXIT`, the single pages and `SAVE & EXIT` again, then starts over. Either entry saves everything.

Values the board already has are refreshed on every 500 ms screen period. Requested values take turns, one request per period.

## Main menu

Press RES to change an entry.

- `Hold Mode OFF/MAX/MIN` replaces `Max Hold`. It is not saved.
- `DNA x: ...` binds the last shown parameter page to the current drive style, or removes the binding if that page is already bound. The bound page opens when the drive style changes.
- `Auto Scroll`: off, 3, 5 or 10 s. It runs with the parameter page on screen, the engine running and Hold Mode off.
- `ECM DTC`: stored and new engine fault count, press to acknowledge (petrol only). It needs `ECM Watch` set to all or faults.
- `Cold Alarm` (setup menu, group S): coolant limit 75, 70, 80 C or off. Kept with SAVE&EXIT.

The drive style pages and `Auto Scroll` are written to flash when the engine is not running. This write changes only those settings: Setup menu changes still need `SAVE&EXIT`.

## Idle page, 80-120 page, oil pump stage warning (not tested in the car)

None of the three sends a request: they use frames C1 already reads (rpm 0x0FC, speed 0x101, oil 0x4B2).

- Page `IDLE 752  +-12 rpm`: engine rpm and half of (highest - lowest rpm) over the last 2 s, with the car standing and 600 to 1000 rpm. The spread is blank while moving.
- Page `80-120Km/h: 5.7 s`: time from 80 to 120 km/h. It starts when the speed rises through 80 and is dropped when the speed falls under 80 or after 30 s. The last finished time stays.
- Warning `OIL PUMP LOW STAGE` (text, no chime, needs `Warnings`): oil at 60 C or more, 4000 rpm or more and less than 3.0 bar for 3 s. The low stage of the pump gives about 2.2 bar, the high stage 4.4 bar.
- A critical warning (`OIL PRESSURE LOW`, coolant hot) is now also shown inside Main Setup Menu and Params Setup Menu.
- With the engine stopped every button press keeps the menu on for 39 s more.

## Menu order, groups and jumps

The rows keep their numbers in the code. `menu_nav.c` holds the order they are shown in and the group of each row.

- Main menu order: `Show Parameters`, then `Hold Mode`, `Auto Scroll`, `DNA` page, `ECM DTC`, then the car functions (`Immobilizer`, the toggles, `Play Jingle`), the two setup menus, and last `Read Faults`, `Clear Faults`, `Save Log to File`, `Reset Statistics`.
- Setup menu: `SAVE&EXIT`, `EXIT NO SAVE`, then five groups. S screen (11 rows, with `Cold Alarm`), E engine (7), A assistants (7), C comfort (7), V service (5).
- `EXIT NO SAVE` brings the stored choices back and tells C2 and BH again which functions are on. Nothing is written to flash.
- After a strong press down the name of the group is shown for one second: `== ENGINE ==`.
- Strong press down goes to the first row of the next group. Strong press up goes to `Show Parameters` in the main menu and to `SAVE&EXIT` in the setup menu. The wheel button passes the light position first: that step is taken back before the jump.
- On the parameter pages and in Params Setup the strong press goes to the next block (5, 4, 3, 2 values), 10 rows at most. Among the pages of one value it moves 5 to 10 pages and stops where a family of names starts (OIL, BATT, Spark). It used to move 10 rows.
- With the 24 character line the last six characters show the position: `2/12` in the main menu, `S2/10` in the setup menu (group letter, row, rows of the group).
- `SAVE&EXIT*` shows a star while a setup choice differs from what is stored.
- `Clear Faults` and `Reset Statistics` ask for a second press: the first one shows `RES again=confirm` for 3 s.
- `>>4WD DISABLED<<` is shown for 3 s when the drive is switched off, then for 1 s every 60 s (it was 1 s every 5 or 6 s). `4WD Note` in the setup menu selects 60 s, 5 s or once.

## Setup menu (all new functions are off by default)

Changes are kept with `SAVE&EXIT`.

| Entry | Values |
|---|---|
| `Warnings` | off, text, text and chime. Gates every warning |
| `ECM Watch` | off, all, temperatures, faults |
| `4WD Note` | how often `>>4WD DISABLED<<` returns: 60s (default), 5s, once |
| `Screen Rate` | period of the dashboard line: 250 (default), 200, 350, 500 ms. Every value of the page is asked once per period. Not tested in the car |

### Warnings

| Warning | Raised when | Needs `ECM Watch` |
|---|---|---|
| Oil cold | oil below 60 C and above 3500 rpm for 0.3 s | no |
| Oil pressure low (critical) | below 1.5 bar at 600 rpm or more for 2 s | no |
| Coolant hot (critical) | 108 C or more for 5 s | temperatures |
| Coolant cold | below the `Cold Alarm` limit for 10 s, after 20 min of running and 2 min above 80 km/h | temperatures |
| Intercooler air hot | 65 C or more above 30 km/h for 10 s | temperatures |
| New engine fault | the fault count grows | faults |

Critical warnings are also shown with the dashboard menu hidden. The chime is requested only with `Warnings` set to text and chime.

- All thresholds are estimates. The oil pressure scale of frame 0x4B2 has not been compared with a scan tool, and the oil warnings also apply to diesel and QV.
- `ECM Watch` sends `22 1003` / `22 1935` at most once per second and `19 01` every 10 s to the engine ECU with tester address F1, also with the menu hidden. It pauses during Read Faults, Clear Faults and while ELM327 is active. Turn it off while using an external diagnostic tool. ECU support for `19 01` is unverified.
- The DID 1C16 drop watch is compiled out (`GW_CAC_VERIFIED=0`).

## Refresh rate and 24 character line (not tested in the car)

One setting and two constants in `globalVariables.h` set how fast the line is refreshed:

| Constant | Before | Now |
|---|---|---|
| Line period, `Screen Rate` in the setup menu (`screenRefreshPeriodMs` in `page_order.c`) | 500 | 250, also 200, 350, 500 |
| `TIMING__C1____SERIAL_TIMEOUT_REPLY_MS` (C2 and BH reply within this time minus 50) | 250 | 120 |
| `TIMING__BH____DASHBOARD_FRAME_PAUSE_MS` (pause between the frames 0x090 of one line) | 50 | 20 |

The serial timing is shared, so C1, C2 and BH must be built from the same source. The BH pause can be set with `-DTIMING__BH____DASHBOARD_FRAME_PAUSE_MS=30`.

C1 asks all requested values of a page inside one period: the next request is sent when the reply to the previous one arrives, and the line is sent once, when the last reply has arrived. A page with four requested values sends 16 requests per second. The ECM watch waits while the page is asking.

With `-DLARGE_DISPLAY` (24 characters, all three boards) petrol gets four more pages, shown first:

| Page | Screen | Values |
|---|---|---|
| 74 | `O84 W89 G71 U86 I27` | oil, coolant, gearbox, UniAir oil, intercooler air |
| 75 | `G4 T250 B1.8 M1.75 I45` | gear, torque, boost, manifold, intercooler air |
| 76 | `P2.2 O86 W89 14.2V` | oil pressure, oil, coolant, battery voltage |
| 77 | `E585 C490 O86 W89` | exhaust gas, catalyst, oil, coolant |

Whether the instrument cluster accepts frames 20 ms apart and shows 24 characters has not been checked in the car.

## Simulation on a PC

`hosttest/sim/run.sh` builds the real sources of the three boards for macOS with a fake hardware layer (`sim_hal.c`: time, CAN, the serial line between the chips, flash) and runs them in step, one millisecond at a time. `car.py` plays the car: rpm frames, steering wheel buttons, ECU replies after a set delay. It records every line BH writes with frames 0x090. Needs zsh, clang and python3.

Checked this way: every parameter page, the main and setup menus in both directions, the group jumps, the star, the second press, the share of time taken by the 4WD note (21 % with 5 s, 3 % with 60 s), `Screen Rate` with SAVE&EXIT and a restart, ECUs that reply after 5 to 140 ms or not at all, `ECM Watch` next to the page requests, serial collisions. Measured with an ECU reply time of 15 ms, time from a value change in the ECU to the finished line:

| Build | Line period | Longest gap | Delay, mean | Delay, worst |
|---|---|---|---|---|
| upstream V.3.10.5, 18 characters | 502 ms | 703 ms | 771 ms | 1413 ms |
| branch, 18 characters | 251 ms | 251 ms | 259 ms | 402 ms |
| branch, 24 characters | 251 ms | 251 ms | 316 ms | 438 ms |
| branch, 24 characters, `Screen Rate` 200 | 201 ms | 242 ms | 298 ms | 435 ms |
| branch, 24 characters, BH frame pause 30 ms | 248 ms | 248 ms | 508 ms | 704 ms |

The simulation does not know how the instrument cluster reacts to frames 20 ms apart or to 24 characters: that needs the car.

Three more faults found by a review with the simulation and fixed:
- `ECM Watch` sent no request at all when the engine ECU needed 45 ms or more per reply, because the page on screen was always waiting for a reply. A watch request that has waited 1.5 s now gets one round of the page;
- the write of the main menu choices also stored an unsaved `Cold Alarm`. `Cold Alarm` is a setup choice now and is written only by SAVE&EXIT;
- with the engine stopped every press on `Auto Scroll` or the drive style page erased the settings page. The write now comes once, 5 s after the last change.

Three faults found by the simulation and fixed:
- with 24 characters the menu rows were sent with six zero bytes at the end. They are sent as spaces now;
- the requests for the status of C2 and BH took the serial slot of a dashboard line about twice a second, the line came 120 ms late. They are sent right after a line now, in the free half of the period;
- with an ECU slower than about 60 ms a new request was sent before the reply to the previous one, by the page and by `ECM Watch`. Both wait for the reply now, up to 150 ms.

## Fixes

- UDS values below zero are decoded as signed, they used to wrap.
- A reply is shown only if it is a positive answer to the requested DID or PID.
- `floatToStr` no longer writes past its buffer or strips zeros of integers.
- Page visibility buffer is zeroed before it is written to flash.
- `getPreviousVisibleParam` could run past the array when page 0 was hidden.
- `replyId` of parameter 38 (over rpm).
- Scale of parameter 54 (gasoline particulate) was written `0,001`, so it was always multiplied by 0. It is now `0.001`.

## Saved settings

Slot 33 stays DNA Memory. Slot 34 is the jingle. New: 35 and 36 pages bound to drive styles, 37 auto scroll, 38 ECM watch, 39 cold alarm, 40 warnings, 41 screen rate, 42 4WD note. Blank flash and 0 mean the default. The last word of the page visibility area holds a mark (`0x6A32`).

## Tests

```bash
cd firmware/ledsStripController
hosttest/run.sh Core
HOSTFLAGS=-DGW_CAC_VERIFIED=1 hosttest/run.sh Core
HOSTFLAGS=-DLARGE_DISPLAY hosttest/run.sh Core
```

The script needs zsh and clang with AddressSanitizer.

The tests build the decoder, the screen formatter, the watchdog and the warning logic on the host. They do not cover CAN traffic, the instrument cluster or the chime.
