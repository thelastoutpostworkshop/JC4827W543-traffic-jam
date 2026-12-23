# Traffic Jam

*Every second counts. Every light matters.*

Manage nine junctions along a waterfront in Midtown. Open a path across the bridges and keep the cross streets moving as rush hour builds.

![Midtown opening layout rendered from the firmware artwork](docs/midtown-start.png)

## Play

- Tap a junction to start the round and switch its lights. Green chevrons show which direction can move. An amber light means the junction is changing. Cars already crossing finish before the next green.
- Watch the timer, completed trips, and ten-second flow percentage. Open the downstream light before releasing a long queue. Waiting vehicles outside the map also count toward delays.
- Earn 100 points per completed trip. Each second of accumulated vehicle waiting time costs one point. The score has a floor of zero.
- Watch for a gridlock countdown when the network stops clearing traffic or the backlog becomes excessive. Release queued traffic to recover before time runs out.
- Tap pause in the upper right to change the speaker level, restart, or resume. A retry starts with the same arrival schedule.

This first build uses straight routes, one city, and manual signal timing. Turning traffic and additional city layouts are on the [development plan](PLAN.md).

## Build on the JC4827W543C

Use the capacitive-touch display with 4 MB flash and 8 MB OPI PSRAM. Open this folder as the sketch in [Arduino Maker Workshop for VS Code](https://github.com/thelastoutpostworkshop/arduino-maker-workshop). Select the attached ESP32-S3 port and a [build profile](sketch.yaml). The local setup uses COM8 and 115200 baud.

| Profile | Purpose |
| --- | --- |
| `midtown` | Play with the GT911 touchscreen and optional speaker. |
| `midtown-test` | Repeat the automated tests with scripted touches and report results over serial. Flash `midtown` again to play. |

The profiles pin Arduino ESP32 3.3.12, GFX Library for Arduino 1.7.0, and TAMC_GT911 1.0.2. The project targets the ESP32-S3 Xtensa instruction set.

## Inside the game

Core 0 runs the traffic simulation at 20 Hz. Core 1 collects input, renders the latest traffic snapshots, and transfers the result to the display. The [assembly routines](src/asm/TrafficKernels.S) advance vehicles, reserve intersection paths, restore RGB565 spans, and draw masked sprites. C++ manages game rules, timing, devices, and the [on-board tests](docs/testing.md).

The [artwork generator](tools/paint.js) draws scenery, vehicles, signals, and menus at four times the display resolution and exports RGB565 artwork to `src/graphics/Art.h`. The header is checked in. Regeneration requires Node.js, the `sharp` package, and Segoe UI or a compatible font. Run `node tools/paint.js` from the repository root after changing the artwork.

[View the original design illustration](docs/midtown-detail.png)
