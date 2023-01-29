#include "Ephemeriden.h"

#include <chrono>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace eph {

namespace {

double normiereWinkel(double x) {
    // auf (-pi, pi]
    x = std::fmod(x + PI, 2.0 * PI);
    if (x < 0.0) x += 2.0 * PI;
    return x - PI;
}

struct Momentanelemente {
    double a, e, I, omega, Omega, M;  // Bogenmass
};

Momentanelemente elementeZurZeit(const Bahnelemente& b, double T) {
    Momentanelemente m;
    m.a = b.a + b.da * T;
    m.e = b.e + b.de * T;
    m.I = (b.I + b.dI * T) * GRAD;
    double L = (b.L + b.dL * T) * GRAD;
    double varpi = (b.laengePerihel + b.dLaengePerihel * T) * GRAD;
    m.Omega = (b.laengeKnoten + b.dLaengeKnoten * T) * GRAD;
    m.omega = varpi - m.Omega;              // Argument des Perihels
    m.M = normiereWinkel(L - varpi);        // mittlere Anomalie
    return m;
}

// Bahnebene -> Ekliptik
glm::dvec3 drehInEkliptik(const Momentanelemente& m, double xs, double ys) {
    const double cw = std::cos(m.omega), sw = std::sin(m.omega);
    const double cO = std::cos(m.Omega), sO = std::sin(m.Omega);
    const double cI = std::cos(m.I), sI = std::sin(m.I);
    return {
        (cw * cO - sw * sO * cI) * xs + (-sw * cO - cw * sO * cI) * ys,
        (cw * sO + sw * cO * cI) * xs + (-sw * sO + cw * cO * cI) * ys,
        (sw * sI) * xs + (cw * sI) * ys
    };
}

glm::dmat3 rotX(double winkel) {
    return glm::dmat3(glm::rotate(glm::dmat4(1.0), winkel, glm::dvec3(1, 0, 0)));
}
glm::dmat3 rotZ(double winkel) {
    return glm::dmat3(glm::rotate(glm::dmat4(1.0), winkel, glm::dvec3(0, 0, 1)));
}

} // namespace

double loeseKepler(double M, double e) {
    double E = M + e * std::sin(M);
    for (int i = 0; i < 30; ++i) {
        double dE = (E - e * std::sin(E) - M) / (1.0 - e * std::cos(E));
        E -= dE;
        if (std::abs(dE) < 1e-13) break;
    }
    return E;
}

glm::dvec3 bahnpunktEkliptik(const Bahnelemente& b, double T, double E) {
    Momentanelemente m = elementeZurZeit(b, T);
    double xs = m.a * (std::cos(E) - m.e);
    double ys = m.a * std::sqrt(1.0 - m.e * m.e) * std::sin(E);
    return drehInEkliptik(m, xs, ys);
}

glm::dvec3 positionEkliptik(const Bahnelemente& b, double T) {
    Momentanelemente m = elementeZurZeit(b, T);
    double E = loeseKepler(m.M, m.e);
    double xs = m.a * (std::cos(E) - m.e);
    double ys = m.a * std::sqrt(1.0 - m.e * m.e) * std::sin(E);
    return drehInEkliptik(m, xs, ys);
}

glm::dvec3 ekliptikZuSzene(const glm::dvec3& v) {
    return {v.x, v.z, -v.y};
}

glm::dmat3 rotationKoerper(double alpha0, double delta0, double W) {
    // Ekliptik -> Szene als Matrix (Spalten = Bilder der Basisvektoren)
    const glm::dmat3 G(glm::dvec3(1, 0, 0), glm::dvec3(0, 0, -1), glm::dvec3(0, 1, 0));
    // Aequator (ICRF) -> Ekliptik: Drehung um x um -epsilon
    const glm::dmat3 aequatorZuEkliptik = rotX(-SCHIEFE_EKLIPTIK * GRAD);
    // koerperfest -> ICRF (IAU-Konvention)
    glm::dmat3 koerperZuAequator = rotZ((alpha0 + 90.0) * GRAD) * rotX((90.0 - delta0) * GRAD) * rotZ(W * GRAD);
    return G * aequatorZuEkliptik * koerperZuAequator;
}

double julianischesDatumJetzt() {
    using namespace std::chrono;
    double sekunden = duration<double>(system_clock::now().time_since_epoch()).count();
    return sekunden / 86400.0 + 2440587.5;
}

void kalenderdatum(double jd, int& jahr, int& monat, int& tag, int& stunde, int& minute) {
    double Z = std::floor(jd + 0.5);
    double F = jd + 0.5 - Z;
    double A = Z;
    if (Z >= 2299161.0) {
        double alpha = std::floor((Z - 1867216.25) / 36524.25);
        A = Z + 1.0 + alpha - std::floor(alpha / 4.0);
    }
    double B = A + 1524.0;
    double C = std::floor((B - 122.1) / 365.25);
    double D = std::floor(365.25 * C);
    double E = std::floor((B - D) / 30.6001);
    double tagMitBruch = B - D - std::floor(30.6001 * E) + F;
    tag = static_cast<int>(tagMitBruch);
    double minuten = std::floor((tagMitBruch - tag) * 1440.0 + 1e-6);
    stunde = static_cast<int>(minuten / 60.0);
    minute = static_cast<int>(minuten) % 60;
    monat = static_cast<int>(E < 14.0 ? E - 1.0 : E - 13.0);
    jahr = static_cast<int>(monat > 2 ? C - 4716.0 : C - 4715.0);
}

} // namespace eph
