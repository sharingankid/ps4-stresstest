// Fournaise - GPU load with result checking.
#pragma once
#include <stdint.h>
typedef enum { GPU_OFF, GPU_STARTING, GPU_RUNNING, GPU_NOT_STARTED, GPU_HUNG } GpuState;
int      gpu_init(void);            // 1 if the graphics driver can be used
int      gpu_available(void);
void     gpu_start(void);
void     gpu_stop(void);            // the counters below stay readable
GpuState gpu_state(void);
double   gpu_gflops(void);          // over the last second
double   gpu_gflops_average(void);
uint64_t gpu_batches(void);         // batches finished and checked
uint64_t gpu_errors(void);          // wrong results
// What the 64 lanes of any group must produce, computed by the processor.
void     gpu_reference(uint32_t loops, uint32_t seed, uint32_t out[64]);
