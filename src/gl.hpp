#pragma once
// Platform GL includes.
//
// Linux/macOS: post-1.1 core entry points are exported by the system GL
// (GLVND libGL / OpenGL.framework), so GL_GLEXT_PROTOTYPES + direct linking
// works and nothing else is needed.
//
// Windows: opengl32.dll only exports GL 1.1. Core entry points are declared
// here as function pointers and loaded at runtime by glload.cpp (called from
// main.cpp right after context creation). The pointer declarations are
// Windows-only so Linux/macOS code paths stay exactly as they were.

#if defined(_WIN32)
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
  #define NOMINMAX // windows.h min/max macros break std::min/std::max
  #endif
  #include <windows.h>
  #include <GL/gl.h> // 1.1 only
  #include <stddef.h>
  // Types missing from the Windows 1.1 header:
  typedef ptrdiff_t GLsizeiptr;
  typedef ptrdiff_t GLintptr;
  typedef char GLchar;
#else
  #if defined(__APPLE__)
    // Apple's <OpenGL/gl.h> only declares the legacy API plus APPLE-suffixed
    // VAO functions; the core profile (VAOs, FBOs, shaders) lives in gl3.h.
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
    #include <OpenGL/gl3ext.h>
  #else
    #define GL_GLEXT_PROTOTYPES // must be defined before the includes
    #include <GL/gl.h>
    #include <GL/glext.h>
  #endif
#endif

#ifndef APIENTRY
#define APIENTRY
#endif

// Constants missing from Windows' GL 1.1 header. Guarded per-constant so
// they are no-ops on platforms whose glext.h already defines them.
#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
#endif
#ifndef GL_DYNAMIC_DRAW
#define GL_DYNAMIC_DRAW 0x88E8
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_INFO_LOG_LENGTH
#define GL_INFO_LOG_LENGTH 0x8B84
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_TEXTURE1
#define GL_TEXTURE1 0x84C1
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_LINEAR_MIPMAP_LINEAR
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER 0x8D41
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif

#if defined(_WIN32)
// Core (post-1.1) entry points as loadable pointers; defined in glload.cpp.
// None of these exist in the Windows 1.1 header, so no name clashes.
extern void (APIENTRY *glActiveTexture)(GLenum texture);
extern void (APIENTRY *glGenBuffers)(GLsizei n, GLuint* buffers);
extern void (APIENTRY *glBindBuffer)(GLenum target, GLuint buffer);
extern void (APIENTRY *glBufferData)(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
extern void (APIENTRY *glDeleteBuffers)(GLsizei n, const GLuint* buffers);
extern void (APIENTRY *glGenVertexArrays)(GLsizei n, GLuint* arrays);
extern void (APIENTRY *glBindVertexArray)(GLuint array);
extern void (APIENTRY *glDeleteVertexArrays)(GLsizei n, const GLuint* arrays);
extern void (APIENTRY *glEnableVertexAttribArray)(GLuint index);
extern void (APIENTRY *glVertexAttribPointer)(GLuint index, GLint size, GLenum type,
                                              GLboolean normalized, GLsizei stride, const void* pointer);
extern GLuint (APIENTRY *glCreateShader)(GLenum type);
extern void (APIENTRY *glShaderSource)(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
extern void (APIENTRY *glCompileShader)(GLuint shader);
extern void (APIENTRY *glGetShaderiv)(GLuint shader, GLenum pname, GLint* params);
extern void (APIENTRY *glGetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern void (APIENTRY *glDeleteShader)(GLuint shader);
extern GLuint (APIENTRY *glCreateProgram)(void);
extern void (APIENTRY *glAttachShader)(GLuint program, GLuint shader);
extern void (APIENTRY *glLinkProgram)(GLuint program);
extern void (APIENTRY *glGetProgramiv)(GLuint program, GLenum pname, GLint* params);
extern void (APIENTRY *glGetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern void (APIENTRY *glDeleteProgram)(GLuint program);
extern void (APIENTRY *glUseProgram)(GLuint program);
extern GLint (APIENTRY *glGetUniformLocation)(GLuint program, const GLchar* name);
extern void (APIENTRY *glUniform1i)(GLint location, GLint v0);
extern void (APIENTRY *glUniform1f)(GLint location, GLfloat v0);
extern void (APIENTRY *glUniform2f)(GLint location, GLfloat v0, GLfloat v1);
extern void (APIENTRY *glUniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
extern void (APIENTRY *glUniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
extern void (APIENTRY *glUniform3fv)(GLint location, GLsizei count, const GLfloat* value);
extern void (APIENTRY *glUniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value);
extern void (APIENTRY *glGenerateMipmap)(GLenum target);
extern void (APIENTRY *glGenFramebuffers)(GLsizei n, GLuint* framebuffers);
extern void (APIENTRY *glBindFramebuffer)(GLenum target, GLuint framebuffer);
extern void (APIENTRY *glDeleteFramebuffers)(GLsizei n, const GLuint* framebuffers);
extern void (APIENTRY *glFramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
extern GLenum (APIENTRY *glCheckFramebufferStatus)(GLenum target);
extern void (APIENTRY *glGenRenderbuffers)(GLsizei n, GLuint* renderbuffers);
extern void (APIENTRY *glBindRenderbuffer)(GLenum target, GLuint renderbuffer);
extern void (APIENTRY *glRenderbufferStorage)(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
extern void (APIENTRY *glFramebufferRenderbuffer)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
extern void (APIENTRY *glDeleteRenderbuffers)(GLsizei n, const GLuint* renderbuffers);

// Loads every pointer above through getProc (e.g. SDL_GL_GetProcAddress).
// Returns false and logs if any core function is missing.
bool glLoadFunctions(void* (*getProc)(const char* name));
#endif
