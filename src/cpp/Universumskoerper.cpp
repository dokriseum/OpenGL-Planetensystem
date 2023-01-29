#include "Universumskoerper.h"

#include <cmath>

#include "asset.hpp"

namespace {

constexpr double KM_PRO_EINHEIT = 1.0e6;
constexpr double MASSE_ERDE_DURCH_MOND = 81.30056;

Universumskoerper planet(const char* name, double radiusKm, double abplattung,
                         eph::Bahnelemente bahn, double poleRA, double poleDec,
                         double W0, double Wrate, const char* textur, glm::vec3 bahnFarbe) {
    Universumskoerper k;
    k.name = name;
    k.art = KoerperArt::Planet;
    k.radiusKm = radiusKm;
    k.abplattung = abplattung;
    k.bahn = bahn;
    k.poleRA = poleRA;
    k.poleDec = poleDec;
    k.W0 = W0;
    k.Wrate = Wrate;
    k.texturDatei = std::string(RESOURCES_DIR "/") + textur;
    k.bahnFarbe = bahnFarbe;
    return k;
}

// Geozentrische Position des Mondes in km.
// Formeln geringer Genauigkeit aus dem Astronomical Almanac (Abschnitt D, etwa 0,3 Grad):
// mittlere Laenge plus Mittelpunktsgleichung, Evektion, Variation, jaehrliche Gleichung.
// Sie beziehen sich auf das mittlere Aequinoktium des Datums; die Praezession seit J2000
// (5029" pro Jahrhundert) wird abgezogen.
glm::dvec3 mondGeozentrischKm(double jd) {
    const double T = (jd - eph::J2000) / 36525.0;
    auto s = [](double grad) { return std::sin(grad * eph::GRAD); };
    auto c = [](double grad) { return std::cos(grad * eph::GRAD); };
    double laenge = 218.32 + 481267.881 * T
        + 6.29 * s(135.0 + 477198.87 * T) - 1.27 * s(259.3 - 413335.36 * T)
        + 0.66 * s(235.7 + 890534.22 * T) + 0.21 * s(269.9 + 954397.74 * T)
        - 0.19 * s(357.5 + 35999.05 * T) - 0.11 * s(186.5 + 966404.03 * T);
    double breite = 5.13 * s(93.3 + 483202.02 * T) + 0.28 * s(228.2 + 960400.89 * T)
        - 0.28 * s(318.3 + 6003.15 * T) - 0.17 * s(217.6 - 407332.21 * T);
    double parallaxe = 0.9508 + 0.0518 * c(135.0 + 477198.87 * T) + 0.0095 * c(259.3 - 413335.36 * T)
        + 0.0078 * c(235.7 + 890534.22 * T) + 0.0028 * c(269.9 + 954397.74 * T);
    laenge -= 1.3970 * T;
    double abstand = 6378.14 / std::sin(parallaxe * eph::GRAD);
    glm::dvec3 ekliptik(std::cos(breite * eph::GRAD) * std::cos(laenge * eph::GRAD),
                        std::cos(breite * eph::GRAD) * std::sin(laenge * eph::GRAD),
                        std::sin(breite * eph::GRAD));
    return eph::ekliptikZuSzene(ekliptik * abstand);
}

} // namespace

void Universumskoerper::aktualisiere(double jd, const std::vector<Universumskoerper>& alle,
                                     double mondAbstandFaktor) {
    const double d = jd - eph::J2000;
    const double T = d / 36525.0;

    orientierung = eph::rotationKoerper(poleRA, poleDec, W0 + Wrate * d);

    if (art == KoerperArt::Stern) {
        position = glm::dvec3(0.0);
        return;
    }

    if (art == KoerperArt::Mond) {
        const Universumskoerper& zk = alle[zentralkoerper];
        glm::dvec3 g = mondGeozentrischKm(jd);
        double abstandKm = glm::length(g);
        // Im echten Massstab ist mondAbstandFaktor = 1. Sonst wird nur der Abstand
        // zwischen den Oberflaechen gestreckt, damit der vergroesserte Mond
        // nicht in der vergroesserten Erde steckt.
        double abstand = zk.radiusSzene + (abstandKm - zk.radiusKm) * mondAbstandFaktor / KM_PRO_EINHEIT;
        position = zk.position + g / abstandKm * abstand;
        return;
    }

    glm::dvec3 p = eph::ekliptikZuSzene(eph::positionEkliptik(bahn, T)) * (eph::AE_KM / KM_PRO_EINHEIT);
    if (istErdeMondBaryzentrum) {
        // Die Bahnelemente beschreiben den Schwerpunkt Erde-Mond, die Erde
        // steht um 1/82,3 des Mondabstands auf der Gegenseite.
        glm::dvec3 g = mondGeozentrischKm(jd);
        p -= g / (1.0 + MASSE_ERDE_DURCH_MOND) / KM_PRO_EINHEIT;
    }
    position = p;
}

std::vector<Universumskoerper> erzeugeSonnensystem() {
    std::vector<Universumskoerper> s;

    // --- Sonne ---
    Universumskoerper sonne;
    sonne.name = "Sonne";
    sonne.art = KoerperArt::Stern;
    sonne.radiusKm = 695700.0;
    sonne.poleRA = 286.13;
    sonne.poleDec = 63.87;
    sonne.W0 = 84.176;
    sonne.Wrate = 14.1844000;
    sonne.texturDatei = RESOURCES_DIR "/sonne.bmp";
    s.push_back(sonne);

    // Bahnelemente: a [AE], e, I, L, Laenge Perihel, Laenge Knoten; danach Raten pro Jahrhundert
    s.push_back(planet("Merkur", 2440.53, 0.0,
        {0.38709927, 0.20563593, 7.00497902, 252.25032350, 77.45779628, 48.33076593,
         0.00000037, 0.00001906, -0.00594749, 149472.67411175, 0.16047689, -0.12534081},
        281.0103, 61.4155, 329.5988, 6.1385108, "merkur.bmp", {0.62f, 0.58f, 0.55f}));
    s.back().entsaettigung = 0.5f;   // die beiliegende Karte ist deutlich brauner als Merkur

    s.push_back(planet("Venus", 6051.8, 0.0,
        {0.72333566, 0.00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255,
         0.00000390, -0.00004107, -0.00078890, 58517.81538729, 0.00268329, -0.27769418},
        272.76, 67.16, 160.20, -1.4813688, "venus.bmp", {0.85f, 0.75f, 0.50f}));
    // venus.bmp ist die Radarkarte der Oberflaeche; von aussen sieht man die Wolkendecke
    s.back().wolken = {0.93f, 0.86f, 0.68f, 0.8f};
    s.back().atmosphaereFarbe = {1.0f, 0.9f, 0.7f};
    s.back().atmosphaereStaerke = 0.5f;

    s.push_back(planet("Erde", 6378.137, 0.0033528,
        {1.00000261, 0.01671123, -0.00001531, 100.46457166, 102.93768193, 0.0,
         0.00000562, -0.00004392, -0.01294668, 35999.37244981, 0.32327364, 0.0},
        0.0, 90.0, 190.147, 360.9856235, "erde.bmp", {0.35f, 0.55f, 0.95f}));
    s.back().istErdeMondBaryzentrum = true;
    s.back().texturGedreht = true;   // erde.bmp liegt mit Sueden nach oben in der Datei
    s.back().hatAtmosphaere = true;
    s.back().atmosphaereFarbe = {0.30f, 0.55f, 1.0f};
    s.back().atmosphaereStaerke = 0.9f;
    s.back().ozeanGlanz = true;

    s.push_back(planet("Mars", 3396.19, 0.00589,
        {1.52371034, 0.09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891,
         0.00001847, 0.00007882, -0.00813131, 19140.30268499, 0.44441088, -0.29257343},
        317.68143, 52.88650, 176.630, 350.89198226, "mars.bmp", {0.90f, 0.45f, 0.30f}));
    s.back().atmosphaereFarbe = {0.9f, 0.6f, 0.45f};
    s.back().atmosphaereStaerke = 0.15f;

    s.push_back(planet("Jupiter", 71492.0, 0.06487,
        {5.20288700, 0.04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909,
         -0.00011607, -0.00013253, -0.00183714, 3034.74612775, 0.21252668, 0.20469106},
        268.056595, 64.495303, 284.95, 870.5360000, "jupiter.bmp", {0.85f, 0.70f, 0.55f}));
    s.back().atmosphaereFarbe = {0.8f, 0.75f, 0.65f};
    s.back().atmosphaereStaerke = 0.2f;

    s.push_back(planet("Saturn", 60268.0, 0.09796,
        {9.53667594, 0.05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448,
         -0.00125060, -0.00050991, 0.00193609, 1222.49362201, -0.41897216, -0.28867794},
        40.589, 83.537, 38.90, 810.7939024, "saturn.bmp", {0.90f, 0.82f, 0.60f}));
    s.back().hatRinge = true;
    s.back().atmosphaereFarbe = {0.85f, 0.8f, 0.65f};
    s.back().atmosphaereStaerke = 0.2f;

    s.push_back(planet("Uranus", 25559.0, 0.02293,
        {19.18916464, 0.04725744, 0.77263783, 313.23810451, 170.95427630, 74.01692503,
         -0.00196176, -0.00004397, -0.00242939, 428.48202785, 0.40805281, 0.04240589},
        257.311, -15.175, 203.81, -501.1600928, "uranus.bmp", {0.55f, 0.85f, 0.90f}));
    s.back().atmosphaereFarbe = {0.6f, 0.85f, 0.9f};
    s.back().atmosphaereStaerke = 0.3f;

    s.push_back(planet("Neptun", 24764.0, 0.01708,
        {30.06992276, 0.00859048, 1.77004347, -55.12002969, 44.96476227, 131.78422574,
         0.00026291, 0.00005105, 0.00035372, 218.45945325, -0.32241464, -0.00508664},
        299.36, 43.46, 253.18, 536.3128492, "neptun.bmp", {0.35f, 0.50f, 0.95f}));
    s.back().atmosphaereFarbe = {0.4f, 0.55f, 1.0f};
    s.back().atmosphaereStaerke = 0.3f;

    s.push_back(planet("Pluto", 1188.3, 0.0,
        {39.48211675, 0.24882730, 17.14001206, 238.92903833, 224.06891629, 110.30393684,
         -0.00031596, 0.00005170, 0.00004818, 145.20780515, -0.04062942, -0.01183482},
        132.993, -6.163, 302.695, 56.3625225, "merkur.bmp", {0.75f, 0.68f, 0.60f}));
    // pluto.bmp enthaelt das Mandrill-Testbild. Ersatz: Merkur-Karte, auf Plutos
    // beige-braune Farbe getoent.
    s.back().entsaettigung = 1.0f;
    s.back().farbton = {1.0f, 0.80f, 0.62f};
    s.back().helligkeit = 0.9f;

    // --- Erdmond ---
    // Die Position kommt aus mondGeozentrischKm(). Die Bahnelemente hier beschreiben die
    // mittlere Bahn und dienen nur zum Zeichnen der Bahnlinie.
    // Mittlere Bahn nach Meeus, Astronomical Algorithms, Kap. 47 (nur die linearen Terme):
    // Laenge 218.3165 + 481267.8813 T, Knoten 125.0445 - 1934.1363 T,
    // Perigaeum 83.3532 + 4069.0137 T; a = 384400 km, e = 0.0549, i = 5.145 Grad.
    Universumskoerper mond;
    mond.name = "Mond";
    mond.art = KoerperArt::Mond;
    mond.radiusKm = 1737.4;
    mond.zentralkoerper = nr::ERDE;
    mond.bahnInAE = false;
    mond.bahn = {384400.0, 0.0549, 5.145, 218.3165, 83.3532, 125.0445,
                 0.0, 0.0, 0.0, 481267.8813, 4069.0137, -1934.1363};
    mond.poleRA = 269.9949;
    mond.poleDec = 66.5392;
    mond.W0 = 38.3213;
    mond.Wrate = 13.17635815;
    // Fuer den Mond liegt keine eigene Textur bei: Merkur-Karte in Graustufen als Ersatz.
    mond.texturDatei = RESOURCES_DIR "/merkur.bmp";
    mond.entsaettigung = 1.0f;
    mond.helligkeit = 0.55f;
    mond.bahnFarbe = {0.7f, 0.7f, 0.7f};
    s.push_back(mond);

    return s;
}
