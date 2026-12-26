// Fournaise - lowest layer of the GPU load: runs one batch of src/burn.s on the chip.
#pragma once
#include <stdint.h>
#define GPU_LANES 64u          // results per group
#define GPU_GROUPS 5760u       // fills every execution slot 8 times on a PS4, 4 times on a Pro
#define GPU_SLOTS 2            // batches in flight, so that the chip never waits for us
int  drv_init(void);                                        // 0 when usable; submits nothing
int  drv_submit(int slot, uint32_t loops, uint32_t seed);   // 0 when accepted
int  drv_done(int slot);                                    // 1 once the batch has finished
const uint32_t *drv_results(int slot);                      // GPU_GROUPS * GPU_LANES words
