#version 330 core
// Gemeinsamer Vertex-Shader fuer Planeten, Mond und Sonne.
// Alle Positionen sind relativ zur Kamera (Kamera im Ursprung), damit die
// float-Genauigkeit auch bei Abstaenden von Milliarden Kilometern reicht.

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec3 aNormale;

uniform mat4 uModell;        // koerperfest -> Szene (kamerarelativ)
uniform mat3 uNormalMatrix;  // inverse Transponierte von uModell (wegen Abplattung)
uniform mat4 uAnsichtProjektion;

out vec3 vPosition;
out vec3 vNormale;
out vec2 vUV;
out float vLogZ;

void main() {
    vec4 welt = uModell * vec4(aPosition, 1.0);
    vPosition = welt.xyz;
    vNormale = uNormalMatrix * aNormale;
    vUV = aUV;
    gl_Position = uAnsichtProjektion * welt;
    vLogZ = 1.0 + gl_Position.w;
}
