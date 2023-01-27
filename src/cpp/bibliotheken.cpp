// Implementierungen der header-only-Bibliotheken aus lib/glfw/deps:
// glad (OpenGL-Loader) und stb_image_write (PNG-Export fuer Bildschirmfotos).
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
