#version 330 core
// Schwacher Lichthof um die Sonne (Streulicht in der Optik), additiv gezeichnet.
in vec2 vEcke;
in float vLogZ;
out vec4 farbe;

uniform float uSonneAnteil;   // Sonnenradius / Groesse des Quads
uniform float uLogFaktor;

void main() {
    float d = length(vEcke);
    if (d > 1.0) discard;
    float x = max(d / uSonneAnteil, 1.0);          // in Sonnenradien
    float i = 0.35 / (x * x * x) * (1.0 - d) * (1.0 - d);
    farbe = vec4(vec3(1.0, 0.92, 0.80) * i, 1.0);
    gl_FragDepth = log2(vLogZ) * uLogFaktor * 0.5;
}
