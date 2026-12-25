// PC stand-in for the console GL header: just enough for the renderer to be exercised
// by a small software rasteriser (host/fakegl.cpp).
#pragma once
#include <stdint.h>
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei, EGLint; typedef float GLfloat; typedef unsigned char GLboolean;
typedef void *EGLDisplay, *EGLSurface, *EGLContext, *EGLConfig;
typedef struct { uint32_t uID, uWidth, uHeight, uPadding; } OrbisPglWindow;
typedef struct { uint32_t size, flags; uint8_t processOrder; uint64_t systemSharedMemorySize, videoSharedMemorySize, maxMappedFlexibleMemory;
                 uint32_t dbgPosCmd_0x40, dbgPosCmd_0x44, drawCommandBufferSize, lcueResourceBufferSize, unk_0x5C; } OrbisPglConfig;
#define ORBIS_PGL_FLAGS_USE_COMPOSITE_EXT 1
#define ORBIS_PGL_FLAGS_USE_FLEXIBLE_MEMORY 2
#define EGL_NO_DISPLAY ((EGLDisplay)0)
#define EGL_NO_SURFACE ((EGLSurface)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_DEFAULT_DISPLAY 0
enum { EGL_RED_SIZE = 1, EGL_GREEN_SIZE, EGL_BLUE_SIZE, EGL_ALPHA_SIZE, EGL_DEPTH_SIZE, EGL_STENCIL_SIZE, EGL_SAMPLE_BUFFERS, EGL_SAMPLES,
       EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE, EGL_CONTEXT_CLIENT_VERSION, EGL_RENDER_BUFFER,
       EGL_BACK_BUFFER, EGL_OPENGL_ES_API };
enum { GL_FALSE = 0, GL_TRIANGLES = 4, GL_ONE = 1, GL_ONE_MINUS_SRC_ALPHA = 0x303, GL_BLEND = 0xBE2, GL_TEXTURE_2D = 0xDE1, GL_RGBA = 0x1908,
       GL_UNSIGNED_BYTE = 0x1401, GL_FLOAT = 0x1406, GL_LINEAR = 0x2601, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800,
       GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_CLAMP_TO_EDGE = 0x812F, GL_UNPACK_ALIGNMENT = 0xCF5, GL_TEXTURE0 = 0x84C0,
       GL_COLOR_BUFFER_BIT = 0x4000, GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30, GL_RENDERER = 0x1F01 };
int scePigletSetConfigurationVSH(const OrbisPglConfig *);
EGLDisplay eglGetDisplay(int); int eglInitialize(EGLDisplay, EGLint *, EGLint *); int eglBindAPI(int); int eglSwapInterval(EGLDisplay, int);
int eglChooseConfig(EGLDisplay, const EGLint *, EGLConfig *, int, EGLint *); EGLSurface eglCreateWindowSurface(EGLDisplay, EGLConfig, OrbisPglWindow *, const EGLint *);
EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint *); int eglMakeCurrent(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
int eglGetError(void); int eglSwapBuffers(EGLDisplay, EGLSurface);
GLenum glGetError(void); const unsigned char *glGetString(GLenum); GLuint glCreateShader(GLenum); GLuint glCreateProgram(void);
void glShaderBinary(GLsizei, const GLuint *, GLenum, const void *, GLsizei); void glAttachShader(GLuint, GLuint); void glLinkProgram(GLuint);
GLint glGetUniformLocation(GLuint, const char *); GLint glGetAttribLocation(GLuint, const char *); void glDeleteShader(GLuint);
void glGenTextures(GLsizei, GLuint *); void glBindTexture(GLenum, GLuint); void glPixelStorei(GLenum, GLint);
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *); void glTexParameteri(GLenum, GLenum, GLint);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
void glUniform1f(GLint, GLfloat); void glUniform1i(GLint, GLint); void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat *);
void glDrawArrays(GLenum, GLint, GLsizei); void glViewport(GLint, GLint, GLsizei, GLsizei); void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat);
void glClear(unsigned); void glUseProgram(GLuint); void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
void glEnableVertexAttribArray(GLuint); void glActiveTexture(GLenum); void glEnable(GLenum); void glBlendFunc(GLenum, GLenum);
