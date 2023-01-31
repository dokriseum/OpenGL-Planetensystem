#version 330 core
layout(location = 0) in vec3 aPosition;   // in Planetenradien, Ringebene z = 0

uniform mat4 uModell;
uniform mat4 uAnsichtProjektion;

out vec3 vPosition;
out float vRadius;
out float vLogZ;

void main() {
    vec4 welt = uModell * vec4(aPosition, 1.0);
    vPosition = welt.xyz;
    vRadius = length(aPosition.xy);
    gl_Position = uAnsichtProjektion * welt;
    vLogZ = 1.0 + gl_Position.w;
}
