#pragma once

#include <stdint.h>

namespace Board {
// Initialize the selected JC4827W543 variant with Serial already running.
// Display and touch are required. Audio is optional.
bool begin();

// Return the current contact state, including between controller polls.
// Coordinates are valid while down, in landscape screen pixels.
bool touch(int16_t &x, int16_t &y);

// Copy marked tiles to the LCD task. Null rows request a full synchronous
// frame. Return the time spent on completed LCD transfers in microseconds.
uint32_t present(const uint16_t* pixels,const uint32_t* rows);

// Call from the game loop. Cues play asynchronously on the I2S output.
// 1 tap, 2 warning, 3 game over, 4 dispatch, 5 success, 6 missed deadline,
// 7 collision / closure, 8 road reopened.
void cue(uint8_t id);
void intro(bool playing); // One pass per start. Stop fades in one audio block.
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
