// Fournaise - per-console build profile (one .pkg per model).
#pragma once
#if defined(MODEL_PRO)
#define MODEL_NAME "PRO"
#define MODEL_LABEL "Pro"
#define MODEL_EXPECT_PRO 1
#elif defined(MODEL_SLIM)
#define MODEL_NAME "SLIM"
#define MODEL_LABEL "Slim"
#define MODEL_EXPECT_PRO 0
#else
#define MODEL_NAME "FAT"
#define MODEL_LABEL "fat"
#define MODEL_EXPECT_PRO 0
#endif
#define APP_VERSION "1.05"
// Default automatic stop threshold. Conservative starting value, meant to be
// calibrated on a known-good console of the same model.
#define DEFAULT_LIMIT_C 85
// Memory test: as much as a game can get, up to this size.
#ifndef RAM_TARGET_MB
#define RAM_TARGET_MB 4096
#endif
#ifndef APP_MINUTE_US
#define APP_MINUTE_US 60000000ull      // shortened by the PC tests
#endif
