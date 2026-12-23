# Traffic Jam

*Every second counts. Every light matters.*

Control the lights in a miniature city during rush hour. Open a path through three junctions, then catch the growing queue on the cross street before it blocks the next intersection.

[![Midtown concept with nine intersections, a waterfront, and a live traffic display](docs/midtown-480x272.png)](docs/midtown-detail.png)

**Midtown** is the proposed first map. The image shows the native 480 × 272 layout in RGB565 colors. Select it for a [larger design illustration](docs/midtown-detail.png). The numbers are illustrative.

## Project status

**Design and planning.** The screen is a concept. There is no playable build yet.

Traffic Jam targets the **Guition JC4827W543C** with capacitive touch, an ESP32-S3, and speaker feedback. The critical simulation and rendering loops will use hand-written Xtensa LX7 assembly. The project will use Arduino Maker Workshop in VS Code.

- [Development plan](PLAN.md) covers gameplay, visual direction, audio, architecture, and milestones.
- [On-board test plan](docs/testing.md) covers simulated taps, assembly checks, and diagnosing runs with Arduino Maker Workshop MCP serial capture.
