# Traffic Jam development plan

**First playable goal** — Manage a three-by-three grid during rush hour. The player should be able to see a queue forming, tap a junction to relieve it, and watch the effect travel down the street.

## Midtown

![Midtown screen at the native 480 by 272 resolution](docs/midtown-480x272.png)

[Inspect the larger illustration](docs/midtown-detail.png)

Midtown is a New York-inspired district beside a river. Three avenues meet three cross streets leading to bridges. Cars follow routes from an entrance to an exit. The first level teaches timing through the street layout.

For example, two full blocks separate an avenue from the river. Opening the upstream light first does little because the next block is full. Opening the bridge approach first creates space. The player can then release each queue in sequence and send a wave of cars across the bridges.

### Look and feel

- Use a contemporary, sunlit miniature city with smooth edges, soft directional shadows, rounded cars, and clear sans-serif type. Give each neighborhood recognizable landmarks such as the fountain, tennis court, and marina.
- Keep all nine junctions visible in landscape. Use dark, quiet roads and brighter moving cars. Draw green chevrons along the open direction and red stop bars across closed approaches. Show amber during a switch. Make direction readable in grayscale.
- Show district, elapsed time, completed trips, flow percentage, and pause along the top. Keep detailed statistics on the results screen. The screenshot values are illustrative.
- Start with 48 × 48 pixel touch areas centered on each junction. A touch immediately highlights the requested junction. Interpolate vehicle positions between simulation ticks and use curved paths through turns. Test for ghosting, clipping, and tearing under heavy traffic.
- Prepare antialiased scenery and sprites offline. Bake shadows into the scenery, cache it in PSRAM, and update only the changing regions during play. Preserve highlights and contrast after conversion to RGB565.

### Rules and scoring

- **Signals.** One tap requests a switch between north-south and east-west. Ignore held touches and repeated taps during a switch. Move from green to amber to all-red. Allow cars already crossing to clear before granting the opposing green.
- **Vehicles.** Allow straight movements, right turns, and protected left turns. Maintain lane order and a minimum gap. A car can enter an intersection only if its path is free and it can reserve room in the receiving lane.
- **Demand.** Increase arrivals in waves. Retain arrivals queued outside the map. Use a fixed seed for retries so players can compare strategies under the same conditions.
- **Flow.** Over a rolling ten-second window, divide total time spent moving by total vehicle time, including time waiting to enter. Show a dash if the window contains no traffic.
- **Score.** Award 100 points per trip and 500 per on-time response. Deduct one point per second of cumulative waiting time, including unfinished trips. Show the worst wait on the results screen. Tune the weights so a balanced rotation beats a permanently green avenue under balanced demand.
- **Gridlock.** Warn after five seconds with at least ten waiting vehicles and no new crossings or exits, or when at least 64 vehicles have been waiting for five seconds. Label the latter case Overload. Cancel the warning when the backlog falls below 64 and traffic clears again. Allow enough time for a complete signal change. If the countdown expires, show results and offer a one-tap retry.

### Emergency response

In Midtown and Montréal a crash can close one of six interior blocks. The first call becomes eligible at ten seconds. Choose a clear block and a safe entry for the responder, checking again a second later if needed. Allow at least 48 seconds between dispatches. Alternate among ambulances, fire trucks and police cruisers.

Mark the three required approaches with cyan arrows and highlight the next junction. Give the responder priority when reserving a free path on green. Keep normal queue spacing and respect the red signal and receiving lane capacity. Reopen the street as soon as the responder clears the third junction within 30 seconds. On a missed deadline, keep the closure for eight more seconds. Count responses and show the earned bonus on the results screen.

Divert affected drivers to the same exit without U-turns. A replacement route can have up to seven legs. If a car cannot detour legally, it waits for the street to reopen.

### Paris roundabout

![The Paris roundabout during play](docs/paris.png)

Six boulevards radiate from the Arc de Triomphe. A pair of north–south streets crosses the approaches at six player-controlled signals. A car bound for the circle must yield to circulating traffic. Each car reserves enough space at its intended exit before entering. This keeps the ring moving when a downstream light turns red.

The [Paris engine](src/engine/Paris.cpp) places each car on an approach, a curved ramp, the counterclockwise circle or an exit. Short curved ramps join the boulevards to a circle with a 56-pixel radius. All circulating cars travel at the same speed, with a minimum separation of 24 pixels along the ring. A blocked inbound lane diverts arrivals to a neighboring boulevard. Responders travel through two marked signals and yield before merging.

### Daylight, street lighting and rain

![Montréal at night](docs/montreal-night.png)

The [weather clock](src/engine/Weather.h) runs on the same 20 Hz timeline as traffic. It repeats every two minutes. Starting in daylight gives players time to read a new map before the first sunset. Night rain and a second daytime shower ramp up and taper off. Pause holds the current sky, traffic and drops. Retry starts from clear daylight.

The [night generator](tools/night.js) lights landmarks, windows and bridge decks separately in each district. Storing one palette and a byte per scene pixel keeps all three night maps within 338,496 bytes of flash. The [renderer](src/graphics/Atmosphere.cpp) expands only the active city in PSRAM, prepares the wet surfaces and sunset colors, then blends a few strips per frame. Signals, emergency guides and text retain their original brightness. Headlights follow each car's heading. Brake lights, streetlamps and signals reflect on the wet roads.

Rain lowers cruise speeds by up to one eighth in both traffic engines. The same reduction applies to every occupied slot on the Paris roundabout. Arrival schedules and deadlines stay fixed. Generate the sound of rain in the audio task and reduce it during dispatch cues and sirens.

### Opening sequence and About

The cards respond to taps from the first frame. An eight-second [menu clock](src/engine/Intro.h) drives the city illustrations while the simulation is idle. The [animation](src/graphics/CityIntro.cpp) restores small bands of the original title art, moves vehicles across the roads, adds horn marks and light effects and nudges each card arrow in turn. On completion or manual stop the cards return to the original art. The Intro button lets the player replay it. Choosing a city or opening Help or About ends playback.

The speaker task expands 80 mono samples into 240 stereo frames at a time. A 256-entry table preserves quiet engine sounds between loud horns. The assembly kernel interpolates three output frames per sample, applies the saved volume and writes both channels. When interrupted, the voice fades out in one five-millisecond block before the next cue.

The About screen stores [the workshop portrait](tools/portrait.webp), a short introduction and the [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/) QR code in a single compressed image. Decode it directly into the display buffer once on entry. The QR modules are four pixels wide, with at least four white modules on every side. The board can display the page offline.

### First play and difficulty

The [three-page guide](tools/guide.js) appears after the first city selection. Practice changes the example light without changing the prepared simulation. Skip and Done set a single saved preference. Help on the title screen returns to the title. Help in Pause returns to Pause with traffic, weather and emergency timers frozen. Commands carry the displayed page so a late Next cannot advance a second time.

The [shared arrival adjustment](src/cities/District.h) spaces out the opening waves in all three districts and tapers to zero by 80 seconds. From 60 seconds Paris shifts demand to a different pair of boulevards every 30 seconds. Keep the medal thresholds, waiting penalty and rescue deadlines unchanged. Compare each change across 512 seeds and four policies per city in the [test report](docs/testing.md).

The paused and finished menus dim the street using the RGB565 assembly blend. Pause compares the current score with the saved city record. A strict improvement triggers the results banner.

### Speaker feedback

Play a short, soft click when a tap is accepted, an alert when gridlock threatens, and a brief cue at the end of a round. Rate-limit warnings so persistent queues stay quiet. Let players mute the game or adjust volume in the pause menu. Retain the setting across restarts. Pair every cue with visible feedback.

Pair the crash with an impact and radio chirp. Use alternating notes for the ambulance, a long sweep for the fire truck and a quick yelp for the cruiser. Raise the siren volume near the map center and lower it during foreground cues. Play separate sounds for success, timeout and road reopening. Silence the siren during pause.

Queue sound events for nonblocking I²S playback. Test at low volume first. Check that bursts of taps produce one cue per accepted switch and that audio never delays simulation ticks or frame transfers.

## Target and workflow

| Item | Plan |
| --- | --- |
| Hardware | Guition JC4827W543C with capacitive touch or JC4827W543R with resistive touch, ESP32-S3, 4.3-inch 480 × 272 screen. Expected memory is 4 MB flash and 8 MB PSRAM. Verify both during bring-up. |
| Toolchain | VS Code with [Arduino Maker Workshop](https://github.com/thelastoutpostworkshop/arduino-maker-workshop) and the Arduino ESP32 core. Use the repository root as the sketch folder. |
| Sketch | `JC4827W543-traffic-jam.ino` at the root. Organize C++, headers, and preprocessed assembly files beneath `src/` following the [Arduino sketch specification](https://docs.arduino.cc/arduino-cli/sketch-specification/). |
| Profiles | Use `midtown` (GT911), `midtown-test` (GT911 replay) or `midtown-resistive` (XPT2046). The play builds share the same board options, engine, artwork and Xtensa kernels. |
| Local connection | The current Windows port is `COM8`. Discover the port again through the extension before uploading or capturing logs. |

Start with the [Guition specification](https://www.guition.com/icms/upload/fb081940d6fc11f09850077a33e1404f/FTPData/UEditor/file/2026121/1768961095791/JC4827W543%20Specifications-EN.pdf#page=3), [capacitive board configuration](https://devices.esphome.io/devices/guition-jc4827543c/), and [speaker and display pin reference](https://github.com/78/xiaozhi-esp32/blob/main/main/boards/guition/jc4827w543/README.md). Check the actual revision against the NV3041A QSPI display, GT911 or XPT2046 touch controller, and NS4168 amplifier on the P7 speaker output before fixing the pin assignments.

## Architecture

**Hand-written Xtensa LX7 assembly runs the critical simulation, rendering and siren mixing loops.** Arduino C++ owns game policy, scheduling, and devices. The aim is to spend the majority of computation in the assembly routines. Measure that share on the board with the C++ reference code disabled.

### Responsibilities and source layout

| Location | Work |
| --- | --- |
| `JC4827W543-traffic-jam.ino`, `sketch.yaml` | Start the Arduino application and define the play and automated-test profiles. |
| [TrafficKernels.S](src/asm/TrafficKernels.S) | Step batches of vehicles, reserve paths through junctions, draw masked sprites, copy RGB565 spans and mix a wavetable siren with a gain ramp and saturation. |
| [Street.S](src/asm/Street.S) | Decode the intro through a lookup table, interpolate from 16 to 48 kHz and apply the requested volume to both channels. |
| [Blend.S](src/asm/Blend.S) | Blend RGB565 pixels between lighting states in 32 steps, using paired loads and stores when aligned. |
| [Orbit.S](src/asm/Orbit.S) | Convert a 16-bit angle to screen offsets by interpolating adjacent samples of a full circle. |
| [Turn.S](src/asm/Turn.S) | Interpolate fixed-point positions on a quarter-circle for turning vehicles. |
| `src/engine/` | C++ owns the simulation clock, game state, traffic light timing, route selection, incident scheduling, detours, demand, score and gridlock rules. |
| `src/graphics/`, `src/cities/` | C++ loads city layouts and assets, prepares draw lists, and runs menus and the renderer. |
| `src/hardware/` | C++ manages GT911 input or calibrated XPT2046 input, display transfers, buffer ownership, cue generation, siren pitch and gain, and I²S output. |
| `src/testing/` | Replay touches, run C++ reference calculations, check results, and emit serial diagnostics. |

### Calling assembly from C++

Expose the assembly entry points through a shared header with C linkage. Use fixed-width integers and aligned, preallocated arrays. Pass a whole batch of vehicles or a contiguous span of pixels to each call. A junction reservation is a single decision shared by all cars competing for the same space.

```cpp
extern "C" {
    void tj_step(Motion* cars, uint32_t count);
    uint32_t tj_reserve(uint32_t* used, uint32_t mask,
                        int32_t available, uint32_t green);
    void tj_sprite(uint16_t* dst, const uint16_t* src, uint32_t pixels);
    void tj_copy(uint16_t* dst, const uint16_t* src, uint32_t pixels);
    void tj_blend565(uint16_t* dst, const uint16_t* a, const uint16_t* b,
                     uint32_t pixels, uint32_t level);
    void tj_orbit(OrbitPoint* out, const OrbitPoint* table, uint32_t angle);
    void tj_turn(TurnPoint* out, const TurnPoint* samples, uint32_t phase);
    uint32_t tj_siren(int16_t* stereo, uint32_t frames, const int16_t* table256,
                      uint32_t phase, uint32_t increment, const int32_t* gain);
}
```

Keep assembly independent of Arduino classes. Verify field offsets, sizes, and alignment at compile time. Follow the Xtensa calling convention. Keep active vehicle arrays and headlight masks in internal SRAM. Store cached artwork and the packed display buffer in PSRAM. Evaluate [ESP32-S3 vector instructions](https://www.espressif.com/products/socs/esp32-s3) for the busiest loops against measured scalar performance.

### Dual-core execution

| Task | Sequence |
| --- | --- |
| Core 0, simulation | Consume queued input at the next tick, update signals and routes, compute movement limits, reserve paths, step vehicles, score the result, and publish a complete snapshot. |
| Core 1, presentation | Poll touch, acknowledge taps immediately, queue commands, interpolate snapshots, draw the frame and pack changed tiles for the display. |
| Core 0, LCD | Transfer the packed windows over QSPI at a lower priority than traffic and audio. |
| Core 0, audio | Generate stereo street audio, rain, sirens and cues in 48 kHz blocks and feed the I²S driver. |

Core 0 is the sole writer of traffic state. Record the tick when each input takes effect. Publish immutable, tick-numbered snapshots through a synchronized handoff. Never overwrite a snapshot still in use. If rendering falls behind, skip a presentation update and keep the simulation on its fixed clock.

The [transfer code](src/graphics/Transfer.h) merges adjacent 16 × 16 tiles into rectangular windows. A single 261,120-byte buffer in PSRAM holds up to one screen of packed pixels. Core 1 can paint the next frame while the LCD task sends the previous one. A semaphore prevents Core 1 from reusing the buffer until the last window has been sent. Full redraws wait for completion so that players see the new screen before its controls become active.

### Performance and correctness

| Measure | Initial target |
| --- | --- |
| Display | 480 × 272 RGB565 at 30 frames per second |
| Simulation | 20 fixed ticks per second, 50 ms per tick |
| Load | 100 or more simultaneous vehicles |
| Touch | Under 50 ms to visible acknowledgment, measured separately from the signal transition |
| Gameplay allocation | Zero dynamic allocations in the steady-state game loop |

Check every assembly routine against a C++ reference with identical inputs and separate output buffers. Compare state and pixels exactly, including empty queues, full lanes, clipped sprites, and unaligned starts. The play build uses assembly and excludes the reference and replay code.

Use [Arduino Maker Workshop MCP serial capture](docs/testing.md) to report case outcomes and the first mismatch. Time simulation, drawing, display transfer, and touch response separately. Record frame rate, active cars, memory, and audio underruns under load. Verify the core assignments and timing targets on hardware before treating them as achieved.

## Implementation

Core 0 publishes traffic snapshots through a one-item queue. Core 1 collects input, interpolates cars and hands changed tiles to the LCD task. The audio task runs independently. The [assembly kernels](src/asm/TrafficKernels.S) include the 48 kHz siren mixer. It returns the phase for the next block so a pitch change can continue the waveform smoothly.

The [route planner](src/engine/Routes.cpp) chooses one of 12 destination lanes before a vehicle enters. Its route can be straight, cross the grid with one turn, or reach a parallel road with two turns. Each pending car retains its original arrival time so holding a queue cannot change the rush-hour destination mix.

A turn reserves its path and enough room to merge into the next block. Right turns reserve the near corner, straight vehicles reserve two quadrants, and left turns reserve the entire junction. A car already committed to a movement clears it before another direction receives green. The renderer uses 32 vehicle headings, flashing amber indicators, and rear brake lamps.

Montréal is the second playable city. Its [district](src/cities/District.h) disables the outer two bridges in both directions. Westbound traffic can only enter at the middle span. The route planner directs eastbound detours onto the center street before crossing the river. The two cities use the same 3 × 3 junction coordinates. Paris uses separate road geometry and merge rules.

The title screen offers all three districts. The [session](src/engine/Session.h) holds one simulation at a time and reuses its storage when the player switches maps. Compact transit buses, delivery trucks and taxis use the same 19-pixel spacing as cars. A ferry travels behind bridge decks. Fountain reflections and construction beacons use the same fixed simulation clock. Each city has its own record and medal thresholds. The simulation publishes all three records in every [screen snapshot](src/engine/Controls.h). The city cards, pause menu and results read the same values. Only a changed record or a full redraw updates the corresponding score row. The intro restores pixels above that row. The results show whole-round flow and the longest continuous wait, including time outside the visible map.

An automated player compares four strategies on each city with a one-tap-per-second limit. The [desktop tests](docs/testing.md) reuse the traffic engine and renderer. The board runs real Xtensa kernels, compares them with reference results and measures cycle counts. Timing a kernel in isolation does not establish the fraction of the total frame spent in assembly.

The [hardware test suite](docs/testing.md) covers routing, spacing, signal changes, seeded retries, emergency dispatch, detours, the countdown across pause and resume, terminal scoring, nine assembly kernels, changing weather, synthesized effects and a short 102-car queue test. Physical touch calibration and audio quality still need a hands-on check.

## Milestones

- [ ] **1. Verify the board and visual design.** Build through Arduino Maker Workshop. Show the native Midtown concept, inspect colors and type, check all nine touch areas, play a soft cue, and capture a startup report.
- [x] **2. Play one intersection.** Implement the vehicle and junction assembly routines. Replay simulated touches through the normal input path. Pass queue, signal, and assembly comparison tests.
- [x] **3. Connect nine intersections.** Add the Midtown road network, assembly sprite drawing, turn paths, and downstream queues. Demonstrate a coordinated green wave across three lights.
- [x] **4. Finish a round.** Add rising demand, flow, scoring, audio, pause, gridlock, results, and retry. Confirm identical results for the same seed and touches.
- [ ] **5. Test peak traffic.** Run the [on-board test plan](docs/testing.md) via Arduino Maker Workshop MCP. Review timing, memory, sound, and errors. Verify the play build with physical touch.
- [x] **6. Add another city.** Montréal uses a single bridge, two construction closures and traffic detours.
- [x] **7. Compare strategies and polish both cities.** Run repeatable desktop and hardware tests, add vehicle varieties, animated scenery, illustrated navigation, medals and detailed results.
- [x] **8. Manage incidents.** Dispatch three types of emergency vehicle, mark a path to the crash, route traffic around closures, score rescues and add distinct sirens and event sounds. Verify both cities through scripted touches and serial capture.
- [x] **9. Add Paris.** Implement six signalized approaches, diagonal boulevards, a counterclockwise roundabout, responder routes, the Xtensa orbit routine and a third city record. Verify every origin and destination pair.
- [x] **10. Change light and weather in all three cities.** Add dusk and dawn, lit landmarks, vehicle lamps, day and night showers, road reflections, changing speeds and rain audio. Verify the transitions, pause and retry.
- [x] **11. Animate the city menu.** Play street sounds with synchronized traffic, support immediate selection, stop and replay, and offer a workshop About page with a portrait and QR code.
- [x] **12. Teach the first round.** Offer a practice signal, an illustrated route and a scoring example, with Help available throughout the game.
- [x] **13. Balance traffic.** Ease the opening waves, vary Paris rush traffic and measure the effect across all cities.
- [x] **14. Polish the menus and results.** Improve contrast, compare scores and highlight a new record. Display the version in About.
- [x] **15. Prepare the local release.** Include [installation instructions](RELEASE.md), a desktop gameplay preview tool, packaged firmware, committed source and checksums.
- [ ] **16. Review the release on the physical display.** Finish the physical checks above and in the [test plan](docs/testing.md), including first play, saved settings after power cycling, a longer play session and the speaker mix.

## Later cities and modes

Try left-hand traffic in London and cycle crossings in Amsterdam. Keep lanes, allowed turns, arrival patterns, and art in each city's data so the engine can support them all.

Progress from manual lights to adjustable timers, synchronized signals, vehicle sensors, and conditional rules. Expand survival play into a career, sandbox and daily challenges. Explore a congestion heatmap after measuring its effect on frame rate.
