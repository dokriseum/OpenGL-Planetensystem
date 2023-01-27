#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <glad/gl.h>

#include "shader.hpp"

namespace {

bool leseDatei(const char* pfad, std::string& inhalt) {
    std::ifstream datei(pfad);
    if (!datei) return false;
    std::stringstream ss;
    ss << datei.rdbuf();
    inhalt = ss.str();
    return true;
}

GLuint kompiliere(GLenum typ, const char* pfad) {
    std::string quelltext;
    if (!leseDatei(pfad, quelltext)) {
        std::fprintf(stderr, "Shader %s kann nicht geoeffnet werden.\n", pfad);
        return 0;
    }
    GLuint id = glCreateShader(typ);
    const char* q = quelltext.c_str();
    glShaderSource(id, 1, &q, nullptr);
    glCompileShader(id);
    GLint ok = GL_FALSE, laenge = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    glGetShaderiv(id, GL_INFO_LOG_LENGTH, &laenge);
    if (!ok) {
        std::vector<char> log(laenge + 1);
        glGetShaderInfoLog(id, laenge, nullptr, log.data());
        std::fprintf(stderr, "Fehler in %s:\n%s\n", pfad, log.data());
        glDeleteShader(id);
        return 0;
    }
    return id;
}

} // namespace

GLuint LoadShaders(const char* vertexPfad, const char* fragmentPfad) {
    GLuint vs = kompiliere(GL_VERTEX_SHADER, vertexPfad);
    GLuint fs = kompiliere(GL_FRAGMENT_SHADER, fragmentPfad);
    if (!vs || !fs) return 0;

    GLuint programm = glCreateProgram();
    glAttachShader(programm, vs);
    glAttachShader(programm, fs);
    glLinkProgram(programm);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE, laenge = 0;
    glGetProgramiv(programm, GL_LINK_STATUS, &ok);
    glGetProgramiv(programm, GL_INFO_LOG_LENGTH, &laenge);
    if (!ok) {
        std::vector<char> log(laenge + 1);
        glGetProgramInfoLog(programm, laenge, nullptr, log.data());
        std::fprintf(stderr, "Fehler beim Linken (%s, %s):\n%s\n", vertexPfad, fragmentPfad, log.data());
        glDeleteProgram(programm);
        return 0;
    }
    return programm;
}
