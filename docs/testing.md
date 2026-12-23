# On-board test plan

The `midtown-test` profile runs the production traffic engine and renderer. It injects touch samples in landscape coordinates, checks the resulting state on the ESP32-S3, and reports progress over USB serial. The `midtown` play profile reads the physical GT911 and omits the test driver.

## Current replay

Each cycle contains 22 checks. It runs fast-forward simulations first, then about ten seconds of timed input and peak traffic. A run is complete when `BEGIN` and `END` share the same run ID and all 22 named results are present. A case counts as passed only if it reports `PASS`.

| Checks | Coverage |
| --- | --- |
| `assembly` | Compare Xtensa movement, reservations, copies and masked pixel rows with C++ results, including guards and alignment changes. |
| `turn-kernel` | Verify all 1,025 phases of the assembly interpolation against the C++ calculation on three curves. |
| `routes` | Check 4,608 seeded route choices for continuity, all 12 exits, route length, zero to two turns, and rush-hour distribution. |
| `turn-clearance` | Exercise all eight turn geometries, speed reduction, entry and exit continuity, left turns against opposing traffic, and a blocked receiving lane. |
| `rush`, `green-wave`, `gridlock` | Exercise heavier demand, drive a vehicle across three lights without stopping, then verify repeatable gridlock timing and final score on an unattended map. |
| `visible-turns` | Check that the live scripted round completes a turn before retry. |
| `peak-start`, `peak-run` | Seed 102 cars without overlaps and check simulation invariants through 53 ticks of peak traffic. |
| `traffic` | Exercise phase timing and a blocked exit. Run 900 ticks of seeded traffic twice, compare checksums, and check invariants. |
| `mapping`, `outside` | Verify hit boundaries and ignore a tap over the water. |
| `hold-and-retap`, `clearance`, `opposing-green`, `all-nine` | Exercise touch edges, held input, amber, all-red, the next green and all nine junctions. |
| `paused`, `sound-level`, `resume`, `invariants`, `restart` | Check clock suspension, volume selection, resumed motion, spacing, path ownership and reset. |

The automated run bypasses physical I²C reads. It exercises the press filter and game handler directly. Physical calibration, display appearance, and speaker output need separate checks. The sections below also describe planned coverage beyond the current 22 checks.

### Verify a saved capture

Save the Arduino Maker Workshop transcript as plain UTF-8 text and run `node tools/check-replay.js serial.txt` from the repository root. The [checker](../tools/check-replay.js) requires a complete Midtown 4 run with the expected seed and every named check. It ignores incomplete runs at capture boundaries, reports failures and rejects duplicate cases. It does not open a port or send anything to the device.

## Board results for Midtown 4

A 35-second capture on COM8 recorded two complete runs of suite 3. All 22 distinct cases passed in each complete run. The first and last partial runs were excluded from that count. The live replay completed left and right turns. The normal 16–24 car sequence averaged 29.0 FPS over 18 nonzero-tick reports, including pause and resume.

In the short stress scenario, 102 cars were in the simulation. Eighty-eight to ninety were waiting, so this measures congested traffic. Reports at ticks 19 and 40 showed 28.6–29.3 FPS. A sustained run with 100 moving cars, physical touch latency, speaker quality, and power-cycle verification of the saved best score remain unverified.

## Earlier renderer comparison

The initial Midtown smoke run used Arduino Maker Workshop MCP on COM8 at 115200 baud. The board reported 4 MB flash, 8 MB PSRAM, GT911 detection at 0x5D, and successful I²S initialization. Two 26-second captures each contained three complete runs with all 13 checks passing. Partial runs at the capture boundaries were excluded from the pass count.

| Renderer | Average frame rate | Mean time in display transfer | Active samples |
| --- | --- | --- | --- |
| Full frame, midtown-1 | 20.5 FPS | 40.8 ms | 18 |
| Changed tiles, midtown-2 | 29.0 FPS | 4.9 ms | 20 |

These are arithmetic means of the once-per-second reports with a nonzero simulation tick. The replay displayed 16–24 vehicles, including paused frames and menu transitions. These measurements do not establish frame rate with 100 cars, physical touch latency, or audio quality.

## Additional replay coverage to implement

1. Feed the GT911 adapter and the test player into one touch event queue. Use the same coordinate transform, hit testing, press and release rules, and pause handling for both. Inject events at the touch boundary so a test cannot directly change a light.
2. Store each event as a tick, contact ID, phase, and coordinates. Use a fixed traffic seed. During pause, keep the input clock advancing while the simulation clock is frozen.
3. Start the test suite automatically and repeat it in the test build. Allow time for the accelerated tests before each ten-second replay. Arduino Maker Workshop capture reads output only, so starting a test must never depend on receiving a serial command.
4. Compare assembly and C++ results on the same initial state and inputs. On the first difference, log the tick, vehicle or pixel index, expected value, actual value, and scenario. Fail the case. Check the game build links the assembly functions and excludes the replay driver.

### Midtown fixture

For the [480 × 272 layout](midtown-480x272.png), use junction centers at x = 77, 218, 359 and y = 66, 150, 234. These are landscape screen coordinates. Convert them to raw touch coordinates with the inverse calibration before injection. Test the real calibration separately.

| Test | Expected observation |
| --- | --- |
| Tap all nine centers individually, then the water at (455, 110) | Each center selects only its junction. The water selects nothing. |
| Hold (218, 150), release, then tap again during amber | Exactly one request and one click. The crossing clears before the opposite green. |
| Tap just inside and outside the hit area, then drag off the target | The same boundary rule applies to real and injected events. A drag cannot switch a second junction. |
| Fill the exit lane, then drain it | No car blocks the junction. Vehicles resume in order and keep their spacing. |
| Replay balanced demand with rotating signals and with one direction always green | Rotation scores higher. External queues continue accruing delay. |
| Stop a busy network, then reopen the route before the countdown ends | Warning clears when traffic resumes and fewer than 64 cars are waiting. Letting it expire ends the run. |
| Pause, mute, resume, and retry | No car moves while paused. Muting suppresses audio while feedback remains visible. A fresh retry restores the initial state. |
| Run full queues and draw clipped, odd-width sprites | Vehicle states and rendered pixels match the C++ reference. Guard bytes around buffers stay intact. |

## Arduino Maker Workshop MCP workflow

- Start with `list_connected_sketches`. Match the absolute Traffic Jam sketch path. Use `get_project_context` and `list_ports` to confirm the test profile and the attached device. The expected local port is `COM8`.
- Use `compile_sketch` and check the result. Upload with `upload_sketch` only after a successful current build for the same sketch and profile. Rediscover the port if Windows re-enumerates it.
- Use `capture_serial_output` with the discovered port, 115200 baud, 35,000 ms, and a 32,768-byte limit for the smoke suite. Print complete newline-terminated records. Opening the port can restart a board. Review the transcript and stop reason after capture completes.
- Emit a build ID, suite version, seed, and run number. Log `BEGIN`, one `CASE` per scenario, and `END` with expected, passed, and failed counts. The current progress report includes tick, active cars, total waiting vehicles, flow, trips, accepted taps, frame rate, simulation time, drawing time, display time, heap, and PSRAM. Track audio underruns and separate blocked arrivals in a later run.
- Accept only a complete run for the intended build with all expected cases present and passing. Treat missing lines, an unexpected restart, or a truncated run as inconclusive. Capture a fresh full run. For a failure, retain the seed, tick, and first mismatch, fix the issue, and repeat the same case before the full suite.
- Compare two complete runs for identical traffic state and score. Measure timings separately from the correctness run with the C++ reference disabled.

## Physical checks

Use a five-point calibration screen and tap one live intersection on the actual device. Compare raw and mapped positions in the capture. Check small text, color order, smooth turns, and responsiveness at peak demand. Listen for clicks, static, or repeated warnings. Record physical display, touch, and speaker checks separately because synthetic input and serial output alone cannot establish these results.
