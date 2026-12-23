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
void cue(uint8_t id);       // 1 accepted tap, 2 warning, 3 game over
constexpr uint8_t MaxVolume=10;
void volume(uint8_t level); // 0 mute, 1 soft (default), 10 loudest
#if TJ_TEST
bool audioRangeTest(); // Render into RAM without driving the amplifier.
#endif
}  // namespace Board
