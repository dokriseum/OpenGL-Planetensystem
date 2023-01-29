#ifndef UNIVERSUMSKOERPER_H
#define UNIVERSUMSKOERPER_H

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "Ephemeriden.h"

enum class KoerperArt { Stern, Planet, Mond };

// Ein Himmelskoerper mit physikalischen Daten und dem aktuellen Zustand in der Szene.
// Laengen in der Szene: 1 Einheit = 1 Million km.
class Universumskoerper {
public:
    // --- feste Daten ---
    std::string name;
    KoerperArt art = KoerperArt::Planet;
    double radiusKm = 1.0;          // Aequatorradius
    double abplattung = 0.0;        // (a - c) / a
    int zentralkoerper = -1;        // Index des Koerpers, um den die Bahn laeuft (-1: Sonne)
    eph::Bahnelemente bahn{};       // a in km (Mond) bzw. AE (Planeten)
    bool bahnInAE = true;
    bool istErdeMondBaryzentrum = false;

    // Rotation nach IAU
    double poleRA = 0.0, poleDec = 90.0;  // Grad
    double W0 = 0.0, Wrate = 0.0;         // Grad, Grad pro Tag

    std::string texturDatei;
    bool texturGedreht = false;           // Karte liegt um 180 Grad gedreht in der Datei
    float entsaettigung = 0.0f;           // 1 = Graustufen (Ersatztextur)
    glm::vec3 farbton{1.0f};              // Einfaerbung (Ersatztextur)
    glm::vec4 wolken{0.0f};               // rgb Wolkenfarbe, a Deckungsgrad (Venus)
    float helligkeit = 1.0f;              // Faktor fuer die Textur-Albedo
    glm::vec3 atmosphaereFarbe{0.0f};
    float atmosphaereStaerke = 0.0f;
    bool ozeanGlanz = false;
    glm::vec3 bahnFarbe{0.6f};
    bool hatRinge = false;
    bool hatAtmosphaere = false;          // bricht Sonnenlicht in den eigenen Kernschatten (Mondfinsternis)

    // --- Laufzeitzustand ---
    GLuint textur = 0;
    glm::dvec3 position{0.0};            // Szene, heliozentrisch
    glm::dmat3 orientierung{1.0};        // koerperfest -> Szene
    double radiusSzene = 1.0;            // dargestellter Radius (inkl. Massstabsfaktor)
    double skalierung = 1.0;             // aktueller Massstabsfaktor fuer die Groesse

    glm::dvec3 mittlererPol() const { return orientierung * glm::dvec3(0, 0, 1); }

    // Setzt Position und Orientierung fuer das julianische Datum jd.
    // Monde brauchen die bereits berechnete Position ihres Zentralkoerpers.
    void aktualisiere(double jd, const std::vector<Universumskoerper>& alle, double mondAbstandFaktor);
};

// Sonne, acht Planeten, Pluto und der Erdmond.
std::vector<Universumskoerper> erzeugeSonnensystem();

// Index-Konstanten fuer die Reihenfolge in erzeugeSonnensystem()
namespace nr {
constexpr int SONNE = 0, MERKUR = 1, VENUS = 2, ERDE = 3, MARS = 4, JUPITER = 5,
              SATURN = 6, URANUS = 7, NEPTUN = 8, PLUTO = 9, MOND = 10;
}

#endif
