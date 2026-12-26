// Screen output: the interface is drawn by the processor and handed to the video output.
// It does not depend on the graphics chip, so it keeps working whatever happens to the load.
#include "video.h"
#include "canvas.h"
#include <emmintrin.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include <stdint.h>

#define FB_W CANVAS_W
#define FB_H CANVAS_H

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
    // The canvas has the layout of the buffer, whose memory is slow except for long straight writes.
    __m128i *to = (__m128i *)s_fb[s_active];
    const __m128i *from = (const __m128i *)g_canvas;
    for (size_t i = 0; i < (size_t)FB_W * FB_H / 4; i++) _mm_stream_si128(to + i, _mm_load_si128(from + i));
    _mm_sfence();
    sceVideoOutSubmitFlip(s_video, s_active, ORBIS_VIDEO_OUT_FLIP_VSYNC, ++s_frame);
    OrbisKernelEvent evt;
    int count = 0;
    OrbisKernelUseconds timeout = 200000;
    sceKernelWaitEqueue(s_queue, &evt, 1, &count, &timeout);
    s_active ^= 1;
}
