#ifndef GEOMETRIE_H
#define GEOMETRIE_H

#include <glad/gl.h>

struct Mesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei anzahl = 0;   // Indizes bzw. Eckpunkte
    GLenum modus = GL_TRIANGLES;
    void zeichne() const;
};

// Einheitskugel, Nordpol in +z, Nullmeridian in +x.
// Attribute: 0 = Position, 1 = UV (u = 0.5 am Nullmeridian), 2 = Normale.
Mesh erzeugeKugel(int sektoren, int ringe);

// Kreisring in der xy-Ebene zwischen innen und aussen (Attribut 0 = Position).
Mesh erzeugeRing(int segmente, float innen, float aussen);

// Quadrat von (-1,-1) bis (1,1), Attribut 0 = Position (xy).
Mesh erzeugeQuad();

#endif
