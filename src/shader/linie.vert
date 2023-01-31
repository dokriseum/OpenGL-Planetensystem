#version 330 core
// Bahnlinien und Positionsmarken
layout(location = 0) in vec3 aPosition;   // kamerarelativ

uniform mat4 uAnsichtProjektion;
uniform float uPunktGroesse;

out float vLogZ;

void main() {
    gl_Position = uAnsichtProjektion * vec4(aPosition, 1.0);
    gl_PointSize = uPunktGroesse;
    vLogZ = 1.0 + gl_Position.w;
}
