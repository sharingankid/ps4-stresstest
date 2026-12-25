// GPU renderer. Uses the console's own OpenGL ES 2 library (Piglet) together with the
// precompiled textured-quad shader pair that ships with the system, so the only primitive
// available is a flat textured plane. The scene is therefore a stack of large translucent
// planes in perspective; their number is adjusted at run time to keep the GPU saturated.
#include "gfx.h"
#include "canvas.h"
#include "platform.h"
#include "profile.h"
#include <orbis/Pigletv2VSH.h>
#include <orbis/libkernel.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 1920
#define SCREEN_H 1080
#define NUM_SPRITES 4
#ifndef ASSET_DIR
#define ASSET_DIR "/app0/assets"
#endif

struct ShaderEntry { char *name; unsigned char md5[16]; uint64_t len; unsigned char *code; };

static EGLDisplay s_dpy = EGL_NO_DISPLAY;
static EGLSurface s_surf = EGL_NO_SURFACE;
static EGLContext s_ctx = EGL_NO_CONTEXT;
static GLuint s_prog = 0, s_tex_overlay = 0, s_tex[NUM_SPRITES];
static GLint u_mv = -1, u_proj = -1, u_texm = -1, u_samp = -1, u_opacity = -1, a_vertex = -1;
static int s_layers = 10, s_fault = 0, s_frames = 0;
static float s_fps = 0, s_dt_ema = 0.033f;
static uint64_t s_t_prev = 0, s_t_fps = 0;
static int s_fps_count = 0;

// ---- tiny column-major 4x4 matrix helpers
typedef struct { float m[16]; } M4;
static M4 m_ident(void) { M4 r; memset(&r, 0, sizeof(r)); r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
static M4 m_mul(M4 a, M4 b) {
    M4 r;
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[k * 4 + row] * b.m[c * 4 + k];
            r.m[c * 4 + row] = s;
        }
    return r;
}
static M4 m_translate(float x, float y, float z) { M4 r = m_ident(); r.m[12] = x; r.m[13] = y; r.m[14] = z; return r; }
static M4 m_scale(float x, float y, float z) { M4 r = m_ident(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
static M4 m_rot_z(float a) { M4 r = m_ident(); r.m[0] = cosf(a); r.m[1] = sinf(a); r.m[4] = -sinf(a); r.m[5] = cosf(a); return r; }
static M4 m_rot_x(float a) { M4 r = m_ident(); r.m[5] = cosf(a); r.m[6] = sinf(a); r.m[9] = -sinf(a); r.m[10] = cosf(a); return r; }
static M4 m_rot_y(float a) { M4 r = m_ident(); r.m[0] = cosf(a); r.m[2] = -sinf(a); r.m[8] = sinf(a); r.m[10] = cosf(a); return r; }
static M4 m_perspective(float fovy, float aspect, float n, float f) {
    M4 r; memset(&r, 0, sizeof(r));
    float t = 1.0f / tanf(fovy * 0.5f);
    r.m[0] = t / aspect; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f);
    return r;
}
static M4 m_ortho(float l, float r_, float b, float t, float n, float f) {
    M4 r = m_ident();
    r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
    r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
    return r;
}

static int gl_check(const char *what) {
    GLenum e = glGetError();
    if (e) { bootlog("GL error 0x%x at %s", e, what); return 1; }
    return 0;
}

static int load_modules(ShaderEntry **table) {
    char path[256];
    int start = 0;
    const char *word = sceKernelGetFsSandboxRandomWord();
    snprintf(path, sizeof(path), "/%s/common/lib/libScePigletv2VSH.sprx", word ? word : "system");
    int h = (int)sceKernelLoadStartModule(path, 0, 0, 0, 0, &start);
    if (h < 0) { bootlog("Piglet module load failed: 0x%x (%s)", h, path); return 0; }
    snprintf(path, sizeof(path), "/%s/common/lib/libScePrecompiledShaders.sprx", word ? word : "system");
    h = (int)sceKernelLoadStartModule(path, 0, 0, 0, 0, &start);
    if (h < 0) { bootlog("Precompiled shader module load failed: 0x%x (%s)", h, path); return 0; }
    void *sym = 0;
    int rc = sceKernelDlsym(h, "scePrecompiledShaderEntries", &sym);
    if (rc < 0 || !sym) { bootlog("shader table not found: 0x%x", rc); return 0; }
    *table = (ShaderEntry *)sym;
    return 1;
}

static ShaderEntry *find_shader(ShaderEntry *t, const char *name) {
    for (ShaderEntry *e = t; e->name; e++)
        if (strcmp(e->name, name) == 0) return e;
    return 0;
}

static int create_context(void) {
    OrbisPglConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.size = sizeof(cfg);
    cfg.flags = ORBIS_PGL_FLAGS_USE_COMPOSITE_EXT | ORBIS_PGL_FLAGS_USE_FLEXIBLE_MEMORY | 0x60;
    cfg.processOrder = 1;
    cfg.systemSharedMemorySize = 250ull * 1024 * 1024;
    cfg.videoSharedMemorySize = 512ull * 1024 * 1024;
    cfg.maxMappedFlexibleMemory = 170ull * 1024 * 1024;
    cfg.drawCommandBufferSize = 1 * 1024 * 1024;
    cfg.lcueResourceBufferSize = 1 * 1024 * 1024;
    cfg.dbgPosCmd_0x40 = SCREEN_W;
    cfg.dbgPosCmd_0x44 = SCREEN_H;
    cfg.unk_0x5C = 2;
    if (!scePigletSetConfigurationVSH(&cfg)) { bootlog("scePigletSetConfigurationVSH failed"); return 0; }

    const EGLint attribs[] = {EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                              EGL_DEPTH_SIZE, 0, EGL_STENCIL_SIZE, 0, EGL_SAMPLE_BUFFERS, 0, EGL_SAMPLES, 0,
                              EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE};
    const EGLint ctx_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    const EGLint win_attribs[] = {EGL_RENDER_BUFFER, EGL_BACK_BUFFER, EGL_NONE};
    static OrbisPglWindow window;
    memset(&window, 0, sizeof(window));
    window.uWidth = SCREEN_W;
    window.uHeight = SCREEN_H;
    EGLConfig config = 0;
    EGLint n = 0, major = 0, minor = 0;

    s_dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (s_dpy == EGL_NO_DISPLAY) { bootlog("eglGetDisplay failed"); return 0; }
    if (!eglInitialize(s_dpy, &major, &minor)) { bootlog("eglInitialize failed 0x%x", eglGetError()); return 0; }
    if (!eglBindAPI(EGL_OPENGL_ES_API)) { bootlog("eglBindAPI failed 0x%x", eglGetError()); return 0; }
    if (!eglSwapInterval(s_dpy, 0)) bootlog("eglSwapInterval(0) refused 0x%x (continuing)", eglGetError());
    if (!eglChooseConfig(s_dpy, attribs, &config, 1, &n) || n < 1) { bootlog("eglChooseConfig failed 0x%x", eglGetError()); return 0; }
    s_surf = eglCreateWindowSurface(s_dpy, config, &window, win_attribs);
    if (s_surf == EGL_NO_SURFACE) { bootlog("eglCreateWindowSurface failed 0x%x", eglGetError()); return 0; }
    s_ctx = eglCreateContext(s_dpy, config, EGL_NO_CONTEXT, ctx_attribs);
    if (s_ctx == EGL_NO_CONTEXT) { bootlog("eglCreateContext failed 0x%x", eglGetError()); return 0; }
    if (!eglMakeCurrent(s_dpy, s_surf, s_surf, s_ctx)) { bootlog("eglMakeCurrent failed 0x%x", eglGetError()); return 0; }
    bootlog("EGL %d.%d, renderer: %s", major, minor, (const char *)glGetString(GL_RENDERER));
    return 1;
}

static int create_program(ShaderEntry *table) {
    ShaderEntry *v = find_shader(table, "texmap/v_2.vert"), *f = find_shader(table, "texmap/f_2.frag");
    if (!v || !f) {
        bootlog("expected shaders missing (vert=%p frag=%p). Shaders on this system:", (void *)v, (void *)f);
        int n = 0;
        for (ShaderEntry *e = table; e->name && n < 200; e++, n++) bootlog("  %s (%llu bytes)", e->name, (unsigned long long)e->len);
        return 0;
    }
    GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER);
    s_prog = glCreateProgram();
    if (!vs || !fs || !s_prog) { bootlog("shader/program creation failed"); return 0; }
    glShaderBinary(1, &vs, 0, v->code, (GLsizei)v->len);
    if (gl_check("glShaderBinary vert")) return 0;
    glShaderBinary(1, &fs, 0, f->code, (GLsizei)f->len);
    if (gl_check("glShaderBinary frag")) return 0;
    glAttachShader(s_prog, vs);
    glAttachShader(s_prog, fs);
    glLinkProgram(s_prog);
    if (gl_check("glLinkProgram")) return 0;
    u_mv = glGetUniformLocation(s_prog, "u_modelViewMatrix");
    u_proj = glGetUniformLocation(s_prog, "u_projectionMatrix");
    u_texm = glGetUniformLocation(s_prog, "u_textureSpaceMatrix");
    u_samp = glGetUniformLocation(s_prog, "s_sampler");
    u_opacity = glGetUniformLocation(s_prog, "u_opacity");
    a_vertex = glGetAttribLocation(s_prog, "a_vertex");
    if (u_mv < 0 || u_proj < 0 || u_texm < 0 || u_samp < 0 || u_opacity < 0 || a_vertex < 0) {
        bootlog("shader interface mismatch: mv=%d proj=%d tex=%d samp=%d op=%d vtx=%d", u_mv, u_proj, u_texm, u_samp, u_opacity, a_vertex);
        return 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return 1;
}

static GLuint make_texture(int w, int h, const void *pixels) {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return t;
}

// Sprite file: "FSPR", width, height (little-endian uint32), then RGBA8 premultiplied pixels.
static GLuint load_sprite(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { bootlog("sprite missing: %s", path); return 0; }
    uint32_t hdr[3];
    GLuint t = 0;
    if (fread(hdr, 4, 3, f) == 3 && hdr[0] == 0x52505346u && hdr[1] <= 4096 && hdr[2] <= 4096) {
        size_t n = (size_t)hdr[1] * hdr[2] * 4;
        void *px = malloc(n);
        if (px && fread(px, 1, n, f) == n) t = make_texture((int)hdr[1], (int)hdr[2], px);
        free(px);
    }
    fclose(f);
    if (!t) bootlog("sprite unreadable: %s", path);
    return t;
}

int gfx_init(void) {
    ShaderEntry *table = 0;
    if (!load_modules(&table)) return 0;
    if (!create_context()) return 0;
    if (!create_program(table)) return 0;
    for (int i = 0; i < NUM_SPRITES; i++) {
        char p[64];
        snprintf(p, sizeof(p), ASSET_DIR "/sprite%d.bin", i);
        s_tex[i] = load_sprite(p);
        if (!s_tex[i]) return 0;
    }
    s_tex_overlay = make_texture(CANVAS_W, CANVAS_H, g_canvas);
    if (gl_check("textures")) return 0;
    s_t_prev = s_t_fps = plat_time_us();
    bootlog("GPU renderer ready");
    return 1;
}

void gfx_upload_canvas(void) {
    glBindTexture(GL_TEXTURE_2D, s_tex_overlay);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, CANVAS_W, CANVAS_H, GL_RGBA, GL_UNSIGNED_BYTE, g_canvas);
}

// Unit quad as two triangles. Two components per vertex: z=0 and w=1 come from GL defaults,
// and the shader derives the texture coordinate from the same x,y.
static const GLfloat kQuad[] = {0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0};

static void draw_plane(GLuint tex, const M4 *mv, const M4 *proj, float opacity) {
    static const M4 ident = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    glUniform1f(u_opacity, opacity);
    glUniformMatrix4fv(u_mv, 1, GL_FALSE, mv->m);
    glUniformMatrix4fv(u_proj, 1, GL_FALSE, proj->m);
    glUniformMatrix4fv(u_texm, 1, GL_FALSE, ident.m);
    glBindTexture(GL_TEXTURE_2D, tex);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void gfx_frame(int gpu_load) {
    uint64_t now = plat_time_us();
    float dt = (float)(now - s_t_prev) / 1e6f;
    s_t_prev = now;
    if (dt > 0 && dt < 1.0f) s_dt_ema = s_dt_ema * 0.8f + dt * 0.2f;
    s_fps_count++;
    if (now - s_t_fps >= 1000000ull) {
        s_fps = (float)s_fps_count * 1e6f / (float)(now - s_t_fps);
        s_fps_count = 0; s_t_fps = now;
    }
    // Adaptive load: aim for 25 to 33 images per second so the GPU never idles.
    if (gpu_load) {
        if (++s_frames % 8 == 0) {
            int step = s_layers / 16 + 1;
            if (s_dt_ema < 0.030f) s_layers += step;
            else if (s_dt_ema > 0.040f) s_layers -= step;
            if (s_layers < 8) s_layers = 8;
            if (s_layers > 6000) s_layers = 6000;
        }
    } else {
        s_layers = 10;
        s_frames = 0;
    }

    float t = (float)(now % 3600000000ull) / 1e6f;
    M4 proj = m_perspective(1.047f, (float)SCREEN_W / SCREEN_H, 0.1f, 200.0f);
    glViewport(0, 0, SCREEN_W, SCREEN_H);
    glClearColor(0.02f, 0.012f, 0.01f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(s_prog);
    glVertexAttribPointer(a_vertex, 2, GL_FLOAT, GL_FALSE, 0, kQuad);
    glEnableVertexAttribArray(a_vertex);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(u_samp, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);                       // additive: order independent

    // Stack of large planes receding into the screen, each slowly spinning and tilting.
    // Opacity shrinks with the count so the picture stays readable at any load.
    const M4 center = m_translate(-0.5f, -0.5f, 0);
    float opacity = 3.2f / (float)s_layers;
    if (opacity > 0.55f) opacity = 0.55f;
    for (int i = 0; i < s_layers; i++) {
        float k = (float)i / (float)s_layers;
        float z = -1.6f - 10.0f * k;
        float size = 2.6f * -z;                         // always wider than the view
        float spin = t * (0.15f + 0.5f * k) * ((i & 1) ? 1.0f : -1.0f) + (float)i * 0.61f;
        M4 mv = m_mul(m_translate(0.25f * sinf(t * 0.4f + i), 0.2f * cosf(t * 0.3f + i * 0.7f), z),
                m_mul(m_rot_x(0.35f * sinf(t * 0.21f + i * 0.13f)),
                m_mul(m_rot_y(0.35f * cosf(t * 0.17f + i * 0.29f)),
                m_mul(m_rot_z(spin), m_mul(m_scale(size, size, 1), center)))));
        draw_plane(s_tex[i % 3], &mv, &proj, opacity);
    }
    // Centre piece: the pre-rendered core, pulsing.
    {
        float s = 1.5f + 0.08f * sinf(t * 2.2f);
        M4 mv = m_mul(m_translate(0.9f, 0.55f, -3.0f), m_mul(m_rot_z(t * 0.25f), m_mul(m_scale(s, s, 1), center)));
        draw_plane(s_tex[3], &mv, &proj, 1.0f);
    }
    // Interface overlay, y pointing down so canvas row 0 lands at the top of the screen.
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    {
        M4 ortho = m_ortho(0, 1, 1, 0, -1, 1), id = m_ident();
        draw_plane(s_tex_overlay, &id, &ortho, 1.0f);
    }
    if (!s_fault && gl_check("frame")) s_fault = 1;
    if (!eglSwapBuffers(s_dpy, s_surf) && !s_fault) { bootlog("eglSwapBuffers failed 0x%x", eglGetError()); s_fault = 1; }
    if (!gpu_load) plat_sleep_us(20000);               // idle screens: do not heat the console
}

float gfx_fps(void) { return s_fps; }
int gfx_layers(void) { return s_layers; }
void gfx_debug_set_layers(int n) { s_layers = n; }   // PC preview only
int gfx_fault(void) { return s_fault; }
