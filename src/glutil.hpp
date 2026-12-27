#pragma once
#include "gl.hpp"
#include <string>

GLuint glCompileShader(GLenum type, const char* src, std::string& err);
GLuint glMakeProgram(const char* vsSrc, const char* fsSrc, std::string& err);
