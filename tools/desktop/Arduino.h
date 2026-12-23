#pragma once
// Only the small subset of Arduino used by Renderer.cpp on the desktop.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
template<typename T> T min(T x,T y) { return x<y?x:y; }
template<typename T> T max(T x,T y) { return x>y?x:y; }
