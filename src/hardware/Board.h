#pragma once

#include <stdint.h>

namespace Board {
// Initialize the JC4827W543C. Serial must already be running.
// Display and capacitive touch are required. Audio is optional.
bool begin();

// Return the current contact state, including between GT911 reports.
// Coordinates are valid while down, in landscape screen pixels.
bool touch(int16_t &x, int16_t &y);

// Transfer one native-endian 480 x 272 RGB565 frame before returning.
void present(const uint16_t *pixels);
void presentStrip(int x, int y, int w, const uint16_t *image);

// Call from the game loop. Cues play asynchronously on the I2S output.
// 1 tap, 2 warning, 3 game over, 4 dispatch, 5 success, 6 missed deadline,
// 7 collision / closure, 8 road reopened.
void cue(uint8_t id);
// 0 stop, 1 ambulance, 2 fire, 3 police. Proximity runs from 0 (far) to 255.
// Rain intensity is 0 (dry) to 32 (heavy). Pass zero for both on pause.
void siren(uint8_t kind, uint8_t proximity, uint8_t rain=0);
constexpr uint8_t MaxVolume=10;
void volume(uint8_t level); // 0 mute, 1 soft (default), 10 loudest
#if TJ_TEST
bool audioRangeTest(); // Render into RAM without driving the amplifier.
bool sirenKernelTest();
bool effectsTest();
bool rainTest();
#endif
}  // namespace Board
