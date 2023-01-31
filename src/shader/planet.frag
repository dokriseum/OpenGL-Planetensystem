#version 330 core
// Beleuchtung eines Planeten oder Mondes durch die Sonne.
//  - Lichtrichtung pro Fragment zur echten Sonnenposition
//  - Bestrahlungsstaerke faellt mit 1/r^2 ab (abschaltbar), die Kamera belichtet nach
//  - Halbschatten und Kernschatten anderer Koerper (Finsternisse) aus der
//    Ueberdeckung von Sonnenscheibe und Koerperscheibe
//  - Schatten der Saturnringe auf dem Planeten
//  - Rechnung in linearem Licht, danach Tonemapping und sRGB-Ausgabe

in vec3 vPosition;
in vec3 vNormale;
in vec2 vUV;
in float vLogZ;

out vec4 farbe;

uniform sampler2D uTextur;
uniform vec3 uSonnePosition;     // kamerarelativ
uniform float uSonneRadius;      // echter Sonnenradius (Lichtquelle)
uniform float uBestrahlung;      // relative Bestrahlungsstaerke * Belichtung
uniform float uRestlicht;        // 0 = realistisch schwarze Nachtseite
uniform float uEntsaettigung;
uniform float uHelligkeit;
uniform vec3 uFarbton;
uniform vec4 uWolken;
uniform vec3 uAtmosphaereFarbe;
uniform float uAtmosphaereStaerke;
uniform int uOzeanGlanz;

uniform int uAnzahlVerdecker;
uniform vec4 uVerdecker[4];      // xyz kamerarelativ, w Radius
uniform int uVerdeckerAtmosphaere[4];

uniform int uHatRinge;
uniform vec3 uRingMitte;
uniform vec3 uRingNormale;
uniform float uPlanetRadius;     // Aequatorradius in Szeneneinheiten

uniform float uLogFaktor;

const float PI = 3.14159265;

float winkel(vec3 a, vec3 b) {
    // genauer als acos(dot) bei sehr kleinen Winkeln
    return atan(length(cross(a, b)), dot(a, b));
}

// Flaeche der Ueberdeckung zweier Kreisscheiben mit Radien r1, r2 und Mittenabstand d
float ueberdeckung(float r1, float r2, float d) {
    if (d >= r1 + r2) return 0.0;
    if (d <= abs(r1 - r2)) return PI * min(r1, r2) * min(r1, r2);
    float a = r1 * r1 * acos(clamp((d * d + r1 * r1 - r2 * r2) / (2.0 * d * r1), -1.0, 1.0));
    float b = r2 * r2 * acos(clamp((d * d + r2 * r2 - r1 * r1) / (2.0 * d * r2), -1.0, 1.0));
    float c = 0.5 * sqrt(max((-d + r1 + r2) * (d + r1 - r2) * (d - r1 + r2) * (d + r1 + r2), 0.0));
    return a + b - c;
}

// Anteil der Sonnenscheibe, der von p aus sichtbar ist.
// rotlicht: Anteil, den ein Koerper mit Atmosphaere verdeckt (dort kommt gebrochenes,
// rotes Licht an, wie beim Mond waehrend einer totalen Mondfinsternis).
float sonnenSichtbarkeit(vec3 p, out float rotlicht) {
    rotlicht = 0.0;
    vec3 zurSonne = uSonnePosition - p;
    float dSonne = length(zurSonne);
    vec3 richtung = zurSonne / dSonne;
    float rs = asin(min(uSonneRadius / dSonne, 1.0));
    float sichtbar = 1.0;
    for (int i = 0; i < uAnzahlVerdecker; ++i) {
        vec3 zumKoerper = uVerdecker[i].xyz - p;
        float dK = length(zumKoerper);
        if (dot(zumKoerper, richtung) <= 0.0 || dK > dSonne) continue;
        float rk = asin(min(uVerdecker[i].w / dK, 1.0));
        float abstand = winkel(zumKoerper, richtung);
        float verdeckt = ueberdeckung(rs, rk, abstand) / (PI * rs * rs);
        sichtbar *= 1.0 - verdeckt;
        if (uVerdeckerAtmosphaere[i] == 1) rotlicht = max(rotlicht, verdeckt);
    }
    return clamp(sichtbar, 0.0, 1.0);
}

// Optische Dicke der Saturnringe ueber dem Abstand r (in km)
float ringOptischeDicke(float r) {
    if (r < 74658.0) return 0.0;
    if (r < 92000.0) return 0.09;                                                // C-Ring
    if (r < 117580.0) return mix(1.2, 2.5, smoothstep(92000.0, 104000.0, r))     // B-Ring
                             - 0.6 * smoothstep(110000.0, 117580.0, r);
    if (r < 122170.0) return 0.12;                                               // Cassinische Teilung
    if (r < 136775.0) {                                                          // A-Ring mit Encke-Teilung
        if (r > 133423.0 && r < 133745.0) return 0.0;
        return mix(0.7, 0.45, (r - 122170.0) / 14605.0);
    }
    if (abs(r - 140180.0) < 150.0) return 0.15;                                  // F-Ring
    return 0.0;
}

float ringTransmission(vec3 p) {
    if (uHatRinge == 0) return 1.0;
    vec3 richtung = normalize(uSonnePosition - p);
    float nl = dot(richtung, uRingNormale);
    if (abs(nl) < 1e-5) return 1.0;
    float t = dot(uRingMitte - p, uRingNormale) / nl;
    if (t <= 0.0) return 1.0;
    vec3 q = p + richtung * t;
    float rKm = length(q - uRingMitte) / uPlanetRadius * 60268.0;
    return exp(-ringOptischeDicke(rKm) / abs(nl));
}

vec3 tonemapACES(vec3 x) {
    // Naeherung von K. Narkowicz
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    vec3 N = normalize(vNormale);
    vec3 L = normalize(uSonnePosition - vPosition);
    vec3 V = normalize(-vPosition);

    vec3 albedo = texture(uTextur, vUV).rgb;
    float grau = dot(albedo, vec3(0.2126, 0.7152, 0.0722));
    albedo = mix(albedo, vec3(grau), uEntsaettigung) * uFarbton * uHelligkeit;
    albedo = mix(albedo, uWolken.rgb, uWolken.a);

    float NdotL = dot(N, L);
    float licht = 0.0, rotlicht = 0.0;
    if (NdotL > -0.05) licht = sonnenSichtbarkeit(vPosition, rotlicht) * ringTransmission(vPosition);

    vec3 diffus = albedo * max(NdotL, 0.0);

    // Sonnenreflex auf Wasser (Ozeane der Erde-Textur sind deutlich blau)
    vec3 glanz = vec3(0.0);
    if (uOzeanGlanz == 1 && NdotL > 0.0) {
        float wasser = smoothstep(0.02, 0.08, albedo.b - max(albedo.r, albedo.g));
        vec3 H = normalize(L + V);
        float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(H, V), 0.0), 5.0);
        glanz = vec3(wasser * pow(max(dot(N, H), 0.0), 600.0) * (0.3 + fresnel) * NdotL * 2.0);
    }

    // duenne Atmosphaere am Rand, nur auf der Tagseite
    float rand = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    float tag = smoothstep(-0.15, 0.4, NdotL);
    vec3 atmosphaere = uAtmosphaereFarbe * uAtmosphaereStaerke * rand * tag;

    // Kupferrotes Restlicht im Kernschatten der Erde. Real ist es noch etwa 10-mal
    // dunkler; die Kamera belichtet hier nicht nach, daher etwas angehoben.
    vec3 rot = albedo * vec3(0.55, 0.20, 0.08) * 0.06 * rotlicht * max(NdotL, 0.0);

    vec3 c = (diffus + glanz + atmosphaere) * licht * uBestrahlung + rot * uBestrahlung + albedo * uRestlicht;
    farbe = vec4(pow(tonemapACES(c), vec3(1.0 / 2.2)), 1.0);
    gl_FragDepth = log2(vLogZ) * uLogFaktor * 0.5;
}
