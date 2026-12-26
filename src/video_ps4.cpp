// Screen output: the interface is drawn by the processor and handed to the video output.
// It does not depend on the graphics chip, so it keeps working whatever happens to the load.
#include "video.h"
#include "canvas.h"
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include <stdint.h>

#define FB_W 1920
#define FB_H 1080

static int s_video = -1, s_active = 0;
static int64_t s_frame = 0;
static uint32_t *s_fb[2];
static OrbisKernelEqueue s_queue;

int video_init(void) {
    s_video = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, 0);
    if (s_video < 0) { bootlog("screen: open failed 0x%x", s_video); return 0; }
    if (sceKernelCreateEqueue(&s_queue, "fournaise flip") < 0) { bootlog("screen: queue failed"); s_video = -1; return 0; }
    sceVideoOutAddFlipEvent(s_queue, s_video, 0);
    const size_t fb_size = (size_t)FB_W * FB_H * 4, align = 2 * 1024 * 1024;
    const size_t total = (fb_size * 2 + align - 1) / align * align;
    off_t off = 0;
    void *mem = 0;
    int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), total, align, 3, &off);
    if (rc == 0) rc = sceKernelMapDirectMemory(&mem, total, 0x33, 0, off, align);
    if (rc) { bootlog("screen: no memory 0x%x", rc); s_video = -1; return 0; }
    s_fb[0] = (uint32_t *)mem;
    s_fb[1] = (uint32_t *)((char *)mem + fb_size);
    OrbisVideoOutBufferAttribute attr;
    sceVideoOutSetBufferAttribute(&attr, 0x80000000, 1, 0, FB_W, FB_H, FB_W);
    rc = sceVideoOutRegisterBuffers(s_video, 0, (void **)s_fb, 2, &attr);
    if (rc < 0) { bootlog("screen: buffers refused 0x%x", rc); s_video = -1; return 0; }
    sceVideoOutSetFlipRate(s_video, 0);
    bootlog("screen: ready");
    return 1;
}

void video_present(void) {
    if (s_video < 0) return;
    uint32_t *dst = s_fb[s_active];
    // 1280x720 canvas enlarged by 1.5 over a dark background; the buffer is 0xAARRGGBB.
    for (int y = 0; y < FB_H; y++) {
        const uint8_t *row = &g_canvas[(y * 2 / 3) * CANVAS_W * 4];
        uint32_t *out = dst + (size_t)y * FB_W;
        for (int x = 0; x < FB_W; x++) {
            const uint8_t *p = row + (x * 2 / 3) * 4;
            unsigned ia = 255 - p[3];
            unsigned r = p[0] + 28 * ia / 255, g = p[1] + 14 * ia / 255, b = p[2] + 10 * ia / 255;
            out[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
    sceVideoOutSubmitFlip(s_video, s_active, ORBIS_VIDEO_OUT_FLIP_VSYNC, ++s_frame);
    OrbisKernelEvent evt;
    int count = 0;
    OrbisKernelUseconds timeout = 200000;
    sceKernelWaitEqueue(s_queue, &evt, 1, &count, &timeout);
    s_active ^= 1;
}
