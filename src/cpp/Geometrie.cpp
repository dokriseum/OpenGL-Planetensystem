#include "Geometrie.h"

#include <cmath>
#include <vector>

namespace {
constexpr float PI_F = 3.14159265358979f;
}

void Mesh::zeichne() const {
    glBindVertexArray(vao);
    if (ebo)
        glDrawElements(modus, anzahl, GL_UNSIGNED_INT, nullptr);
    else
        glDrawArrays(modus, 0, anzahl);
}

Mesh erzeugeKugel(int sektoren, int ringe) {
    std::vector<float> daten;      // pos(3) uv(2) normale(3)
    std::vector<unsigned> indizes;
    for (int r = 0; r <= ringe; ++r) {
        float v = static_cast<float>(r) / ringe;          // 0 = Suedpol
        float breite = (v - 0.5f) * PI_F;
        for (int s = 0; s <= sektoren; ++s) {
            float u = static_cast<float>(s) / sektoren;
            float laenge = (u - 0.5f) * 2.0f * PI_F;     // Ostlaenge, 0 in der Bildmitte
            float x = std::cos(breite) * std::cos(laenge);
            float y = std::cos(breite) * std::sin(laenge);
            float z = std::sin(breite);
            daten.insert(daten.end(), {x, y, z, u, v, x, y, z});
        }
    }
    const int zeile = sektoren + 1;
    for (int r = 0; r < ringe; ++r) {
        for (int s = 0; s < sektoren; ++s) {
            unsigned a = r * zeile + s, b = a + 1, c = a + zeile, d = c + 1;
            indizes.insert(indizes.end(), {a, b, d, a, d, c});
        }
    }

    Mesh m;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, daten.size() * sizeof(float), daten.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &m.ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indizes.size() * sizeof(unsigned), indizes.data(), GL_STATIC_DRAW);
    const GLsizei stride = 8 * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(5 * sizeof(float)));
    glBindVertexArray(0);
    m.anzahl = static_cast<GLsizei>(indizes.size());
    return m;
}

Mesh erzeugeRing(int segmente, float innen, float aussen) {
    std::vector<float> daten;
    for (int i = 0; i <= segmente; ++i) {
        float w = 2.0f * PI_F * i / segmente;
        float c = std::cos(w), s = std::sin(w);
        daten.insert(daten.end(), {innen * c, innen * s, 0.0f, aussen * c, aussen * s, 0.0f});
    }
    Mesh m;
    m.modus = GL_TRIANGLE_STRIP;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, daten.size() * sizeof(float), daten.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    m.anzahl = 2 * (segmente + 1);
    return m;
}

Mesh erzeugeQuad() {
    const float daten[] = {-1, -1, 1, -1, -1, 1, 1, 1};
    Mesh m;
    m.modus = GL_TRIANGLE_STRIP;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(daten), daten, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    m.anzahl = 4;
    return m;
}
