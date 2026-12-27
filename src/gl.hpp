#pragma once
// Core OpenGL prototypes without an external loader.
// GLVND (libGL) exports all core entry points, so defining
// GL_GLEXT_PROTOTYPES and linking -lGL is enough. No GLEW/GLAD needed.
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
