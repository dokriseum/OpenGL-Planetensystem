#version 330 core
// Die Sonne leuchtet selbst. Randverdunkelung nach dem linearen Gesetz
// I(mu) = 1 - u (1 - mu) mit u = 0.6 fuer sichtbares Licht.

in vec3 vPosition;
in vec3 vNormale;
in vec2 vUV;
in float vLogZ;

out vec4 farbe;

uniform sampler2D uTextur;
uniform float uLogFaktor;

void main() {
    vec3 N = normalize(vNormale);
    vec3 V = normalize(-vPosition);
    float mu = clamp(dot(N, V), 0.0, 1.0);
    float rand = 1.0 - 0.6 * (1.0 - mu);
    // Die beiliegende Textur ist stark orange; fuer das Auge ist die Sonne fast weiss.
    // Deshalb halb entsaettigt und so hell, dass das Tonemapping sie ins Weissgelbe zieht.
    vec3 t = texture(uTextur, vUV).rgb;
    t = mix(t, vec3(dot(t, vec3(0.2126, 0.7152, 0.0722))), 0.5);
    vec3 c = (t * 1.5 + vec3(0.45, 0.36, 0.22)) * rand;
    c = clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
    farbe = vec4(pow(c, vec3(1.0 / 2.2)), 1.0);
    gl_FragDepth = log2(vLogZ) * uLogFaktor * 0.5;
}
