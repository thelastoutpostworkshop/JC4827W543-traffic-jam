# On-board test plan

The `midtown-test` profile runs the production traffic engine and renderer. It injects touch samples in landscape coordinates, checks the resulting state on the ESP32-S3, and reports progress over USB serial. The `midtown` play profile reads the physical GT911 and omits the test driver.

## Current replay

Each cycle contains 42 checks. It runs fast-forward simulations first, then 15 seconds of timed input, peak traffic and city selection. A run is complete when `BEGIN` and `END` share the same run ID and all 42 named results are present. A case counts as passed only if it reports `PASS`.

| Checks | Coverage |
| --- | --- |
| `assembly` | Compare Xtensa movement, reservations, copies and masked pixel rows with C++ results, including guards and alignment changes. |
| `cycles` | Measure five assembly paths and a scalar sprite baseline in cycles per call. Use the median of five batches of 64 calls in internal RAM. |
| `driver`, `balance`, `deterministic`, `memory` | Play five full rounds in each district, check a repeated adaptive round, check simple strategies and monitor free heap and stack. |
| `detour`, `mtl-selected`, `mtl-drive`, `mtl-repeat`, `mtl-retry`, `mtl-best` | Check Montréal closures, 4,608 route inputs including closed lanes, repeatable results and separate records. |
| `title`, `choose`, `medals`, `city-return`, `live-city`, `mtl-played`, `stale-tap` | Check city selection from both menus, medal thresholds, four live Montréal taps and rejection of late input from the previous screen. |
| `turn-kernel` | Verify all 1,025 phases of the assembly interpolation against the C++ calculation on three curves. |
| `routes` | Check 4,608 seeded route choices for continuity, all 12 exits, route length, zero to two turns, and rush-hour distribution. |
| `turn-clearance` | Exercise all eight turn geometries, speed reduction, entry and exit continuity, left turns against opposing traffic, and a blocked receiving lane. |
| `rush`, `green-wave`, `gridlock` | Exercise heavier demand, drive a vehicle across three lights without stopping, then verify repeatable gridlock timing and final score on an unattended map. |
| `visible-turns` | Check that the live scripted round completes a turn before retry. |
| `peak-start`, `peak-run` | Seed 102 cars without overlaps and check simulation invariants through 53 ticks of peak traffic. |
| `traffic` | Exercise phase timing and a blocked exit. Run 900 ticks of seeded traffic twice, compare checksums, and check invariants. |
| `mapping`, `outside` | Verify hit boundaries and ignore a tap over the water. |
| `hold-and-retap`, `clearance`, `opposing-green`, `all-nine` | Exercise touch edges, held input, amber, all-red, the next green and all nine junctions. |
| `volume-drag` | Use paused touch samples to check the drag threshold, right and left travel, maximum clamp, reversal, an excursion over Resume and release. |
| `audio-range` | Synthesize all six notes from the three cues at levels 0–10. Verify silent mute, rising peaks, matching channels and a zero-valued start and end. This uses the playback sample generator without sending sound to the speaker. |
| `paused`, `sound-level`, `resume`, `invariants`, `restart` | Check clock suspension, volume selection, resumed motion, spacing, path ownership and reset. |

The automated run bypasses physical I²C reads. It exercises the press filter and game handler directly. Physical calibration, display appearance, and speaker output need separate checks. The sections below also describe planned coverage beyond the current 42 checks.

### Verify a saved capture

Save the Arduino Maker Workshop transcript as plain UTF-8 text and run `node tools/check-replay.js serial.txt` from the repository root. The [checker](../tools/check-replay.js) requires a complete Cities 3 run with the expected seed and every named check. It ignores incomplete runs at capture boundaries, reports failures and rejects duplicate cases. It does not open a port or send anything to the device.

## Reproduce a desktop sweep

Use a C++17 compiler. These commands run from the repository root. On Windows use the corresponding executable names with the `.exe` suffix.

```sh
c++ -std=c++17 -O2 -DTJ_TEST=1 tools/simulate.cpp src/engine/Game.cpp src/engine/Routes.cpp src/asm/Turn.cpp -o simulate
./simulate 128 > sweep.csv

c++ -std=c++17 -O2 -DTJ_TEST=1 -DTJ_RENDER=1 -Itools/desktop tools/simulate.cpp src/engine/Game.cpp src/engine/Routes.cpp src/asm/Turn.cpp src/graphics/Renderer.cpp -o display-test
./display-test
```

The first command uses the production simulation with portable stand-ins for the Xtensa kernels. A seed starts at 4827543 and increments for each pattern. Each policy gets the same arrivals and may press at most one light per second. Policy 0 touches once and waits. Policy 1 sets the avenues east–west. Policy 2 rotates through all nine junctions. Policy 3 reads the car positions, brake lights and queue badges, then changes the most urgent light. Each round ends naturally or stops at six minutes. The engine checks lane gaps, route legality and intersection ownership every tick.

For the display check, the desktop adapter replaces the memory allocator and draws the real RGB565 artwork. It reconstructs a separate LCD using only the tiles flagged for transfer, then compares every pixel against the composed frame. Run with `--export` in an empty working directory to write raw 480 × 272 RGB565 frames as `.bin` files. The repository previews come from this renderer.

### Strategy comparison

The 128 patterns per district produced 1,024 rounds and 3,002,540 simulation ticks. The run completed without a failed invariant. These are means rounded to whole numbers.

| City | Strategy | Seconds | Trips | Score |
| --- | --- | ---: | ---: | ---: |
| Midtown | One tap | 71 | 11 | 0 |
| Midtown | East–west | 76 | 18 | 0 |
| Midtown | Rotation | 229 | 260 | 18,446 |
| Midtown | Queue-aware | 242 | 289 | 21,338 |
| Montréal | One tap | 83 | 13 | 0 |
| Montréal | East–west | 80 | 9 | 0 |
| Montréal | Rotation | 191 | 148 | 8,600 |
| Montréal | Queue-aware | 201 | 164 | 10,276 |

Queue-aware play outscored rotation in 114 of 128 Midtown patterns and 122 of 128 Montréal patterns. On the built-in Midtown seed, rotation scored 19,590 and the queue-aware player scored 17,023. Human difficulty still needs play testing. The desktop renderer passed 1,727 frame comparisons.

### Longer run

With `./simulate 512`, the same four drivers completed 4,096 rounds across both districts. All 12,009,112 simulation ticks passed the engine checks. The longest round lasted 5,475 ticks, under the six-minute test cutoff. Queue-aware play beat rotation in 444 of 512 Midtown patterns and 487 of 512 Montréal patterns. The largest simultaneous moving counts were 50 in Midtown and 35 in Montréal. These runs include the original 128 patterns.

## Cities 3 volume checks

A 56-second serial capture on COM8 contained one complete suite 8 run. All 42 cases passed. The press filter and pause handler accepted movement in both directions, ignored taps on the meter and sub-step motion, clamped the range and kept the game paused when the finger passed over Resume. The test profile leaves the physical output muted and never saves synthetic settings.

The generated PCM peak was 26,270, below the signed 16-bit ceiling of 32,767. The level 10 amplitude setting is 26,300 versus 1,800 at level 3, about 23.3 dB more digital gain. The play profile booted with `test=0` and read the previously saved level as `3/10`. The peak measurement covers the generated signal. Listening on the hardware is still needed to judge volume and distortion.

## Cities 2 on the JC4827W543C

Two captures of 57 and 60 seconds through Arduino Maker Workshop on COM8 included 3 complete suite 7 runs. Each passed all 40 checks. Runs cut off at either end of the capture do not count. The first capture contained 21 accelerated round reports. For each report the tick count, trips, taps and score matched the desktop run for the same city, policy and starting seed. The longest reported step plus snapshot during those rounds was 322 microseconds against the 50,000 microsecond tick interval. Free heap was identical before and after every reported ten-round batch.

These are arithmetic means of one-second reports during live play. The samples from the first capture use running mode with a nonzero tick and an average LCD transfer above 100 microseconds to exclude the repeated static snapshot during fast-forward tests. A second can include a screen transition.

| Scene | Samples | Mean FPS |
| --- | ---: | ---: |
| Midtown | 19 | 29.9 |
| Montréal | 10 | 30.0 |
| 102-car congestion | 5 | 30.0 |

Between 88 and 92 cars were waiting during the 102-car samples. This is a short congestion test. Sustained rendering with 100 moving vehicles remains unverified.

### Assembly timing

Cycles per call from the first capture, in order. The benchmark uses warmed internal buffers with interrupts enabled. The measurements include the call and loop overhead. They do not include LCD transfers or predict the change in overall frame rate. The play linker drops the scalar baseline and test driver.

| Operation | Cycles per call |
| --- | --- |
| Update 100 vehicles | 1521, 1532 |
| Reserve one path | 27, 34 |
| Interpolate one turn | 55, 72 |
| Copy 480 pixels | 638, 655 |
| Draw a 20-pixel row | 100, 139 |
| Scalar baseline on the same rows | 137, 166 |

## Cities 2 play build

The play profile used 1,885,224 of 3,145,728 application bytes and 53,032 of 327,680 bytes of static RAM. These figures exclude runtime allocations. The linker map contained `tj_step`, `tj_reserve`, `tj_copy`, `tj_sprite` and `tj_turn`. The test driver and scalar benchmark were absent. After the verified upload on COM8, the board reported Cities 2 with `test=0`, detected the GT911 at `0x5D`, initialized I²S and entered `TITLE` at tick zero.

## Earlier renderer comparison

The initial Midtown smoke run used Arduino Maker Workshop MCP on COM8 at 115200 baud. The board reported 4 MB flash, 8 MB PSRAM, GT911 detection at 0x5D, and successful I²S initialization. Two 26-second captures each contained three complete runs with all 13 checks passing. Partial runs at the capture boundaries were excluded from the pass count.

| Renderer | Average frame rate | Mean time in display transfer | Active samples |
| --- | --- | --- | --- |
| Full frame, midtown-1 | 20.5 FPS | 40.8 ms | 18 |
| Changed tiles, midtown-2 | 29.0 FPS | 4.9 ms | 20 |

These are arithmetic means of the once-per-second reports with a nonzero simulation tick. The replay displayed 16–24 vehicles, including paused frames and menu transitions. These measurements do not establish frame rate with 100 cars, physical touch latency, or audio quality.

## Arduino Maker Workshop MCP workflow

- Start with `list_connected_sketches`. Match the absolute Traffic Jam sketch path. Use `get_project_context` and `list_ports` to confirm the test profile and the attached device. The expected local port is `COM8`.
- Use `compile_sketch` and check the result. Upload with `upload_sketch` only after a successful current build for the same sketch and profile. Rediscover the port if Windows re-enumerates it.
- Use `capture_serial_output` with the discovered port, 115200 baud, 57,000 ms, and a 65,536-byte limit for the smoke suite. Print complete newline-terminated records. Opening the port can restart a board. Review the transcript and stop reason after capture completes.
- Emit a build ID, suite version, seed, and run number. Log `BEGIN`, one `CASE` per scenario, and `END` with expected, passed, and failed counts. The current progress report includes tick, active cars, total waiting vehicles, flow, trips, accepted taps, frame rate, simulation time, drawing time, display time, heap, and PSRAM. Pending arrivals appear separately. Audio underrun instrumentation is still open.
- Accept only a complete run for the intended build with all expected cases present and passing. Treat missing lines, an unexpected restart, or a truncated run as inconclusive. Capture a fresh full run. For a failure, retain the seed, tick, and first mismatch, fix the issue, and repeat the same case before the full suite.
- Compare two complete runs for identical traffic state and score. Measure timings separately from the correctness run with the C++ reference disabled.

## Physical checks

These checks require the actual display and speaker. They remain open after the automated replay.

1. In the play profile, choose Midtown. Tap the center light, hold, then release. Expect one switch, a brief highlight and one click if sound is on. Try all four corner junctions and verify that adjacent lights stay put.
2. Pause and test Off and level 1. Drag the meter right and left. Check that one tap on the bar leaves the level unchanged. Step upward with + to check the louder levels, then use − or Off. Confirm that dragging across Resume leaves the game paused. Listen for distortion and check the saved level after restart.
3. Use Pause → Cities to open Montréal. Check the small orange indicators, queue badges, work lights and the boat as it disappears beneath the bridge. Confirm that vehicles stay away from the barricades.
4. Finish a scored round. Compare the result with the record in the pause menu after a retry. Power cycle and check the city's record and volume again. Switch cities and confirm the records remain separate.
