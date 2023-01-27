#ifndef TEXTURE_HPP
#define TEXTURE_HPP

#include <glad/gl.h>

// Laedt eine unkomprimierte 24/32-Bit-BMP-Datei als sRGB-Textur mit Mipmaps.
// drehen180: Bild um 180 Grad drehen (fuer falsch herum gespeicherte Karten).
GLuint loadBMP_custom(const char* imagepath, bool drehen180 = false);

#endif
