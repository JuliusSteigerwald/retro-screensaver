#include "glutil.hpp"
#include <vector>

GLuint glCompileShader(GLenum type, const char* src, std::string& err) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint len = 0;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 0 ? (size_t)len : 1);
        glGetShaderInfoLog(s, len, nullptr, log.data());
        err = "shader compile error: ";
        err += log.data();
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint glMakeProgram(const char* vsSrc, const char* fsSrc, std::string& err) {
    GLuint vs = glCompileShader(GL_VERTEX_SHADER, vsSrc, err);
    if (!vs) return 0;
    GLuint fs = glCompileShader(GL_FRAGMENT_SHADER, fsSrc, err);
    if (!fs) {
        glDeleteShader(vs);
        return 0;
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint len = 0;
        glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len > 0 ? (size_t)len : 1);
        glGetProgramInfoLog(p, len, nullptr, log.data());
        err = "program link error: ";
        err += log.data();
        glDeleteProgram(p);
        return 0;
    }
    return p;
}
