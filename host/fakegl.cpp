// Software stand-in for the console's GL: rasterises the textured planes exactly as the
// documented shader would (position = P * MV * (x,y,0,1), uv = T * (x,y,0,1), colour =
// texel * opacity) so the real renderer code can be looked at on a PC.
#include <orbis/Pigletv2VSH.h>
#include <orbis/libkernel.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <vector>
#define FW 960
#define FH 540
struct Tex { int w = 0, h = 0; std::vector<uint8_t> px; };
static std::map<GLuint, Tex> g_tex; static GLuint g_next = 1, g_bound = 0;
static float g_fb[FW * FH * 3], g_mv[16], g_proj[16], g_texm[16], g_op = 1, g_clear[3];
static GLenum g_sf = GL_ONE, g_df = GL_ONE; static const float *g_vtx = 0; static int g_comp = 2, g_frame = 0;
struct SE { char *name; unsigned char md5[16]; uint64_t len; unsigned char *code; };
static unsigned char g_blob[4];
static SE g_shaders[] = {{(char *)"texmap/v_2.vert", {0}, 4, g_blob}, {(char *)"texmap/f_2.frag", {0}, 4, g_blob}, {0, {0}, 0, 0}};
const char *sceKernelGetFsSandboxRandomWord(void) { return "host"; }
uint32_t sceKernelLoadStartModule(const char *, size_t, const void *, uint32_t, void *, void *) { return 7; }
int sceKernelDlsym(int, const char *, void **out) { *out = g_shaders; return 0; }
int scePigletSetConfigurationVSH(const OrbisPglConfig *) { return 1; }
EGLDisplay eglGetDisplay(int) { return (EGLDisplay)1; } int eglInitialize(EGLDisplay, EGLint *a, EGLint *b) { *a = 1; *b = 4; return 1; }
int eglBindAPI(int) { return 1; } int eglSwapInterval(EGLDisplay, int) { return 1; }
int eglChooseConfig(EGLDisplay, const EGLint *, EGLConfig *c, int, EGLint *n) { *c = (EGLConfig)1; *n = 1; return 1; }
EGLSurface eglCreateWindowSurface(EGLDisplay, EGLConfig, OrbisPglWindow *, const EGLint *) { return (EGLSurface)1; }
EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint *) { return (EGLContext)1; }
int eglMakeCurrent(EGLDisplay, EGLSurface, EGLSurface, EGLContext) { return 1; } int eglGetError(void) { return 0; }
GLenum glGetError(void) { return 0; } const unsigned char *glGetString(GLenum) { return (const unsigned char *)"PC software rasteriser"; }
GLuint glCreateShader(GLenum) { return 1; } GLuint glCreateProgram(void) { return 1; }
void glShaderBinary(GLsizei, const GLuint *, GLenum, const void *, GLsizei) {} void glAttachShader(GLuint, GLuint) {} void glLinkProgram(GLuint) {}
GLint glGetUniformLocation(GLuint, const char *n) { return !strcmp(n, "u_modelViewMatrix") ? 0 : !strcmp(n, "u_projectionMatrix") ? 1 : !strcmp(n, "u_textureSpaceMatrix") ? 2 : !strcmp(n, "s_sampler") ? 3 : !strcmp(n, "u_opacity") ? 4 : -1; }
GLint glGetAttribLocation(GLuint, const char *) { return 0; } void glDeleteShader(GLuint) {}
void glGenTextures(GLsizei, GLuint *t) { *t = g_next++; } void glBindTexture(GLenum, GLuint t) { g_bound = t; } void glPixelStorei(GLenum, GLint) {}
void glTexImage2D(GLenum, GLint, GLint, GLsizei w, GLsizei h, GLint, GLenum, GLenum, const void *p) { Tex &t = g_tex[g_bound]; t.w = w; t.h = h; t.px.assign((const uint8_t *)p, (const uint8_t *)p + (size_t)w * h * 4); }
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei w, GLsizei h, GLenum, GLenum, const void *p) { Tex &t = g_tex[g_bound]; memcpy(t.px.data(), p, (size_t)w * h * 4); }
void glTexParameteri(GLenum, GLenum, GLint) {}
void glUniform1f(GLint, GLfloat v) { g_op = v; } void glUniform1i(GLint, GLint) {}
void glUniformMatrix4fv(GLint l, GLsizei, GLboolean, const GLfloat *m) { memcpy(l == 0 ? g_mv : l == 1 ? g_proj : g_texm, m, 64); }
void glViewport(GLint, GLint, GLsizei, GLsizei) {} void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat) { g_clear[0] = r; g_clear[1] = g; g_clear[2] = b; }
void glClear(unsigned) { for (int i = 0; i < FW * FH; i++) memcpy(&g_fb[i * 3], g_clear, 12); }
void glUseProgram(GLuint) {} void glVertexAttribPointer(GLuint, GLint n, GLenum, GLboolean, GLsizei, const void *p) { g_vtx = (const float *)p; g_comp = n; }
void glEnableVertexAttribArray(GLuint) {} void glActiveTexture(GLenum) {} void glEnable(GLenum) {} void glBlendFunc(GLenum s, GLenum d) { g_sf = s; g_df = d; }
static void xf(const float *m, const float *v, float *o) { for (int r = 0; r < 4; r++) o[r] = m[r] * v[0] + m[4 + r] * v[1] + m[8 + r] * v[2] + m[12 + r] * v[3]; }
void glDrawArrays(GLenum, GLint, GLsizei count) {
    const Tex &t = g_tex[g_bound];
    for (int tri = 0; tri < count / 3; tri++) {
        float sx[3], sy[3], iw[3], uw[3], vw[3];
        for (int k = 0; k < 3; k++) {
            const float *p = g_vtx + (tri * 3 + k) * g_comp;
            float v[4] = {p[0], p[1], 0, 1}, e[4], c[4], uv[4];
            xf(g_mv, v, e); xf(g_proj, e, c); xf(g_texm, v, uv);
            if (c[3] <= 0) { fprintf(stderr, "vertex behind the camera\n"); exit(2); }
            sx[k] = (c[0] / c[3] * 0.5f + 0.5f) * FW; sy[k] = (1 - (c[1] / c[3] * 0.5f + 0.5f)) * FH;   // GL y up -> image y down
            iw[k] = 1 / c[3]; uw[k] = uv[0] / c[3]; vw[k] = uv[1] / c[3];
        }
        float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
        if (fabsf(area) < 1e-6f) continue;
        int x0 = (int)fmaxf(0, floorf(fminf(sx[0], fminf(sx[1], sx[2])))), x1 = (int)fminf(FW - 1, ceilf(fmaxf(sx[0], fmaxf(sx[1], sx[2]))));
        int y0 = (int)fmaxf(0, floorf(fminf(sy[0], fminf(sy[1], sy[2])))), y1 = (int)fminf(FH - 1, ceilf(fmaxf(sy[0], fmaxf(sy[1], sy[2]))));
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                float px = x + 0.5f, py = y + 0.5f;
                float b0 = ((sx[1] - px) * (sy[2] - py) - (sx[2] - px) * (sy[1] - py)) / area;
                float b1 = ((sx[2] - px) * (sy[0] - py) - (sx[0] - px) * (sy[2] - py)) / area;
                float b2 = 1 - b0 - b1;
                if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                float w = b0 * iw[0] + b1 * iw[1] + b2 * iw[2];
                float u = (b0 * uw[0] + b1 * uw[1] + b2 * uw[2]) / w, v = (b0 * vw[0] + b1 * vw[1] + b2 * vw[2]) / w;
                int tx = (int)(fminf(fmaxf(u, 0), 0.9999f) * t.w), ty = (int)(fminf(fmaxf(v, 0), 0.9999f) * t.h);
                const uint8_t *s = &t.px[((size_t)ty * t.w + tx) * 4];
                float a = s[3] / 255.0f * g_op, *d = &g_fb[(y * FW + x) * 3];
                for (int k = 0; k < 3; k++) {
                    float src = s[k] / 255.0f * g_op;
                    d[k] = g_df == GL_ONE ? d[k] + src : src + d[k] * (1 - a);
                }
            }
    }
}
int eglSwapBuffers(EGLDisplay, EGLSurface) {
    char name[64]; snprintf(name, sizeof(name), "build/frame_%d.ppm", g_frame++);
    FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", FW, FH);
    for (int i = 0; i < FW * FH * 3; i++) fputc((int)(fminf(g_fb[i], 1) * 255), f);
    fclose(f); return 1;
}
