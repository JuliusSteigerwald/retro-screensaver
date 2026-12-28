// Windows-only runtime loader for core (post-1.1) OpenGL entry points.
// opengl32.dll exports just GL 1.1; everything newer must be fetched with
// wglGetProcAddress (here: through SDL_GL_GetProcAddress, passed in by
// main.cpp). On other platforms this file compiles to nothing — their system
// GL exports the core functions directly (see gl.hpp).
#include "gl.hpp"

#if defined(_WIN32)
#include <cstdio>
#include <cstring>

void (APIENTRY *glActiveTexture)(GLenum) = nullptr;
void (APIENTRY *glGenBuffers)(GLsizei, GLuint*) = nullptr;
void (APIENTRY *glBindBuffer)(GLenum, GLuint) = nullptr;
void (APIENTRY *glBufferData)(GLenum, GLsizeiptr, const void*, GLenum) = nullptr;
void (APIENTRY *glDeleteBuffers)(GLsizei, const GLuint*) = nullptr;
void (APIENTRY *glGenVertexArrays)(GLsizei, GLuint*) = nullptr;
void (APIENTRY *glBindVertexArray)(GLuint) = nullptr;
void (APIENTRY *glDeleteVertexArrays)(GLsizei, const GLuint*) = nullptr;
void (APIENTRY *glEnableVertexAttribArray)(GLuint) = nullptr;
void (APIENTRY *glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) = nullptr;
GLuint (APIENTRY *glCreateShader)(GLenum) = nullptr;
void (APIENTRY *glShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*) = nullptr;
void (APIENTRY *glCompileShader)(GLuint) = nullptr;
void (APIENTRY *glGetShaderiv)(GLuint, GLenum, GLint*) = nullptr;
void (APIENTRY *glGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
void (APIENTRY *glDeleteShader)(GLuint) = nullptr;
GLuint (APIENTRY *glCreateProgram)(void) = nullptr;
void (APIENTRY *glAttachShader)(GLuint, GLuint) = nullptr;
void (APIENTRY *glLinkProgram)(GLuint) = nullptr;
void (APIENTRY *glGetProgramiv)(GLuint, GLenum, GLint*) = nullptr;
void (APIENTRY *glGetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
void (APIENTRY *glDeleteProgram)(GLuint) = nullptr;
void (APIENTRY *glUseProgram)(GLuint) = nullptr;
GLint (APIENTRY *glGetUniformLocation)(GLuint, const GLchar*) = nullptr;
void (APIENTRY *glUniform1i)(GLint, GLint) = nullptr;
void (APIENTRY *glUniform1f)(GLint, GLfloat) = nullptr;
void (APIENTRY *glUniform2f)(GLint, GLfloat, GLfloat) = nullptr;
void (APIENTRY *glUniform3f)(GLint, GLfloat, GLfloat, GLfloat) = nullptr;
void (APIENTRY *glUniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
void (APIENTRY *glUniform3fv)(GLint, GLsizei, const GLfloat*) = nullptr;
void (APIENTRY *glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*) = nullptr;
void (APIENTRY *glGenerateMipmap)(GLenum) = nullptr;
void (APIENTRY *glGenFramebuffers)(GLsizei, GLuint*) = nullptr;
void (APIENTRY *glBindFramebuffer)(GLenum, GLuint) = nullptr;
void (APIENTRY *glDeleteFramebuffers)(GLsizei, const GLuint*) = nullptr;
void (APIENTRY *glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint) = nullptr;
GLenum (APIENTRY *glCheckFramebufferStatus)(GLenum) = nullptr;
void (APIENTRY *glGenRenderbuffers)(GLsizei, GLuint*) = nullptr;
void (APIENTRY *glBindRenderbuffer)(GLenum, GLuint) = nullptr;
void (APIENTRY *glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei) = nullptr;
void (APIENTRY *glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint) = nullptr;
void (APIENTRY *glDeleteRenderbuffers)(GLsizei, const GLuint*) = nullptr;

template <typename T>
static bool loadOne(T& fn, void* (*getProc)(const char*), const char* name) {
    void* p = getProc(name);
    if (!p) {
        fprintf(stderr, "[glload] missing core function: %s\n", name);
        return false;
    }
    static_assert(sizeof(fn) == sizeof(p), "function pointer size mismatch");
    memcpy(&fn, &p, sizeof(p));
    return true;
}

bool glLoadFunctions(void* (*getProc)(const char*)) {
    bool ok = true;
    ok &= loadOne(glActiveTexture, getProc, "glActiveTexture");
    ok &= loadOne(glGenBuffers, getProc, "glGenBuffers");
    ok &= loadOne(glBindBuffer, getProc, "glBindBuffer");
    ok &= loadOne(glBufferData, getProc, "glBufferData");
    ok &= loadOne(glDeleteBuffers, getProc, "glDeleteBuffers");
    ok &= loadOne(glGenVertexArrays, getProc, "glGenVertexArrays");
    ok &= loadOne(glBindVertexArray, getProc, "glBindVertexArray");
    ok &= loadOne(glDeleteVertexArrays, getProc, "glDeleteVertexArrays");
    ok &= loadOne(glEnableVertexAttribArray, getProc, "glEnableVertexAttribArray");
    ok &= loadOne(glVertexAttribPointer, getProc, "glVertexAttribPointer");
    ok &= loadOne(glCreateShader, getProc, "glCreateShader");
    ok &= loadOne(glShaderSource, getProc, "glShaderSource");
    ok &= loadOne(glCompileShader, getProc, "glCompileShader");
    ok &= loadOne(glGetShaderiv, getProc, "glGetShaderiv");
    ok &= loadOne(glGetShaderInfoLog, getProc, "glGetShaderInfoLog");
    ok &= loadOne(glDeleteShader, getProc, "glDeleteShader");
    ok &= loadOne(glCreateProgram, getProc, "glCreateProgram");
    ok &= loadOne(glAttachShader, getProc, "glAttachShader");
    ok &= loadOne(glLinkProgram, getProc, "glLinkProgram");
    ok &= loadOne(glGetProgramiv, getProc, "glGetProgramiv");
    ok &= loadOne(glGetProgramInfoLog, getProc, "glGetProgramInfoLog");
    ok &= loadOne(glDeleteProgram, getProc, "glDeleteProgram");
    ok &= loadOne(glUseProgram, getProc, "glUseProgram");
    ok &= loadOne(glGetUniformLocation, getProc, "glGetUniformLocation");
    ok &= loadOne(glUniform1i, getProc, "glUniform1i");
    ok &= loadOne(glUniform1f, getProc, "glUniform1f");
    ok &= loadOne(glUniform2f, getProc, "glUniform2f");
    ok &= loadOne(glUniform3f, getProc, "glUniform3f");
    ok &= loadOne(glUniform4f, getProc, "glUniform4f");
    ok &= loadOne(glUniform3fv, getProc, "glUniform3fv");
    ok &= loadOne(glUniformMatrix4fv, getProc, "glUniformMatrix4fv");
    ok &= loadOne(glGenerateMipmap, getProc, "glGenerateMipmap");
    ok &= loadOne(glGenFramebuffers, getProc, "glGenFramebuffers");
    ok &= loadOne(glBindFramebuffer, getProc, "glBindFramebuffer");
    ok &= loadOne(glDeleteFramebuffers, getProc, "glDeleteFramebuffers");
    ok &= loadOne(glFramebufferTexture2D, getProc, "glFramebufferTexture2D");
    ok &= loadOne(glCheckFramebufferStatus, getProc, "glCheckFramebufferStatus");
    ok &= loadOne(glGenRenderbuffers, getProc, "glGenRenderbuffers");
    ok &= loadOne(glBindRenderbuffer, getProc, "glBindRenderbuffer");
    ok &= loadOne(glRenderbufferStorage, getProc, "glRenderbufferStorage");
    ok &= loadOne(glFramebufferRenderbuffer, getProc, "glFramebufferRenderbuffer");
    ok &= loadOne(glDeleteRenderbuffers, getProc, "glDeleteRenderbuffers");
    return ok;
}
#endif
