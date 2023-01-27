#ifndef SHADER_HPP
#define SHADER_HPP

#include <glad/gl.h>

// Kompiliert und linkt Vertex- und Fragment-Shader. Gibt 0 bei einem Fehler zurueck.
GLuint LoadShaders(const char* vertex_file_path, const char* fragment_file_path);

#endif
