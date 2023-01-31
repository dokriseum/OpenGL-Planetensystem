#version 330 core
// Saturnringe: Deckkraft aus der optischen Dicke (Beer-Lambert), beleuchtete und
// unbeleuchtete Seite unterscheiden sich, der Planet wirft seinen Schatten auf die Ringe.

in vec3 vPosition;
in float vRadius;
in float vLogZ;

out vec4 farbe;

uniform vec3 uSonnePosition;
uniform float uSonneRadius;
uniform vec3 uRingNormale;
uniform vec4 uPlanet;          // xyz kamerarelativ, w mittlerer Radius
uniform float uBestrahlung;
uniform float uRestlicht;
uniform float uLogFaktor;

const float PI = 3.14159265;

float winkel(vec3 a, vec3 b) { return atan(length(cross(a, b)), dot(a, b)); }

float ueberdeckung(float r1, float r2, float d) {
    if (d >= r1 + r2) return 0.0;
    if (d <= abs(r1 - r2)) return PI * min(r1, r2) * min(r1, r2);
    float a = r1 * r1 * acos(clamp((d * d + r1 * r1 - r2 * r2) / (2.0 * d * r1), -1.0, 1.0));
    float b = r2 * r2 * acos(clamp((d * d + r2 * r2 - r1 * r1) / (2.0 * d * r2), -1.0, 1.0));
    float c = 0.5 * sqrt(max((-d + r1 + r2) * (d + r1 - r2) * (d - r1 + r2) * (d + r1 + r2), 0.0));
    return a + b - c;
}

float sonnenSichtbarkeit(vec3 p) {
    vec3 zurSonne = uSonnePosition - p;
    float dSonne = length(zurSonne);
    vec3 richtung = zurSonne / dSonne;
    vec3 zumPlanet = uPlanet.xyz - p;
    if (dot(zumPlanet, richtung) <= 0.0) return 1.0;
    float rs = asin(min(uSonneRadius / dSonne, 1.0));
    float rk = asin(min(uPlanet.w / length(zumPlanet), 1.0));
    return clamp(1.0 - ueberdeckung(rs, rk, winkel(zumPlanet, richtung)) / (PI * rs * rs), 0.0, 1.0);
}

float ringOptischeDicke(float r) {
    if (r < 74658.0) return 0.0;
    if (r < 92000.0) return 0.09;
    if (r < 117580.0) return mix(1.2, 2.5, smoothstep(92000.0, 104000.0, r))
                             - 0.6 * smoothstep(110000.0, 117580.0, r);
    if (r < 122170.0) return 0.12;
    if (r < 136775.0) {
        if (r > 133423.0 && r < 133745.0) return 0.0;
        return mix(0.7, 0.45, (r - 122170.0) / 14605.0);
    }
    if (abs(r - 140180.0) < 150.0) return 0.15;
    return 0.0;
}

// Feine Ringlets: deterministisches Rauschen ueber dem Radius
float rauschen(float x) {
    float i = floor(x), f = fract(x);
    float a = fract(sin(i * 127.1) * 43758.5453);
    float b = fract(sin((i + 1.0) * 127.1) * 43758.5453);
    return mix(a, b, f * f * (3.0 - 2.0 * f));
}

vec3 ringAlbedo(float r) {
    if (r < 92000.0) return vec3(0.20, 0.18, 0.16);   // C-Ring: dunkler, graubraun
    if (r < 117580.0) return vec3(0.50, 0.44, 0.35);  // B-Ring: hell, beige
    if (r < 122170.0) return vec3(0.24, 0.22, 0.20);
    return vec3(0.42, 0.39, 0.34);                    // A-Ring
}

vec3 tonemapACES(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    float rKm = vRadius * 60268.0;
    // Ueber die Pixelbreite mitteln, sonst flimmern schmale Luecken und Ringlets (Aliasing)
    float breite = max(fwidth(rKm), 1.0);
    float tau = 0.0;
    for (int i = 0; i < 8; ++i) tau += ringOptischeDicke(rKm + breite * (float(i) / 7.0 - 0.5));
    tau /= 8.0;
    float fein = 1.0 - smoothstep(40.0, 200.0, breite);
    float grob = 1.0 - smoothstep(200.0, 1000.0, breite);
    tau *= 1.0 + grob * 0.5 * (rauschen(rKm / 180.0) - 0.5) + fein * 0.3 * (rauschen(rKm / 37.0) - 0.5)
               + 0.25 * (rauschen(rKm / 1500.0) - 0.5);
    if (tau <= 0.001) discard;

    vec3 L = normalize(uSonnePosition - vPosition);
    vec3 V = normalize(-vPosition);
    float muL = max(abs(dot(L, uRingNormale)), 0.02);
    float muV = max(abs(dot(V, uRingNormale)), 0.02);

    float alpha = 1.0 - exp(-tau / muV);
    // Einfachstreuung in einer duennen Schicht (Chandrasekhar), skaliert so, dass eine
    // dichte Schicht bei senkrechtem Licht und Blick die Helligkeit ihrer Albedo hat.
    bool gleicheSeite = dot(L, uRingNormale) * dot(V, uRingNormale) > 0.0;
    float streuung;
    if (gleicheSeite) {
        streuung = 2.0 * muL / (muL + muV) * (1.0 - exp(-tau * (1.0 / muL + 1.0 / muV)));
    } else if (abs(muL - muV) < 1e-3) {
        streuung = 2.0 * tau / muV * exp(-tau / muV);
    } else {
        streuung = 2.0 * muL / (muL - muV) * (exp(-tau / muL) - exp(-tau / muV));
    }

    vec3 albedo = ringAlbedo(rKm);
    vec3 strahlung = albedo * streuung * sonnenSichtbarkeit(vPosition) * uBestrahlung
                   + albedo * uRestlicht * alpha;
    // vormultipliziertes Alpha: Tonemapping auf die mittlere Strahlung der bedeckten Flaeche
    vec3 c = pow(tonemapACES(strahlung / max(alpha, 1e-3)), vec3(1.0 / 2.2)) * alpha;
    farbe = vec4(c, alpha);
    gl_FragDepth = log2(vLogZ) * uLogFaktor * 0.5;
}
