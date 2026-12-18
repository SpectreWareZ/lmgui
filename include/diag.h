#pragma once
// Standalone overlay build: the in-game worker's wwh_log shim.
#include <android/log.h>
#define wwh_log(...) __android_log_print(ANDROID_LOG_INFO, "LMGUI", __VA_ARGS__)
