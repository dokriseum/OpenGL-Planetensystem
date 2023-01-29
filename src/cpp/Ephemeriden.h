#ifndef EPHEMERIDEN_H
#define EPHEMERIDEN_H

// Bahn- und Rotationsberechnung fuer das Sonnensystem.
//
// Quellen der Zahlenwerte:
//  - Bahnelemente der Planeten: E. M. Standish, "Keplerian Elements for Approximate
//    Positions of the Major Planets", JPL Solar System Dynamics, Tabelle 1
//    (gueltig 1800 n. Chr. bis 2050 n. Chr.).
//  - Rotationsachsen und Nullmeridiane: IAU Working Group on Cartographic Coordinates
//    and Rotational Elements (Archinal et al., 2011/2018), ohne die kleinen
//    periodischen Korrekturterme.
//
// Koordinatensystem der Szene: Ekliptik J2000, Sonne im Ursprung.
//  Szene-x = Ekliptik-x (Richtung Fruehlingspunkt)
//  Szene-y = Ekliptik-z (ekliptikaler Nordpol, "oben")
//  Szene-z = -Ekliptik-y
// Das bleibt ein rechtshaendiges System, OpenGL-ueblich mit y nach oben.

#include <glm/glm.hpp>

namespace eph {

constexpr double PI = 3.14159265358979323846;
constexpr double GRAD = PI / 180.0;
constexpr double AE_KM = 149597870.7;            // Astronomische Einheit in km
constexpr double J2000 = 2451545.0;              // 1. Januar 2000, 12:00 TT
constexpr double SCHIEFE_EKLIPTIK = 23.4392911;  // Grad, J2000

// Klassische Bahnelemente zur Epoche J2000 und ihre linearen Aenderungen
// pro julianischem Jahrhundert. Winkel in Grad, a in beliebiger Laengeneinheit.
struct Bahnelemente {
    double a, e, I, L, laengePerihel, laengeKnoten;
    double da, de, dI, dL, dLaengePerihel, dLaengeKnoten;
};

// Loest die Kepler-Gleichung E - e*sin(E) = M (Newton-Verfahren), Winkel im Bogenmass.
double loeseKepler(double M, double e);

// Position auf der Bahn zum Zeitpunkt T (julianische Jahrhunderte seit J2000),
// in ekliptikalen Koordinaten und der Einheit von a.
glm::dvec3 positionEkliptik(const Bahnelemente& b, double T);

// Punkt der Bahnellipse zur exzentrischen Anomalie E (fuer das Zeichnen der Bahn).
glm::dvec3 bahnpunktEkliptik(const Bahnelemente& b, double T, double E);

// Ekliptik J2000 -> Szenenkoordinaten.
glm::dvec3 ekliptikZuSzene(const glm::dvec3& v);

// Drehmatrix koerperfeste Koordinaten -> Szene.
// alpha0, delta0: Rektaszension/Deklination des Nordpols (ICRF, Grad), W: Nullmeridian (Grad).
// Koerperfestes System: z = Nordpol, x = Nullmeridian.
glm::dmat3 rotationKoerper(double alpha0, double delta0, double W);

// Julianisches Datum der aktuellen Systemzeit (UTC; der Unterschied zu TT von
// etwa 69 s ist hier vernachlaessigt).
double julianischesDatumJetzt();

// Kalenderdatum (gregorianisch, UTC) aus julianischem Datum, nach Meeus.
void kalenderdatum(double jd, int& jahr, int& monat, int& tag, int& stunde, int& minute);

} // namespace eph

#endif
