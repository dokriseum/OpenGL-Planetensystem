#version 330 core
layout(location = 0) in vec2 aEcke;

uniform vec3 uMitte;          // kamerarelativ
uniform vec3 uRechts;
uniform vec3 uOben;
uniform float uGroesse;
uniform mat4 uAnsichtProjektion;

out vec2 vEcke;
out float vLogZ;

void main() {
    vEcke = aEcke;
    vec3 p = uMitte + (uRechts * aEcke.x + uOben * aEcke.y) * uGroesse;
    gl_Position = uAnsichtProjektion * vec4(p, 1.0);
    vLogZ = 1.0 + gl_Position.w;
}
