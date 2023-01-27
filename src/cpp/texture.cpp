#include <cstdint>
#include <cstdio>
#include <fstream>
#include <utility>
#include <vector>

#include <glad/gl.h>

#include "texture.hpp"

namespace {
uint32_t lese32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
uint16_t lese16(const unsigned char* p) { return uint16_t(p[0] | (p[1] << 8)); }
}

// Liest unkomprimierte 24- und 32-Bit-BMP-Dateien (BITMAPINFOHEADER und neuer).
// Zeilen sind in BMP-Dateien auf 4 Byte aufgefuellt; das beruecksichtigt der Loader,
// der alte Tutorial-Loader hat das nicht getan.
// Die Farben werden als sRGB hochgeladen, damit die Beleuchtung im Shader linear rechnet.
GLuint loadBMP_custom(const char* pfad, bool drehen180) {
    std::ifstream datei(pfad, std::ios::binary);
    if (!datei) {
        std::fprintf(stderr, "Textur %s kann nicht geoeffnet werden.\n", pfad);
        return 0;
    }
    std::vector<unsigned char> inhalt((std::istreambuf_iterator<char>(datei)), std::istreambuf_iterator<char>());
    if (inhalt.size() < 54 || inhalt[0] != 'B' || inhalt[1] != 'M') {
        std::fprintf(stderr, "%s ist keine BMP-Datei.\n", pfad);
        return 0;
    }
    const uint32_t datenStart = lese32(&inhalt[10]);
    const int32_t breite = static_cast<int32_t>(lese32(&inhalt[18]));
    const int32_t hoeheRoh = static_cast<int32_t>(lese32(&inhalt[22]));
    const uint16_t bits = lese16(&inhalt[28]);
    const uint32_t kompression = lese32(&inhalt[30]);
    if ((bits != 24 && bits != 32) || (kompression != 0 && kompression != 3) || breite <= 0 || hoeheRoh == 0) {
        std::fprintf(stderr, "%s: nur unkomprimierte 24/32-Bit-BMPs werden unterstuetzt.\n", pfad);
        return 0;
    }
    const bool vonOben = hoeheRoh < 0;
    const int hoehe = vonOben ? -hoeheRoh : hoeheRoh;
    const int bytesProPixel = bits / 8;
    const size_t zeilenLaenge = ((size_t(breite) * bits + 31) / 32) * 4;
    if (datenStart + zeilenLaenge * hoehe > inhalt.size()) {
        std::fprintf(stderr, "%s ist unvollstaendig.\n", pfad);
        return 0;
    }

    // In dicht gepacktes RGB umkopieren, erste Zeile = unten (OpenGL-Konvention, v = 0 unten)
    std::vector<unsigned char> rgb(size_t(breite) * hoehe * 3);
    for (int y = 0; y < hoehe; ++y) {
        int quelleZeile = vonOben ? (hoehe - 1 - y) : y;
        const unsigned char* q = &inhalt[datenStart + zeilenLaenge * quelleZeile];
        unsigned char* z = &rgb[size_t(y) * breite * 3];
        for (int x = 0; x < breite; ++x) {
            z[3 * x + 0] = q[bytesProPixel * x + 2];
            z[3 * x + 1] = q[bytesProPixel * x + 1];
            z[3 * x + 2] = q[bytesProPixel * x + 0];
        }
    }
    if (drehen180) {
        // Pixelreihenfolge umkehren = Drehung um 180 Grad
        for (size_t a = 0, b = size_t(breite) * hoehe - 1; a < b; ++a, --b)
            for (int k = 0; k < 3; ++k) std::swap(rgb[3 * a + k], rgb[3 * b + k]);
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, breite, hoehe, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    std::printf("Textur geladen: %s (%d x %d)\n", pfad, breite, hoehe);
    return id;
}
