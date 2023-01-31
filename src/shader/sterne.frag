#version 330 core
in vec3 vFarbe;
out vec4 farbe;

void main() {
    float d = length(gl_PointCoord - vec2(0.5)) * 2.0;
    float a = 1.0 - smoothstep(0.4, 1.0, d);
    farbe = vec4(vFarbe * a, 1.0);
}
