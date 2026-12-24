# On-board test plan

The `midtown-test` profile runs the production traffic engine and renderer. It injects touch samples in landscape coordinates, checks the resulting state on the ESP32-S3, and reports progress over USB serial. The `midtown` play profile reads the physical GT911 and omits the test driver.

## Resistive touch

The `midtown-resistive` play profile sets `TJ_RESISTIVE=1`. Only that profile enables the XPT2046 on HSPI, using GPIO 12 for clock, 13 for MISO, 11 for MOSI and 38 for chip select. GPIO 10 keeps the SD slot unselected. The controller uses rotation 1. The default landscape mapping reverses both axes and swaps them. Four-point calibration can change both directions and the axis order. Only a successful fit writes the `xpt-cal1` preference.

The [desktop test](../tools/resistive-test.cpp) exercises all eight orientations, clipping and invalid calibration. It round-trips every pixel using the default mapping and checks all 24 junctions for repeated taps during a hold with jitter, an outlier and a pressure dropout. It also checks volume gestures through the game’s press filter. From the sketch directory run the following with a C++17 compiler.

```sh
c++ -std=c++17 tools/resistive-test.cpp -o resistive-test
./resistive-test
```

Physical verification on a JC4827W543R remains open. Check the startup log for `JC4827W543R` and `[touch] XPT2046`. The log confirms the bus configuration. Use a physical press to verify the controller responds. Test the four corner targets, reset to check the saved map, then tap each city card, hold a junction for a single change and drag the paused volume both ways. The GT911 replay below bypasses physical touch reads.

## Current replay

Each cycle contains 91 checks. It runs fast-forward simulations first, then about 39 seconds of timed input, tutorial navigation, peak traffic, city selection, dispatch and weather. The setup steps also advance the simulation to specific weather conditions. A run is complete when `BEGIN` and `END` share the same run ID and all 91 named results are present. A case counts as passed only if it reports `PASS`.

| Checks | Coverage |
| --- | --- |
| `guide-first`, `guide-practice`, `guide-next`, `guide-back`, `guide-done` | Open Paris from a fresh state, switch the sample light, reject held and stale touches, step through the three pages and confirm Paris is ready at tick zero. |
| `guide-once`, `guide-help`, `guide-skip`, `guide-paused` | Choose Montréal without repeating the guide, replay Help from the menu, skip the first-run guide and return from Help to a paused round at exactly the same tick. |
| `card-records`, `records-back` | After 15 completed test rounds, tap the score on each card and verify the city and record. Return through Pause, replay the intro, visit About and check that all three records survive. |
| `street-kernel`, `intro-audio` | Compare the Xtensa decoder with the portable calculation at five gains. Verify both channels, guard regions, the full eight seconds, mute, peak and fade on interruption. |
| `intro-clock`, `intro-replay`, `intro-stop`, `intro-skip` | Check timer wraparound, replay and stop controls, and entering a city during the intro without starting the traffic clock. |
| `about`, `about-back` | Open About during the intro, drag across Back without lifting, tap the QR area and then press Back separately. Verify a quiet return to city selection. |
| `blend`, `weather` | Compare RGB565 blends against independent channel arithmetic at 33 levels, including alignment, short tails, buffer guards and in-place writes. Check the full 2,400-tick cycle and the speed limits. |
| `rain-audio` | Mix rain, siren and a cue in RAM. Check intensity, ducking, stereo agreement, mute and release to silence. |
| `twilight`, `night-rain`, `day-rain` | Drive to dusk in Midtown, steady night rain in Montréal and a daylight shower in Paris. Exercise normal presentation and log the conditions and timing on each map. |
| `weather-pause`, `weather-resume`, `weather-retry` | Freeze rain at tick 1,000, resume for ten ticks and check a Paris retry starts in daylight. |
| `orbit` | Verify all 65,536 angles and high-bit wrapping against the portable interpolation. Check the four compass points, radius tolerance and destination guards. |
| `paris-routes` | Drive all 30 pairs of distinct radial entrances and exits. Bound frame-to-frame displacement, test a conflicting merge and deny entry when an exit is full. |
| `paris-selected`, `paris-drive`, `paris-calls`, `paris-repeat`, `paris-best` | Open the third card and run the four policies. Compare the repeated rescue count, detours, score, trips and duration. Confirm city records remain separate after a Paris retry. |
| `paris-island`, `paris-lights`, `paris-dispatch`, `paris-live` | Ignore a tap on the Arc, switch all six lights, wait for a safe two-light dispatch and check the live timer and ring turns. |
| `siren-kernel`, `effects` | Compare the Xtensa mixer with a C++ reference. Check the three siren patterns, near and far gain, release to silence, stereo agreement and all five new cues mixed with a siren. |
| `incident-routes` | Check 3,024 combinations of closures, approaches and exits. Preserve destinations, avoid the closed block and forbid U-turns. Forty combinations require a wait. |
| `response` | Reach all six sites in both grid cities. Check crossings on green, waiting on red, one bonus per success, the timeout, delayed reopening and detours for new and existing drivers. |
| `midtown-calls`, `port-calls` | Compare calls, on-time responses and detours across repeated rounds in each district. |
| `dispatch-live`, `dispatch-pause`, `dispatch-resume`, `dispatch-reset` | Wait for a safe dispatch in Montréal. Pause during the call, check that the timer freezes, resume for two seconds and restart with no active closure. |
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

The automated run bypasses physical I²C reads. It exercises the press filter and game handler directly. Physical calibration, display appearance, and speaker output need separate checks. The sections below also describe planned coverage beyond the current 91 checks.

### Verify a saved capture

Save the Arduino Maker Workshop transcript as plain UTF-8 text and run `node tools/check-replay.js serial.txt` from the repository root. The [checker](../tools/check-replay.js) requires a complete `1.0.0` run from suite 14 with the expected seed and every named check. It ignores incomplete runs at capture boundaries, reports failures and rejects watchdog errors or duplicate cases. It does not open a port or send anything to the device.

## Reproduce a desktop sweep

Use a C++17 compiler. These commands run from the repository root. On Windows use the corresponding executable names with the `.exe` suffix.

```sh
c++ -std=c++17 -O2 -DTJ_TEST=1 tools/simulate.cpp src/engine/Game.cpp src/engine/Routes.cpp src/asm/Turn.cpp src/engine/Paris.cpp src/asm/Orbit.cpp src/asm/Blend.cpp -o simulate
./simulate 512 > sweep.csv

c++ -std=c++17 -O2 -DTJ_TEST=1 -DTJ_RENDER=1 -Itools/desktop tools/simulate.cpp src/engine/Game.cpp src/engine/Routes.cpp src/asm/Turn.cpp src/engine/Paris.cpp src/asm/Orbit.cpp src/asm/Blend.cpp src/graphics/Renderer.cpp src/graphics/Atmosphere.cpp src/graphics/CityIntro.cpp src/asm/Street.cpp -o display-test
./display-test
```

The first command uses the production simulation with portable stand-ins for the Xtensa kernels. A seed starts at 4827543 and increments for each pattern. Each policy gets the same arrivals and may press at most one light per second. Policy 0 touches once and waits. Policy 1 gives the main avenues or Paris boulevards a permanent green. Policy 2 rotates through every junction in order. Policy 3 gives priority to the marked responder route. In Paris it changes the next light within 132 pixels of the responder to avoid holding an exit green throughout the drive. It uses car positions, brake lights and queue badges to choose among the other lights. Each round ends naturally or stops at six minutes. The engine checks lane gaps, route legality and intersection ownership every tick.

For the display check, the desktop adapter replaces the memory allocator and draws the real RGB565 artwork. It reconstructs a separate LCD from the same packed windows sent to the hardware, then compares every pixel against the composed frame. It also checks empty updates, 255 disjoint windows and a full set of rows merged into one window. Run with `--export` in an empty working directory to write raw 480 × 272 RGB565 frames as `.bin` files. The card tests update scores independently, exercise zero, a single digit and the largest signed 32-bit value, then check for residual pixels. The test compares all 240 intro frames with the reconstructed LCD, checks motion on each card and verifies an exact return to the idle image. With `--export` it also writes the intro to `intro.rgb565` at 30 FPS and `intro.pcm` as signed 16-bit stereo at 48 kHz. The repository previews come from this renderer. The display test renders every tick of the first weather cycle in all cities. At settled lighting levels it reopens the map and compares against the same scene to detect leftover rain, beams or other overlays. The guide checks compare the practice light in both directions, verify all three pages and return to paused rain in every city.

The CSV field `openingWaitTicks` is the sum of the waiting counts before the first 1,200 steps of a round. For a mean queue length across seeds, divide the sum of this column by the sum of `min(ticks, 1200)` for one city and policy. The comparison below uses policy 3.

### Strategy comparison with weather and incidents

The 512 arrival patterns per city produced 6,144 rounds and 19,243,784 ticks. Every tick passed the engine checks. Drivers encountered 18,466 calls, reached 9,346 on time and made 84,679 detours. The desktop display test passed 8,930 frame checks. The table shows means per round.

| City | Strategy | Seconds | Trips | On time | Calls | Score |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Midtown | One tap | 74 | 10 | 0.00 | 1.98 | 0 |
| Midtown | East–west | 79 | 14 | 0.00 | 1.99 | 0 |
| Midtown | Rotation | 195 | 190 | 1.29 | 2.95 | 13,087 |
| Midtown | Adaptive | 218 | 232 | 2.86 | 3.15 | 17,666 |
| Montréal | One tap | 86 | 12 | 0.53 | 1.86 | 0 |
| Montréal | East–west | 83 | 7 | 0.00 | 2.00 | 0 |
| Montréal | Rotation | 183 | 132 | 1.61 | 3.62 | 7,929 |
| Montréal | Adaptive | 195 | 150 | 3.26 | 3.88 | 10,716 |
| Paris | One tap | 85 | 12 | 0.54 | 1.90 | 0 |
| Paris | Boulevards | 157 | 95 | 2.88 | 3.75 | 5,216 |
| Paris | Rotation | 262 | 285 | 2.31 | 4.39 | 22,944 |
| Paris | Adaptive | 264 | 288 | 2.97 | 4.60 | 23,706 |

The adaptive driver outscored rotation in 451 of 512 Midtown patterns, 486 of 512 Montréal patterns and 330 of 512 Paris patterns. The number of calls varies with the length of the round and the availability of a clear crash site.

### Opening difficulty in 1.0.0

We ran the same 6,144 rounds on the previous schedules. The adaptive driver's mean waiting count over the first 1,200 ticks fell from 15.68 to 13.48 in Midtown, 12.83 to 11.02 in Montréal and 7.16 to 5.87 in Paris. The one-tap driver lasted five to six seconds longer on average. These are simulation comparisons. First-time players still need to judge how the opening feels.

Paris previously rewarded the adaptive driver over rotation in 291 of 512 patterns. The new rotating waves increased this to 330. Gold medals for the rotation driver fell from 211 to 153. The gold target remains 24,000.

## Version 1.0.0 on the JC4827W543C

The [complete run from COM8](replay-1.0.0.txt) came from a 60-second Arduino Maker Workshop capture. All 91 checks passed, including nine for first play and Help. The guide stayed at tick zero during practice and returned to Pause at tick 81. The automated build keeps its records and tutorial state in RAM. Its synthetic touches cannot mark a real player's guide as complete.

All 15 accelerated rounds matched the desktop sweep for duration, trips, score, taps, peak count, calls, rescues and detours. The adaptive driver scored 16,027 in Midtown, 11,106 in Montréal and 25,717 in Paris. Each city had four on-time responses in four calls. Free heap was 213,112 bytes before and after the batch. The longest measured step including the snapshot was 365 microseconds against a 50,000 microsecond simulation interval.

The guide reported 30.0 FPS. Full scene changes during the scripted run briefly lowered the reported rate, including 20.7 FPS on entering Paris. Subsequent samples there reached 30.0 FPS. These measurements cover a short replay.

The Arduino Maker Workshop upload verified all four flash segments. The play profile booted with `Traffic Jam | v1.0.0 | test=0` and `[guide] first city=tutorial`. The GT911 was detected at 0x5D and I²S initialized at 48 kHz. Serial reports showed 29.6–30.0 FPS during the intro and all 384,000 audio frames played. The title returned to 30.0 FPS with no further LCD transfers once the animation settled.

The play build used 3,066,656 of 3,145,728 application bytes and 43,456 of 327,680 bytes of static RAM. The linker map includes all nine Xtensa kernels. Allow for the remaining 79,072 bytes of application space when considering new art and sound.

Run `node tools/check-replay.js docs/replay-1.0.0.txt` to verify the saved run. The checker also rejected a truncated capture, a failed case, a duplicate case, a mismatched version, a mismatched suite and a watchdog report.

## Records 1 on the JC4827W543C

A 60-second Arduino Maker Workshop capture on COM8 included all 82 named checks in suite 13. The 15 accelerated rounds matched Intro 2 for scores, trips, duration, taps, peak car count, calls, rescues and detours. Free heap was 214,088 bytes before and after those rounds. The test profile keeps these scores in memory and leaves the saved records alone.

The [city preview](cities.png) uses the same scores reported over serial. Midtown earned silver with 16,282 points, Montréal earned silver with 9,839 and Paris earned gold with 26,396. The replay opened each matching city by tapping its record, then checked the records again after Intro and About. The desktop run passed 8,808 frame comparisons, including 240 intro frames with all three scores visible.

The verified play upload booted to `TITLE` on COM8 with `Records 1` and `test=0`. The GT911 and 48 kHz I²S output initialized. Five idle title reports showed 30.0 FPS with no further display transfers. The build used 2,991,984 of 3,145,728 application bytes and 42,480 of 327,680 bytes of static RAM. The play linker map included all nine assembly kernels.

## Intro 2 on the JC4827W543C

The 60-second Arduino Maker Workshop capture on COM8 included all 80 named checks in suite 12. The scripted contacts started and stopped the intro, opened About, tested a held finger on Back, returned to the title and entered Midtown during playback. The About screen appeared in the log at tick zero. The audio test decoded all 384,000 stereo frames in memory with the speaker muted.

The first build lost 264 bytes of free heap across the measured interval. The final build formats frame rate in integer tenths and starts the test animation after accelerated traffic. The original memory check passed with 214,112 bytes free both before and after the 15 accelerated rounds. All 15 traffic reports matched Weather 4 for duration, trips, score, taps, peak car count, calls, rescues and detours.

The desktop comparison passed 8,792 frames. The About decoder produced exactly the same pixels as [the checked-in preview](about.png). OpenCV decoded the [Maker Tools URL](https://thelastoutpostworkshop.github.io/makertools/) from the native image, reduced and lightly blurred copies, and the encoded preview video. Scanning the physical LCD with a phone remains a separate check.

The play build used 2,984,120 of 3,145,728 application bytes and 42,472 of 327,680 bytes of static RAM. The linker map included all nine assembly kernels, including `tj_street`, and excluded the test driver and scalar benchmark. The verified upload booted with `Intro 2`, `test=0`, GT911 at `0x5D`, I²S at 48 kHz and the saved volume at 9/10.

A capture from reset reported `[intro] played 384000 frames`. The eight one-second title reports during playback measured 29.6 FPS followed by seven reports at 30.0 FPS. Free heap stayed at 264,884 bytes. After the animation ended, display transfers settled to zero. The I²S writes succeeded. Judging the sound at the physical speaker still requires listening on the device.

## Weather 4 on the JC4827W543C

A 60-second Arduino Maker Workshop capture on COM8 included a complete suite 11 run with all 72 named checks passing. All 15 accelerated rounds matched the earlier Weather 1 run for duration, trips, score, taps, peak vehicle count, calls, rescues and detours. Free heap was 213,864 bytes before and after the rounds. The slowest measured simulation step plus snapshot in those rounds took 420 microseconds. The speaker was muted. The rain test mixed rain, siren and a cue in memory and measured a peak of 25,511 on a signed 16-bit scale. Mute and release both reached zero.

These are one-second serial samples in the scripted weather sequence. The first report for each city includes the accelerated setup and the map change. The next reports cover the running simulation before any pause or retry.

| Scene | First report, FPS | Following reports, FPS | Simulation ticks of following reports |
| --- | ---: | ---: | ---: |
| Midtown at dusk | 22.7 | 30.0 | 579 |
| Montréal in night rain | 21.7 | 30.3, 30.0 | 966, 986 |
| Paris in a daytime shower | 20.5 | 29.9, 30.3 | 1,998, 2,019 |

In Weather 1, the Paris reports at ticks 2,000 and 2,020 measured 20.0 and 25.0 FPS. The new LCD task can send one frame while the renderer draws the next. In the serial output, `draw_us` measures drawing, `submit_us` includes packing changed windows and waiting for the transfer buffer, and `lcd_us` measures completed transfers. These times overlap. The samples are short and the averaging windows can yield values just above the 30 FPS target.

An intermediate build triggered the core 0 idle watchdog during accelerated tests. The replay now allows time for the first display transfer and yields more often between batches. A later capture lacked one named result despite a passing summary. The test profile now permits a brief wait for the USB transmit queue to drain. The play profile keeps nonblocking serial writes.

The play profile used 2,767,308 of 3,145,728 application bytes and 42,448 of 327,680 bytes of static RAM. Runtime allocations are separate. The linker map included `tj_blend565`, `tj_orbit`, `tj_step`, `tj_reserve`, `tj_copy`, `tj_sprite`, `tj_siren` and `tj_turn`. The reference tests, scalar benchmark and replay driver were absent. After the verified upload, the board reported `Weather 4` with `test=0`, detected the GT911 at `0x5D`, initialized I²S at 48 kHz, restored volume 9/10 and reached `TITLE` at tick zero.

## Paris 1 on the JC4827W543C

On COM8, the first capture began partway through the tests and the checker rejected the incomplete run. A 55-second capture from reset recorded a complete suite 10 run. All 63 checks passed, including full-angle verification of the orbit routine, all 30 pairs of distinct entrances and exits and scripted touches at all six lights. A tap on the central island left the clock stopped. The ambulance dispatched at tick 200 and its countdown reached 28 seconds at tick 245.

The accelerated replay on seed 4827543 scored 26,340 twice in Paris. Both rounds lasted 5,435 ticks with 314 trips, three of five calls answered on time and 18 diversions. Free heap was 233,036 bytes before and after the 15 accelerated rounds. The first capture included four running Paris reports at 29.7, 30.0, 29.9 and 30.0 frames per second with 12–23 cars. These samples cover a short section of the muted test replay.

The play build used 2,422,332 of 3,145,728 application bytes and 53,720 of 327,680 bytes of static RAM. Runtime allocations are separate. The linker map included `tj_orbit`, `tj_step`, `tj_reserve`, `tj_copy`, `tj_sprite`, `tj_siren` and `tj_turn`. The test driver and scalar benchmark were absent. After the verified upload, the board reported `Paris 1` and `test=0`. The GT911 responded at `0x5D`, I²S initialized at 48 kHz and the game entered `TITLE` at tick zero.

## Response 2 on the JC4827W543C

Two separate 60-second Arduino Maker Workshop captures on COM8 each contained a complete suite 9 run with all 52 cases passing. The ten accelerated rounds produced matching gameplay results across captures. Free heap was 238,268 bytes before and after the ten rounds. The adaptive driver on seed 4827543 earned 19,364 in Midtown with three of three responses on time and 9,347 in Montréal with two of four on time.

In the live Montréal sequence the first safe dispatch occurred at tick 240, twelve seconds into play. The replay waits for a real dispatch before checking the pause and resume behavior. The first capture averaged 29.9 frames per second across seven running reports with an active ambulance. The speaker was muted. The sample tests measured a mixed peak of 22,599 on a signed 16-bit scale and the assembly mixer matched the reference. Listening on the physical speaker remains a separate check.

The play profile used 2,096,960 of 3,145,728 application bytes and 53,704 of 327,680 bytes of static RAM. The linker map showed `tj_step`, `tj_reserve`, `tj_copy`, `tj_sprite`, `tj_turn` and `tj_siren`. The test driver and scalar benchmark were absent. The verified upload booted into `TITLE` with `test=0`, the GT911 detected at `0x5D` and I²S running at 48 kHz.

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
- Use `capture_serial_output` with the discovered port, 115200 baud, 60,000 ms, and a 65,536-byte limit for the smoke suite. If a run straddles both capture boundaries, use `reset_and_capture_serial` once on the native USB Serial/JTAG port to start recording before boot. Print complete newline-terminated records. Opening the port can restart a board. Review the transcript and stop reason after capture completes.
- Emit a build ID, suite version, seed, and run number. Log `BEGIN`, one `CASE` per scenario, and `END` with expected, passed, and failed counts. The current progress report includes tick, active cars, total waiting vehicles, flow, trips, accepted taps, responder type, closed block, calls, on-time responses, lighting, rain intensity, frame rate, simulation time, drawing time, submission time, display transfer time, heap, and PSRAM. Pending arrivals appear separately. Audio underrun instrumentation is still open.
- Accept only a complete run for the intended build with all expected cases present and passing. Treat missing lines, an unexpected restart, or a truncated run as inconclusive. Capture a fresh full run. For a failure, retain the seed, tick, and first mismatch, fix the issue, and repeat the same case before the full suite.
- Compare two complete runs for identical traffic state and score. Measure timings separately from the correctness run with the C++ reference disabled.

## Physical checks

These checks require the actual display and speaker. They remain open after the automated replay.

On first launch, pick a city, try the light, go back a page, then choose Done or Skip. The game should start only when you tap a real light. Verify the guide stays dismissed after a power cycle. Reopen Help from the city cards and Pause. Check a paused emergency countdown before and after Help.

1. In the play profile, choose Midtown. Tap the center light, hold, then release. Expect one switch, a brief highlight and one click if sound is on. Try all four corner junctions and verify that adjacent lights stay put.
2. Pause and test Off and level 1. Drag the meter right and left. Check that one tap on the bar leaves the level unchanged. Step upward with + to check the louder levels, then use − or Off. Confirm that dragging across Resume leaves the game paused. Listen for distortion and check the saved level after restart.
3. Use Pause → Cities to open Montréal. Check the small orange indicators, queue badges, work lights and the boat as it disappears beneath the bridge. Confirm that vehicles stay away from the barricades.
4. Finish a scored round. Use Cities from the results screen and check the score and medal on the corresponding card. Tap that row to open the city and compare the record in Pause. Power cycle and check that all three records and your volume setting persist.
5. During a call, follow the cyan arrows and confirm the next light is easy to identify. Pause and resume with the siren active. Check for a smooth cutoff, a frozen timer and an audible return at the saved volume. Listen for the impact, dispatch chirp and three distinct sirens as the round progresses.
6. Finish one response in time and let another expire. Verify the 500-point bonus, the different outcome sounds and the delayed reopening after a missed deadline. Check the call totals on the results screen.
7. In Paris, try all six lights, then tap the island. Check that the diagonal chevrons match each road and the central monument stays clear. Watch approaching cars yield and circle counterclockwise. Hold one exit red, release the queue and check that entrants start moving again. Follow the two cyan guides during an ambulance call.
8. During the first two minutes, check sunset, rain at night, sunrise and the daylight shower. The lamps and windows should brighten gradually. Look for stray light trails or stuck drops. Check that rain fades down during alerts, stops on pause and follows the saved volume. Verify that the timer and clouds stay still during a pause.
9. On startup, check the passing cars and honks. Tap Intro during a horn and listen for a clean stop. Replay it and select a card before it finishes. Check that returning to the menu leaves the intro off and that mute survives a restart.
10. Open About and scan the QR code on the display with a phone. Expect [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/). Tap Back to return to the city cards.
11. Play multiple rounds in a row, switching cities between rounds. Inspect serial reports for resets, missed frames, decreasing heap or audio dropouts. Check that a new best appears only for a strictly higher score.
