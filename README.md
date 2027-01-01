# Traffic Jam

[![Buy Me a Coffee](https://img.shields.io/badge/Buy_Me_a_Coffee-FFDD00?logo=buymeacoffee&logoColor=black)](https://www.buymeacoffee.com/thelastoutpostworkshop) [![Donate via PayPal](https://img.shields.io/badge/Donate_via_PayPal-003087?logo=paypal&logoColor=white)](https://www.paypal.com/donate/?hosted_button_id=GF3QFYJ2BX9SA)

**[Install Traffic Jam from the firmware page](https://thelastoutpostworkshop.github.io/firmware/)** · [Version 1.0.0 release notes](https://github.com/thelastoutpostworkshop/firmware-releases/releases/tag/traffic-jam-v1.0.0)

Pick a city and control its traffic lights on the JC4827W543C or JC4827W543R. Give drivers a clear route through the next block before you release the queue behind them.

![The three city cards showing example best scores and medals from the automated replay](docs/cities.png)

## Install over USB

You can install all three cities directly from your browser. No Arduino tools are required.

1. Open the [Workshop firmware page](https://thelastoutpostworkshop.github.io/firmware/) in Chrome or Edge on a computer. Find **Traffic Jam** and click **View firmware**.
2. Under **Choose your board**, match the letter on your board or the touch option on your order.
   - **JC4827W543C** — IPS Capacitive touch (GT911)
   - **JC4827W543R** — IPS Resistive touch (XPT2046)
3. Back up any data you need. Uploading replaces the current firmware. Close any serial monitors and connect the board with a USB data cable.
4. Check **My board matches**, click **Upload firmware** and select the board’s USB serial port. Keep the board connected until the upload finishes.

When the city cards appear, tap a city to play. On your first visit, the game offers a short tutorial.

### Calibrate a resistive screen

Try a normal boot first. The [touch driver](src/hardware/ResistiveTouch.cpp) starts with measurements from [ChassaB’s July 2026 adaptation](https://github.com/thelastoutpostworkshop/JC4827W543_AnimatedGIF/issues/5#issuecomment-4910543809). If your taps land in the wrong place, calibrate the panel once.

1. Hold the screen down while pressing and releasing **Reset**. Keep holding until **Touch calibration** appears.
2. Lift your finger. Press the bright target until it fills, then release. Follow the four corners in order. A blunt touchscreen stylus helps with accuracy.
3. After **Calibration saved**, try Help and the volume slider in Pause. The board remembers your calibration across restarts. To repeat it, hold the screen through Reset again.

If a target times out after 12 seconds or the readings are inconsistent, the previous calibration stays in place. See the [test notes](docs/testing.md) for coverage and the remaining physical checks.

## Choose a city

**See all three high scores on the city screen.** Each card shows your best score and its medal, even during the intro. A dash means you have yet to score a point in a completed round there. The example above uses the automated replay’s scores.

When the game starts, watch for the taxi in Midtown, traffic on the Montréal bridge and glints on the Eiffel Tower. The opening street sounds and animation last eight seconds. Tap **Intro** to stop or replay them. You can choose a city immediately. Returning to the menu leaves the intro off. The saved volume setting applies here too, and the animation works on mute.

| City | The challenge | Silver | Gold |
| --- | --- | ---: | ---: |
| Midtown | Three bridges carry the New York rush hour. Coordinate adjacent greens to clear each avenue. | 8,000 | 18,000 |
| Montréal | Work crews have closed both outer bridges. Keep the middle crossing open long enough for traffic diverting from the side streets. | 5,000 | 10,000 |
| Paris | Meter six boulevards feeding the roundabout at the Arc de Triomphe. Keep the exits clear for cars already on the circle. | 12,000 | 24,000 |

Completed rounds below silver earn bronze. Tap anywhere on a card, including its score, to open that city. The first time you choose a city, you can practice before starting the clock.

### Your first light

![Tap the practice junction to change its green arrows](docs/guide-lights.png)

Tap the practice junction as often as you like. Use **Next** to learn the [emergency route](docs/guide-rescue.png) and [scoring rules](docs/guide-score.png). **Skip** or **Done** takes you to your chosen city. Tap a real light to start the round.

The board remembers that you’ve seen the guide. You can reopen it with **Help** on the city screen or in **Pause**. Closing Help returns you to the same menu. During a round, your traffic, weather and emergency timer stay frozen until you resume.

The early waves leave a little more time between arrivals. The extra spacing gradually disappears by 01:20.

![Montréal with one open crossing, two work sites, and approaching traffic](docs/montreal.png)

### About the workshop

Tap **About** on the city screen to see the creator of [The Last Outpost Workshop](https://thelastoutpostworkshop.github.io/about/). Scan the code with your phone to open [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/). Tap **Back** to return to the cards.

![Workshop portrait and a scannable QR code for Maker Tools](docs/about.png)

## Play

- Tap a junction to start the round and switch its lights. Green chevrons show which direction can move. An amber light means the junction is changing. Cars already crossing finish before the next green.
- Watch the cars before changing a light. Amber indicators flash on the side a driver intends to turn. Red brake lights show a driver slowing or waiting. A left turn needs the entire junction clear. A right turn can share it with compatible traffic.
- Watch the timer, completed trips, and ten-second flow percentage. Open the downstream light before releasing a long queue. Waiting vehicles outside the map also count toward delays.
- Earn 100 points per completed trip and 500 for each emergency call answered on time. Each second of accumulated vehicle waiting time costs one point. The score has a floor of zero.
- Amber badges beside entrances count vehicles waiting off-screen or hidden by the top bar. A **Gridlock** warning means traffic has stopped clearing. An **Overload** warning means at least 64 vehicles are waiting. Get cars through the junctions and bring the backlog below 64 before the countdown expires.
- Tap pause in the upper right to adjust sound, return to Cities, restart, or resume. Returning to Cities discards the current round. A retry starts with the same arrival schedule. New records are saved on the board and appear on the city cards, pause menu and results screen.

### Day, night and rain

![Paris in the rain at night, with the Arc de Triomphe lit up, headlights and street reflections](docs/paris-rain.png)

All three cities start in daylight. Look for a sun, moon or rain cloud beside the city name between emergency calls. The lighting follows the round clock. Pause freezes the weather, and retry starts the same sequence again.

| Round time | Conditions |
| --- | --- |
| 00:12–00:36 | Sunset. Windows light up, streetlamps glow and headlights come on. |
| 00:40–01:00 | Night shower. Watch the reflections of traffic lights on the pavement. |
| 01:04–01:28 | Sunrise. Headlights fade and the streets return to daylight. |
| 01:34–01:54 | Daytime shower. The sky clears before the cycle repeats at 02:00. |

Rain builds and eases gradually. At its heaviest, drivers reduce their cruising speed by about one eighth. Give queues more time to clear before switching a light. Ambulances and other responders slow down too. The deadline stays at 30 seconds.

Rain sounds follow the speaker setting and fade under sirens and alerts.

### Paris

![Traffic circulating around the Arc de Triomphe in Paris](docs/paris.png)

Tap any of the **six lights** to start. Each light switches between a boulevard leading to the Arc and a north–south street. The slanted chevrons match the direction of the diagonal roads. From 01:00 the busier pair shifts every 30 seconds between the northern, middle and southern boulevards.

- **Open the exit first.** If you see a queue between the circle and a light, give that boulevard a green. This makes room for new arrivals bound for the same exit.
- Watch the yield markings. Drivers wait for a gap, travel counterclockwise and blink right before leaving. The circle has no traffic light.
- Give the two north–south streets a continuous green long enough for a queue to pass all three lights. Then check the exits again.

### Emergency calls

![An ambulance responding to a blocked street in Midtown](docs/dispatch.png)

The first call can arrive ten seconds into a round. Look for a yellow warning triangle and a vehicle with flashing lights. The city label becomes a **30-second countdown**. An ambulance, fire truck or police cruiser needs your help to reach the marked street.

- Follow the cyan arrows. The flashing brackets show the next light. An arrow pointing up or down needs a north–south green. Sideways and diagonal arrows need a boulevard green.
- Clear the traffic ahead. A responder gets first choice of a free path on green but still waits behind other cars, at red lights and when the receiving lane is full.
- Get the unit through the last marked junction in time to earn **500 bonus points** and reopen the road. If time runs out, a relief crew reopens the road eight seconds later. The responder continues to its normal exit.

In Midtown and Montréal, three lights lead to the scene. A crash closes both directions of one block. Drivers take a detour to their original destination or wait if no legal path exists.

In Paris, a crash closes the inbound lane of a boulevard. New drivers use a neighboring entrance and keep their destination. Follow the two marked lights to guide the responder onto the circle and out toward the scene. It yields to circulating traffic just like any other vehicle.

The game waits for a clear crash site and a safe entry gap before starting the next incident. Calls are at least 48 seconds apart. Pausing stops the countdown.

The impact and radio chirp announce the call. Each vehicle has its own siren, louder near the center of the map. Separate short cues signal success, a missed deadline and road reopening. Every effect follows the pause menu volume, including Off.

### Speaker volume

In **Pause**, place a finger on the meter and slide right to raise the volume or left to lower it. The level changes relative to your starting point. Use **−** and **+** for single steps or **Off** to mute. The game previews changes and remembers the setting after you lift your finger. Levels 1–3 retain their original amplitudes and levels 4–10 provide extra range.

![Rendered pause control with the volume set to 7](docs/volume.png)

### Results

Beat the previous city record to earn the **New best score!** banner. A tie leaves the record unchanged. The results screen shows your medal, trip count, score, city record, duration, flow across the whole round and the longest continuous wait, rounded up to a second. The **On time** row shows how many calls you answered before the deadline and how many bonus points you earned. The flow indicator during play covers only the last ten seconds.

![Midtown results with four on-time responses, a 2,000-point bonus and a new best score](docs/results.png)

## Midtown routes

![Midtown in motion](docs/midtown-start.png)

![Five frames of an eastbound blue car turning left, then a yellow taxi turning right](docs/turns.png)

*Turn sequences rendered from the game sprites. The blue car takes a wide left across the junction. The taxi follows a tighter curve around the near corner.*

Each car has one of 12 exits. The [route planner](src/engine/Routes.cpp) picks a direct path, a turn onto a crossing street, or two turns to reach a parallel street. An exit only counts as a trip when the driver reaches the assigned destination. Cars slow down for bends and wait behind the stop line until the receiving street has room.

Arrivals build over four minutes. From 01:00 to 03:00 more vehicles head east toward the bridges. Clear the approaches from the river back toward the west. Keep an eye on the side streets where turning traffic can back up.

See the [development plan](PLAN.md) for the architecture and future cities. Midtown and Montréal share junction locations. Paris uses its own [roundabout model](src/engine/Paris.cpp). The [district data](src/cities/District.h) controls the open bridges, initial lights, demand timing, medal thresholds and record keys. Montréal has ten active entrances and ten exits.

## Build from source

To modify or test the game, open this folder as a sketch in [Arduino Maker Workshop for VS Code](https://github.com/thelastoutpostworkshop/arduino-maker-workshop). Select your ESP32-S3 serial port and the [build profile](sketch.yaml) for your touchscreen, then compile and upload. Both play profiles target the 480 × 272 IPS display with 4 MB flash and 8 MB OPI PSRAM. For serial logs, use 115200 baud.

| Profile | Purpose |
| --- | --- |
| `midtown` | **JC4827W543C** with GT911 capacitive touch. Default play build. |
| `midtown-resistive` | **JC4827W543R** with XPT2046 resistive touch. Play all three cities with the same sound, gestures and game rules. |
| `midtown-test` | Run the capacitive board replay for all three cities with scripted touches and report results over serial. Flash `midtown` again to play. |

All profiles use Arduino ESP32 3.3.12 and GFX Library for Arduino 1.7.0. The capacitive profiles use TAMC_GT911 1.0.2. The resistive profile uses XPT2046_Touchscreen 1.4.0.

## Inside the game

Core 0 runs the traffic simulation at 20 Hz. Core 1 collects input, renders the latest traffic snapshots and [packs changed regions](src/graphics/Transfer.h). A lower-priority task on core 0 sends those regions to the display while core 1 draws the next frame. The [assembly routines](src/asm/TrafficKernels.S) advance vehicles, reserve intersection paths, restore RGB565 spans, draw masked sprites and mix the siren into the stereo output. The [assembly turn routine](src/asm/Turn.S) interpolates a quarter-circle lookup table for each turning car. The [orbit routine](src/asm/Orbit.S) calculates a position anywhere around the Paris roundabout using a fixed-point angle. The [RGB565 blend routine](src/asm/Blend.S) fades the city between daylight, sunset, illuminated night and wet conditions. The [street audio routine](src/asm/Street.S) expands and interpolates the intro to 48 kHz for the speaker. The renderer selects one of 32 orientations for each car and draws its active lamps. C++ manages game rules, timing, devices, and the [on-board tests](docs/testing.md).

The [artwork generator](tools/paint.js) draws scenery, vehicles, signals, and menus at four times the display resolution and exports RGB565 artwork to `src/graphics/Art.h`. The [menu illustrations](tools/menus.js), [Montréal scenery](tools/montreal.js), [Paris landmarks](tools/paris.js), [diagonal signals](tools/paris-signals.js) and [emergency vehicles and crash sites](tools/response.js) are drawn by the same generator. The header is checked in. Regeneration requires Node.js, the `sharp` package, and Segoe UI or a compatible font. After changing the artwork, run `node tools/paint.js` followed by `node tools/night.js` from the repository root. The [night generator](tools/night.js) uses the daytime maps to build three indexed images in `src/graphics/Night.h`.

To regenerate the menu assets, run these commands from the sketch root. The image scripts use the same font and Sharp library as the main artwork. The About script also needs the Node.js `qrcode` package. The portrait and soundtrack are included locally.

```sh
node tools/intro-cars.js
node tools/guide.js
node tools/about.js
node tools/street.js
```

The [guide generator](tools/guide.js) packs the three pages and the alternate practice light into `src/graphics/Guide.h`. Run it with `--preview` to export PNGs. After changing [the firmware version](src/Version.h), regenerate the About page.

The [street recording](tools/street.wav) was generated with Sound for this game, filtered and leveled for the board, then stored as 16 kHz mono audio. The [encoder](tools/street.js) compresses it to one byte per sample. The [About page generator](tools/about.js) uses the same [portrait](tools/portrait.webp) as the workshop website.

[View the original design illustration](docs/midtown-detail.png)
