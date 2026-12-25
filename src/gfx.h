// Fournaise - display back-ends.
#pragma once
// GPU renderer (Piglet / OpenGL ES 2). Returns 1 on success.
int   gfx_init(void);
void  gfx_upload_canvas(void);          // push g_canvas to the overlay texture
void  gfx_frame(int gpu_load);          // draw one frame; adapts the load when gpu_load=1
float gfx_fps(void);
int   gfx_layers(void);
int   gfx_fault(void);                  // 1 once a GL error has been seen
void  gfx_debug_set_layers(int n);      // PC preview only
// Software fallback (plain video out), used only when the GPU renderer cannot start.
int   swv_init(void);
void  swv_present(void);                // show g_canvas
// Boot log shared by both back-ends.
void  bootlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
