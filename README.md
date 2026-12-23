# Traffic Jam

*Every second counts. Every light matters.*

Manage nine junctions along a waterfront in Midtown. Open a path across the bridges and keep the cross streets moving as rush hour builds.

![Midtown opening layout rendered from the firmware artwork](docs/midtown-start.png)

## Play

- Tap a junction to start the round and switch its lights. Green chevrons show which direction can move. An amber light means the junction is changing. Cars already crossing finish before the next green.
- Watch the cars before changing a light. Amber indicators flash on the side a driver intends to turn. Red brake lights show a driver slowing or waiting. A left turn needs the entire junction clear. A right turn can share it with compatible traffic.
- Watch the timer, completed trips, and ten-second flow percentage. Open the downstream light before releasing a long queue. Waiting vehicles outside the map also count toward delays.
- Earn 100 points per completed trip. Each second of accumulated vehicle waiting time costs one point. The score has a floor of zero.
- Amber badges beside entrances count vehicles waiting off-screen or hidden by the top bar. A **Gridlock** warning means traffic has stopped clearing. An **Overload** warning means at least 64 vehicles are waiting. Get cars through the junctions and bring the backlog below 64 before the countdown expires.
- Tap pause in the upper right to change the speaker level, restart, or resume. A retry starts with the same arrival schedule. The best score from completed rounds is saved on the board and appears on the pause and results screens.

## Midtown routes

![Five frames of an eastbound blue car turning left, then a yellow taxi turning right](docs/turns.png)

*Turn sequences rendered from the game sprites. The blue car takes a wide left across the junction. The taxi follows a tighter curve around the near corner.*

Each car has one of 12 exits. The [route planner](src/engine/Routes.cpp) picks a direct path, a turn onto a crossing street, or two turns to reach a parallel street. An exit only counts as a trip when the driver reaches the assigned destination. Cars slow down for bends and wait behind the stop line until the receiving street has room.

Arrivals build over three minutes. From 01:00 to 03:00 more vehicles head east toward the bridges. Clear the approaches from the river back toward the west. Keep an eye on the side streets where turning traffic can back up.

See the [development plan](PLAN.md) for the architecture and future cities.

## Build on the JC4827W543C

Use the capacitive-touch display with 4 MB flash and 8 MB OPI PSRAM. Open this folder as the sketch in [Arduino Maker Workshop for VS Code](https://github.com/thelastoutpostworkshop/arduino-maker-workshop). Select the attached ESP32-S3 port and a [build profile](sketch.yaml). The local setup uses COM8 and 115200 baud.

| Profile | Purpose |
| --- | --- |
| `midtown` | Play with the GT911 touchscreen and optional speaker. |
| `midtown-test` | Repeat the automated tests with scripted touches and report results over serial. Flash `midtown` again to play. |

The profiles pin Arduino ESP32 3.3.12, GFX Library for Arduino 1.7.0, and TAMC_GT911 1.0.2. The project targets the ESP32-S3 Xtensa instruction set.

## Inside the game

Core 0 runs the traffic simulation at 20 Hz. Core 1 collects input, renders the latest traffic snapshots, and transfers the result to the display. The [assembly routines](src/asm/TrafficKernels.S) advance vehicles, reserve intersection paths, restore RGB565 spans, and draw masked sprites. The [assembly turn routine](src/asm/Turn.S) interpolates a quarter-circle lookup table for each turning car. The renderer selects one of 32 orientations and draws its active lamps. C++ manages game rules, timing, devices, and the [on-board tests](docs/testing.md).

The [artwork generator](tools/paint.js) draws scenery, vehicles, signals, and menus at four times the display resolution and exports RGB565 artwork to `src/graphics/Art.h`. The header is checked in. Regeneration requires Node.js, the `sharp` package, and Segoe UI or a compatible font. Run `node tools/paint.js` from the repository root after changing the artwork.

[View the original design illustration](docs/midtown-detail.png)
