#version 330 core
in float vLogZ;
out vec4 farbe;

uniform vec4 uFarbe;
uniform float uLogFaktor;

void main() {
    farbe = uFarbe;
    gl_FragDepth = log2(vLogZ) * uLogFaktor * 0.5;
}
