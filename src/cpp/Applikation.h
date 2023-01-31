#ifndef APPLIKATION_H
#define APPLIKATION_H

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>

#include "Geometrie.h"
#include "Universumskoerper.h"

#include <string>

// Startoptionen von der Kommandozeile
struct Startoptionen {
    double jd = 0.0;              // 0 = aktuelle Systemzeit
    int fokus = 3;                // Erde
    double abstandRadien = 0.0;   // 0 = Vorgabe des Koerpers
    double winkelZurSonne = 63.0; // Grad zwischen Kamera und Sonnenrichtung, vom Fokus aus
    double nick = 14.0;           // Grad ueber der Ekliptik
    bool echterMassstab = false;
    bool pausiert = false;
    std::string bildDatei;        // nicht leer: Bild speichern und beenden
};

class Applikation {
public:
    Applikation(int breite, int hoehe, const char* titel, const Startoptionen& optionen = {});
    ~Applikation();
    void run();

private:
    // --- Fenster und Eingabe ---
    GLFWwindow* fenster = nullptr;
    int breite, hoehe;
    bool mausGedrueckt = false;
    double mausX = 0.0, mausY = 0.0;

    static void tasteCallback(GLFWwindow* w, int taste, int scancode, int aktion, int mods);
    static void mausknopfCallback(GLFWwindow* w, int knopf, int aktion, int mods);
    static void mausbewegungCallback(GLFWwindow* w, double x, double y);
    static void scrollCallback(GLFWwindow* w, double dx, double dy);
    static void groesseCallback(GLFWwindow* w, int b, int h);
    void taste(int taste, int mods);

    // --- Shader und Geometrie ---
    GLuint progPlanet = 0, progSonne = 0, progRing = 0, progGlow = 0, progLinie = 0, progSterne = 0;
    Mesh kugel, ring, quad;
    GLuint sterneVao = 0, sterneVbo = 0;
    GLsizei sterneAnzahl = 0;
    GLuint linienVao = 0, linienVbo = 0;
    bool initialisiereGrafik();
    void erzeugeSterne();

    // --- Simulation ---
    std::vector<Universumskoerper> koerper;
    double jd = 0.0;                 // julianisches Datum
    int tempoStufe = 5;
    bool pausiert = false;
    bool rueckwaerts = false;
    bool echterMassstab = false;
    bool bahnenSichtbar = true;
    bool lichtAbfall = true;
    bool restlicht = false;
    double belichtung = 1.0;
    void setzeMassstab();
    void aktualisiereKoerper();
    double mondAbstandFaktor() const;
    float bestrahlung(const Universumskoerper& k) const;

    // --- Kamera: kreist um den Fokuskoerper ---
    int fokus = nr::ERDE;
    int fokusVorher = nr::ERDE;
    double uebergang = 1.0;          // 0..1 waehrend eines Fokuswechsels
    double gier = 0.0, nick = 0.25;  // Bogenmass
    double abstandRadien = 14.0;     // Kameraabstand in Radien des Fokuskoerpers
    double abstandVorher = 1.0;      // absoluter Abstand beim Fokuswechsel
    glm::dvec3 kameraPosition{0.0};
    glm::dvec3 fokusPunkt{0.0};
    void aktualisiereKamera(double dt);
    void setzeFokus(int index);

    // --- Zeichnen ---
    void zeichne();
    void zeichneBahnen(const glm::mat4& vp);
    void zeichneKoerper(const Universumskoerper& k, const glm::mat4& vp);
    void zeichneRinge(const Universumskoerper& k, const glm::mat4& vp);
    void zeichneGlow(const glm::mat4& vp, const glm::mat3& drehung);
    void aktualisiereTitel();
    double titelZeit = 0.0;
    void speichereBild(const std::string& pfad);
    Startoptionen optionen;
};

#endif
