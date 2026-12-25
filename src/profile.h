// Fournaise - per-console build profile (one .pkg per model).
#pragma once
#if defined(MODEL_PRO)
#define MODEL_NAME "PRO"
#define MODEL_EXPECT_PRO 1
#define RAM_TARGET_MB 1536
#define GPU_START_LAYERS 96
#elif defined(MODEL_SLIM)
#define MODEL_NAME "SLIM"
#define MODEL_EXPECT_PRO 0
#define RAM_TARGET_MB 1024
#define GPU_START_LAYERS 48
#else
#define MODEL_NAME "FAT"
#define MODEL_EXPECT_PRO 0
#define RAM_TARGET_MB 1024
#define GPU_START_LAYERS 48
#endif
#define APP_VERSION "1.01"
// Default automatic stop threshold. Conservative starting value, meant to be
// calibrated on a known-good console of the same model.
#define DEFAULT_LIMIT_C 85
#define CPU_THREADS 8
