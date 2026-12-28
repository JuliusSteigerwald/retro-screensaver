#pragma once
#include "gl.hpp"
#include <string>

// Our own shader helpers — deliberately NOT prefixed with "gl": on Windows
// the core GL entry points are variables (see gl.hpp), and a function with
// the same name would be a redefinition error there (on Linux it merely
// overloaded the GL prototype, which is why this went unnoticed).
GLuint compileShader(GLenum type, const char* src, std::string& err);
GLuint makeProgram(const char* vsSrc, const char* fsSrc, std::string& err);
