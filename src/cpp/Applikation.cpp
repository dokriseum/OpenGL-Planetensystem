#include "Applikation.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb_image_write.h>

#include "asset.hpp"
#include "shader.hpp"
#include "texture.hpp"

namespace {

constexpr double KM_PRO_EINHEIT = 1.0e6;                     // 1 Szeneneinheit = 1 Mio. km
constexpr double AE = eph::AE_KM / KM_PRO_EINHEIT;
constexpr double FAKTOR_PLANETEN = 200.0;                    // Anschauungsmassstab
constexpr double FAKTOR_SONNE = 30.0;
constexpr float FERNE_EBENE = 1.0e6f;
constexpr float NAHE_EBENE = 1.0e-6f;
constexpr float SICHTFELD = 45.0f;
constexpr float VERSTAERKUNG = 1.4f;                         // Sonnenlicht bei 1 AE vor dem Tonemapping
constexpr int BAHN_PUNKTE = 512;

struct Tempo { double sekundenProSekunde; const char* name; };
const Tempo TEMPI[] = {
    {1.0, "Echtzeit"}, {60.0, "1 min/s"}, {600.0, "10 min/s"}, {3600.0, "1 h/s"},
    {21600.0, "6 h/s"}, {86400.0, "1 Tag/s"}, {604800.0, "1 Woche/s"},
    {2592000.0, "30 Tage/s"}, {31557600.0, "1 Jahr/s"},
};
constexpr int TEMPO_ANZAHL = sizeof(TEMPI) / sizeof(TEMPI[0]);

GLint ort(GLuint p, const char* name) { return glGetUniformLocation(p, name); }

glm::vec3 alsFloat(const glm::dvec3& v) { return glm::vec3(v); }

double weich(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3.0 - 2.0 * x); }

float logFaktor() { return 2.0f / std::log2(FERNE_EBENE + 1.0f); }

double startAbstand(int index) {
    switch (index) {
    case nr::SONNE: return 60.0;
    case nr::ERDE: return 14.0;
    case nr::SATURN: return 7.0;
    default: return 5.0;
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Fenster und Eingabe
// ---------------------------------------------------------------------------

Applikation::Applikation(int b, int h, const char* titel, const Startoptionen& opt)
    : breite(b), hoehe(h), optionen(opt) {
    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW konnte nicht initialisiert werden.\n");
        return;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);   // fuer macOS
    glfwWindowHint(GLFW_SAMPLES, 4);
    if (!optionen.bildDatei.empty()) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    fenster = glfwCreateWindow(breite, hoehe, titel, nullptr, nullptr);
    if (!fenster) {
        std::fprintf(stderr, "Fenster mit OpenGL 3.3 konnte nicht erzeugt werden.\n");
        return;
    }
    glfwMakeContextCurrent(fenster);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(fenster, this);
    glfwSetKeyCallback(fenster, tasteCallback);
    glfwSetMouseButtonCallback(fenster, mausknopfCallback);
    glfwSetCursorPosCallback(fenster, mausbewegungCallback);
    glfwSetScrollCallback(fenster, scrollCallback);
    glfwSetFramebufferSizeCallback(fenster, groesseCallback);
    glfwGetFramebufferSize(fenster, &breite, &hoehe);
}

Applikation::~Applikation() {
    if (fenster) glfwDestroyWindow(fenster);
    glfwTerminate();
}

void Applikation::groesseCallback(GLFWwindow* w, int b, int h) {
    auto* app = static_cast<Applikation*>(glfwGetWindowUserPointer(w));
    app->breite = b;
    app->hoehe = h;
}

void Applikation::tasteCallback(GLFWwindow* w, int t, int, int aktion, int mods) {
    if (aktion == GLFW_PRESS || aktion == GLFW_REPEAT)
        static_cast<Applikation*>(glfwGetWindowUserPointer(w))->taste(t, mods);
}

void Applikation::mausknopfCallback(GLFWwindow* w, int knopf, int aktion, int) {
    auto* app = static_cast<Applikation*>(glfwGetWindowUserPointer(w));
    if (knopf == GLFW_MOUSE_BUTTON_LEFT) {
        app->mausGedrueckt = aktion == GLFW_PRESS;
        glfwGetCursorPos(w, &app->mausX, &app->mausY);
    }
}

void Applikation::mausbewegungCallback(GLFWwindow* w, double x, double y) {
    auto* app = static_cast<Applikation*>(glfwGetWindowUserPointer(w));
    if (app->mausGedrueckt) {
        app->gier -= (x - app->mausX) * 0.005;
        app->nick = std::clamp(app->nick + (y - app->mausY) * 0.005, -1.55, 1.55);
    }
    app->mausX = x;
    app->mausY = y;
}

void Applikation::scrollCallback(GLFWwindow* w, double, double dy) {
    auto* app = static_cast<Applikation*>(glfwGetWindowUserPointer(w));
    app->abstandRadien *= std::pow(0.88, dy);
}

void Applikation::taste(int t, int mods) {
    if (t >= GLFW_KEY_0 && t <= GLFW_KEY_9) { setzeFokus(t - GLFW_KEY_0); return; }
    switch (t) {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(fenster, GLFW_TRUE); break;
    case GLFW_KEY_TAB: {
        int n = static_cast<int>(koerper.size());
        setzeFokus((fokus + ((mods & GLFW_MOD_SHIFT) ? n - 1 : 1)) % n);
        break;
    }
    case GLFW_KEY_SPACE: pausiert = !pausiert; break;
    case GLFW_KEY_UP: case GLFW_KEY_KP_ADD: tempoStufe = std::min(tempoStufe + 1, TEMPO_ANZAHL - 1); break;
    case GLFW_KEY_DOWN: case GLFW_KEY_KP_SUBTRACT: tempoStufe = std::max(tempoStufe - 1, 0); break;
    case GLFW_KEY_LEFT: gier += 0.05; break;
    case GLFW_KEY_RIGHT: gier -= 0.05; break;
    case GLFW_KEY_W: abstandRadien *= 0.9; break;
    case GLFW_KEY_S: abstandRadien /= 0.9; break;
    case GLFW_KEY_R: rueckwaerts = !rueckwaerts; break;
    case GLFW_KEY_J: jd = eph::julianischesDatumJetzt(); break;
    case GLFW_KEY_M: echterMassstab = !echterMassstab; setzeMassstab(); break;
    case GLFW_KEY_O: bahnenSichtbar = !bahnenSichtbar; break;
    case GLFW_KEY_L: lichtAbfall = !lichtAbfall; break;
    case GLFW_KEY_A: restlicht = !restlicht; break;
    case GLFW_KEY_P: {
        int j, mo, tg, h, mi;
        eph::kalenderdatum(jd, j, mo, tg, h, mi);
        char name[64];
        std::snprintf(name, sizeof(name), "planetensystem_%04d-%02d-%02d_%02d%02d.png", j, mo, tg, h, mi);
        speichereBild(name);
        break;
    }
    default: break;
    }
    titelZeit = 0.0;
}

// ---------------------------------------------------------------------------
// Initialisierung
// ---------------------------------------------------------------------------

bool Applikation::initialisiereGrafik() {
    progPlanet = LoadShaders(SHADER_DIR "/koerper.vert", SHADER_DIR "/planet.frag");
    progSonne = LoadShaders(SHADER_DIR "/koerper.vert", SHADER_DIR "/sonne.frag");
    progRing = LoadShaders(SHADER_DIR "/ring.vert", SHADER_DIR "/ring.frag");
    progGlow = LoadShaders(SHADER_DIR "/glow.vert", SHADER_DIR "/glow.frag");
    progLinie = LoadShaders(SHADER_DIR "/linie.vert", SHADER_DIR "/linie.frag");
    progSterne = LoadShaders(SHADER_DIR "/sterne.vert", SHADER_DIR "/sterne.frag");
    if (!progPlanet || !progSonne || !progRing || !progGlow || !progLinie || !progSterne) return false;

    kugel = erzeugeKugel(192, 96);
    ring = erzeugeRing(512, 74658.0f / 60268.0f, 140330.0f / 60268.0f);
    quad = erzeugeQuad();
    erzeugeSterne();

    glGenVertexArrays(1, &linienVao);
    glBindVertexArray(linienVao);
    glGenBuffers(1, &linienVbo);
    glBindBuffer(GL_ARRAY_BUFFER, linienVbo);
    glBufferData(GL_ARRAY_BUFFER, koerper.size() * (BAHN_PUNKTE + 2) * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindVertexArray(0);

    for (auto& k : koerper) k.textur = loadBMP_custom(k.texturDatei.c_str(), k.texturGedreht);
    return true;
}

// Zufaellige Hintergrundsterne, dazu ein dichteres Band entlang der Ebene der Milchstrasse.
// Lage des galaktischen Nordpols (J2000): RA 192.85948 Grad, Dek 27.12825 Grad.
void Applikation::erzeugeSterne() {
    std::mt19937 zufall(20230127u);
    std::uniform_real_distribution<float> gleich(0.0f, 1.0f);
    std::normal_distribution<float> normal(0.0f, 1.0f);

    const glm::vec3 farben[] = {
        {0.72f, 0.82f, 1.00f}, {0.88f, 0.92f, 1.00f}, {1.00f, 1.00f, 1.00f},
        {1.00f, 0.94f, 0.82f}, {1.00f, 0.84f, 0.66f}, {1.00f, 0.72f, 0.55f},
    };
    const float gewichte[] = {0.08f, 0.17f, 0.25f, 0.22f, 0.18f, 0.10f};

    glm::dmat3 galaxis = eph::rotationKoerper(192.85948, 27.12825, 0.0);
    std::vector<float> daten;
    auto stern = [&](glm::vec3 richtung, float hell) {
        float w = gleich(zufall), summe = 0.0f;
        int f = 0;
        while (f < 5 && (summe += gewichte[f]) < w) ++f;
        glm::vec3 c = farben[f] * hell;
        float groesse = 1.0f + 2.2f * hell * hell;
        daten.insert(daten.end(), {richtung.x, richtung.y, richtung.z, c.r, c.g, c.b, groesse});
    };
    for (int i = 0; i < 4500; ++i) {
        glm::vec3 r(normal(zufall), normal(zufall), normal(zufall));
        stern(glm::normalize(r), 0.12f + 0.88f * std::pow(gleich(zufall), 9.0f));
    }
    for (int i = 0; i < 9000; ++i) {
        float laenge = gleich(zufall) * 6.2831853f;
        float breite = normal(zufall) * 0.09f;
        glm::dvec3 lokal(std::cos(breite) * std::cos(laenge), std::cos(breite) * std::sin(laenge), std::sin(breite));
        stern(glm::vec3(galaxis * lokal), 0.05f + 0.25f * std::pow(gleich(zufall), 6.0f));
    }
    sterneAnzahl = static_cast<GLsizei>(daten.size() / 7);

    glGenVertexArrays(1, &sterneVao);
    glBindVertexArray(sterneVao);
    glGenBuffers(1, &sterneVbo);
    glBindBuffer(GL_ARRAY_BUFFER, sterneVbo);
    glBufferData(GL_ARRAY_BUFFER, daten.size() * sizeof(float), daten.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
    glBindVertexArray(0);
}

// ---------------------------------------------------------------------------
// Simulation und Kamera
// ---------------------------------------------------------------------------

void Applikation::setzeMassstab() {
    for (auto& k : koerper) {
        k.skalierung = echterMassstab ? 1.0 : (k.art == KoerperArt::Stern ? FAKTOR_SONNE : FAKTOR_PLANETEN);
        k.radiusSzene = k.radiusKm * k.skalierung / KM_PRO_EINHEIT;
    }
}

double Applikation::mondAbstandFaktor() const {
    return echterMassstab ? 1.0 : std::sqrt(FAKTOR_PLANETEN);
}

void Applikation::aktualisiereKoerper() {
    for (auto& k : koerper) k.aktualisiere(jd, koerper, mondAbstandFaktor());
}

void Applikation::setzeFokus(int index) {
    if (index < 0 || index >= static_cast<int>(koerper.size()) || index == fokus) return;
    fokusVorher = fokus;
    fokus = index;
    uebergang = 0.0;
    // aktuellen Abstand merken, damit die Kamerafahrt weich bleibt
    abstandVorher = glm::length(kameraPosition - fokusPunkt);
    abstandRadien = startAbstand(index);
}

void Applikation::aktualisiereKamera(double dt) {
    const Universumskoerper& ziel = koerper[fokus];
    abstandRadien = std::clamp(abstandRadien, 1.08, 3.0e4 / ziel.radiusSzene);
    double abstand = abstandRadien * ziel.radiusSzene;

    if (uebergang < 1.0) {
        uebergang = std::min(1.0, uebergang + dt / 1.5);
        double s = weich(uebergang);
        fokusPunkt = glm::mix(koerper[fokusVorher].position, ziel.position, s);
        abstand = std::exp(glm::mix(std::log(abstandVorher), std::log(abstand), s));
    } else {
        fokusPunkt = ziel.position;
    }
    glm::dvec3 richtung(std::cos(nick) * std::sin(gier), std::sin(nick), std::cos(nick) * std::cos(gier));
    kameraPosition = fokusPunkt + richtung * abstand;

    // Die Belichtung passt sich wie bei einer Kamera der Helligkeit des Fokuskoerpers an
    double rAE = 1.0;
    if (fokus != nr::SONNE) rAE = glm::length(ziel.position) / AE;
    double zielBelichtung = lichtAbfall ? rAE * rAE : 1.0;
    double a = 1.0 - std::exp(-dt * 3.0);
    belichtung = std::exp(glm::mix(std::log(belichtung), std::log(zielBelichtung), a));
}

float Applikation::bestrahlung(const Universumskoerper& k) const {
    if (!lichtAbfall) return VERSTAERKUNG;
    const double rAE = glm::length(k.position - koerper[nr::SONNE].position) / AE;
    return VERSTAERKUNG * static_cast<float>(belichtung / (rAE * rAE));
}

// ---------------------------------------------------------------------------
// Zeichnen
// ---------------------------------------------------------------------------

void Applikation::zeichneKoerper(const Universumskoerper& k, const glm::mat4& vp) {
    const glm::dvec3 relativ = k.position - kameraPosition;
    const double r = k.radiusSzene;
    glm::dmat4 modell = glm::translate(glm::dmat4(1.0), relativ) * glm::dmat4(k.orientierung) *
                        glm::scale(glm::dmat4(1.0), glm::dvec3(r, r, r * (1.0 - k.abplattung)));
    glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(glm::dmat3(modell))));

    const bool istSonne = k.art == KoerperArt::Stern;
    GLuint p = istSonne ? progSonne : progPlanet;
    glUseProgram(p);
    glUniformMatrix4fv(ort(p, "uModell"), 1, GL_FALSE, glm::value_ptr(glm::mat4(modell)));
    glUniformMatrix3fv(ort(p, "uNormalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniformMatrix4fv(ort(p, "uAnsichtProjektion"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniform1f(ort(p, "uLogFaktor"), logFaktor());
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, k.textur);
    glUniform1i(ort(p, "uTextur"), 0);

    if (!istSonne) {
        const Universumskoerper& sonne = koerper[nr::SONNE];
        glUniform3fv(ort(p, "uSonnePosition"), 1, glm::value_ptr(alsFloat(sonne.position - kameraPosition)));
        // Die Lichtquelle hat immer den echten Sonnenradius, damit Halbschatten stimmen
        glUniform1f(ort(p, "uSonneRadius"), static_cast<float>(sonne.radiusKm / KM_PRO_EINHEIT));
        glUniform1f(ort(p, "uBestrahlung"), bestrahlung(k));
        glUniform1f(ort(p, "uRestlicht"), restlicht ? 0.03f : 0.0f);
        glUniform1f(ort(p, "uEntsaettigung"), k.entsaettigung);
        glUniform1f(ort(p, "uHelligkeit"), k.helligkeit);
        glUniform3fv(ort(p, "uFarbton"), 1, glm::value_ptr(k.farbton));
        glUniform4fv(ort(p, "uWolken"), 1, glm::value_ptr(k.wolken));
        glUniform3fv(ort(p, "uAtmosphaereFarbe"), 1, glm::value_ptr(k.atmosphaereFarbe));
        glUniform1f(ort(p, "uAtmosphaereStaerke"), k.atmosphaereStaerke);
        glUniform1i(ort(p, "uOzeanGlanz"), k.ozeanGlanz ? 1 : 0);

        // Koerper, die Schatten auf diesen werfen koennen (Sonnen- und Mondfinsternisse)
        std::vector<glm::vec4> verdecker;
        std::vector<int> mitAtmosphaere;
        auto fuegeHinzu = [&](int i) {
            const auto& v = koerper[i];
            verdecker.emplace_back(alsFloat(v.position - kameraPosition), static_cast<float>(v.radiusSzene));
            mitAtmosphaere.push_back(v.hatAtmosphaere ? 1 : 0);
        };
        if (&k == &koerper[nr::ERDE]) fuegeHinzu(nr::MOND);
        if (&k == &koerper[nr::MOND]) fuegeHinzu(nr::ERDE);
        glUniform1i(ort(p, "uAnzahlVerdecker"), static_cast<GLint>(verdecker.size()));
        if (!verdecker.empty()) {
            glUniform4fv(ort(p, "uVerdecker"), static_cast<GLsizei>(verdecker.size()), glm::value_ptr(verdecker[0]));
            glUniform1iv(ort(p, "uVerdeckerAtmosphaere"), static_cast<GLsizei>(mitAtmosphaere.size()), mitAtmosphaere.data());
        }

        glUniform1i(ort(p, "uHatRinge"), k.hatRinge ? 1 : 0);
        if (k.hatRinge) {
            glUniform3fv(ort(p, "uRingMitte"), 1, glm::value_ptr(alsFloat(relativ)));
            glUniform3fv(ort(p, "uRingNormale"), 1, glm::value_ptr(alsFloat(k.mittlererPol())));
            glUniform1f(ort(p, "uPlanetRadius"), static_cast<float>(r));
        }
    }
    kugel.zeichne();
}

void Applikation::zeichneRinge(const Universumskoerper& k, const glm::mat4& vp) {
    const glm::dvec3 relativ = k.position - kameraPosition;
    const double r = k.radiusSzene;
    glm::dmat4 modell = glm::translate(glm::dmat4(1.0), relativ) * glm::dmat4(k.orientierung) *
                        glm::scale(glm::dmat4(1.0), glm::dvec3(r));
    const Universumskoerper& sonne = koerper[nr::SONNE];
    // mittlerer Radius des abgeplatteten Planeten fuer den Schattenwurf
    const float mittlererRadius = static_cast<float>(r * (1.0 - k.abplattung / 3.0));

    glUseProgram(progRing);
    glUniformMatrix4fv(ort(progRing, "uModell"), 1, GL_FALSE, glm::value_ptr(glm::mat4(modell)));
    glUniformMatrix4fv(ort(progRing, "uAnsichtProjektion"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniform3fv(ort(progRing, "uSonnePosition"), 1, glm::value_ptr(alsFloat(sonne.position - kameraPosition)));
    glUniform1f(ort(progRing, "uSonneRadius"), static_cast<float>(sonne.radiusKm / KM_PRO_EINHEIT));
    glUniform3fv(ort(progRing, "uRingNormale"), 1, glm::value_ptr(alsFloat(k.mittlererPol())));
    glUniform4f(ort(progRing, "uPlanet"), float(relativ.x), float(relativ.y), float(relativ.z), mittlererRadius);
    glUniform1f(ort(progRing, "uBestrahlung"), bestrahlung(k));
    glUniform1f(ort(progRing, "uRestlicht"), restlicht ? 0.03f : 0.0f);
    glUniform1f(ort(progRing, "uLogFaktor"), logFaktor());
    ring.zeichne();
}

void Applikation::zeichneGlow(const glm::mat4& vp, const glm::mat3& drehung) {
    const Universumskoerper& sonne = koerper[nr::SONNE];
    const float groesse = static_cast<float>(sonne.radiusSzene * 10.0);
    // Zeilen der Ansichtsdrehung = Kameraachsen in Weltkoordinaten
    glm::vec3 rechts(drehung[0][0], drehung[1][0], drehung[2][0]);
    glm::vec3 oben(drehung[0][1], drehung[1][1], drehung[2][1]);
    glUseProgram(progGlow);
    glUniform3fv(ort(progGlow, "uMitte"), 1, glm::value_ptr(alsFloat(sonne.position - kameraPosition)));
    glUniform3fv(ort(progGlow, "uRechts"), 1, glm::value_ptr(rechts));
    glUniform3fv(ort(progGlow, "uOben"), 1, glm::value_ptr(oben));
    glUniform1f(ort(progGlow, "uGroesse"), groesse);
    glUniform1f(ort(progGlow, "uSonneAnteil"), 0.1f);
    glUniformMatrix4fv(ort(progGlow, "uAnsichtProjektion"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniform1f(ort(progGlow, "uLogFaktor"), logFaktor());
    quad.zeichne();
}

void Applikation::zeichneBahnen(const glm::mat4& vp) {
    const double T = (jd - eph::J2000) / 36525.0;
    std::vector<glm::vec3> punkte;
    std::vector<int> start;
    punkte.reserve(koerper.size() * (BAHN_PUNKTE + 2));

    for (const auto& k : koerper) {
        start.push_back(static_cast<int>(punkte.size()));
        if (k.art == KoerperArt::Stern) continue;
        for (int i = 0; i <= BAHN_PUNKTE; ++i) {
            double E = 2.0 * eph::PI * i / BAHN_PUNKTE;
            glm::dvec3 q = eph::ekliptikZuSzene(eph::bahnpunktEkliptik(k.bahn, T, E));
            glm::dvec3 welt;
            if (k.art == KoerperArt::Mond) {
                const auto& zk = koerper[k.zentralkoerper];
                double d = glm::length(q);
                welt = zk.position + q / d * (zk.radiusSzene + (d - zk.radiusKm) * mondAbstandFaktor() / KM_PRO_EINHEIT);
            } else {
                welt = q * AE;
            }
            punkte.push_back(alsFloat(welt - kameraPosition));
        }
    }
    const int markenStart = static_cast<int>(punkte.size());
    for (const auto& k : koerper) punkte.push_back(alsFloat(k.position - kameraPosition));

    glBindBuffer(GL_ARRAY_BUFFER, linienVbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, punkte.size() * sizeof(glm::vec3), punkte.data());

    glUseProgram(progLinie);
    glUniformMatrix4fv(ort(progLinie, "uAnsichtProjektion"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniform1f(ort(progLinie, "uLogFaktor"), logFaktor());
    glUniform1f(ort(progLinie, "uPunktGroesse"), 4.0f);
    glBindVertexArray(linienVao);
    for (size_t i = 0; i < koerper.size(); ++i) {
        if (koerper[i].art == KoerperArt::Stern) continue;
        glUniform4fv(ort(progLinie, "uFarbe"), 1, glm::value_ptr(glm::vec4(koerper[i].bahnFarbe * 0.45f, 0.5f)));
        glDrawArrays(GL_LINE_STRIP, start[i], BAHN_PUNKTE + 1);
    }
    for (size_t i = 1; i < koerper.size(); ++i) {
        glUniform4fv(ort(progLinie, "uFarbe"), 1, glm::value_ptr(glm::vec4(koerper[i].bahnFarbe, 0.9f)));
        glDrawArrays(GL_POINTS, markenStart + static_cast<int>(i), 1);
    }
}

void Applikation::zeichne() {
    glViewport(0, 0, breite, hoehe);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (breite == 0 || hoehe == 0) return;

    const float seitenverhaeltnis = static_cast<float>(breite) / static_cast<float>(hoehe);
    const glm::mat4 projektion = glm::perspective(glm::radians(SICHTFELD), seitenverhaeltnis, NAHE_EBENE, FERNE_EBENE);
    const glm::vec3 blick = alsFloat(glm::normalize(fokusPunkt - kameraPosition));
    const glm::mat4 ansicht = glm::lookAt(glm::vec3(0.0f), blick, glm::vec3(0, 1, 0));
    const glm::mat4 vp = projektion * ansicht;

    // 1. Sterne (unendlich fern, ohne Tiefe)
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glUseProgram(progSterne);
    glUniformMatrix4fv(ort(progSterne, "uDrehungProjektion"), 1, GL_FALSE,
                       glm::value_ptr(projektion * glm::mat4(glm::mat3(ansicht))));
    glBindVertexArray(sterneVao);
    glDrawArrays(GL_POINTS, 0, sterneAnzahl);

    // 2. Sonne, Planeten, Mond
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    for (const auto& k : koerper) zeichneKoerper(k, vp);
    glDisable(GL_CULL_FACE);

    // 3. Bahnen und Positionsmarken
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    if (bahnenSichtbar) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        zeichneBahnen(vp);
    }

    // 4. Ringe (vormultipliziertes Alpha)
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    for (const auto& k : koerper)
        if (k.hatRinge) zeichneRinge(k, vp);

    // 5. Lichthof der Sonne
    glBlendFunc(GL_ONE, GL_ONE);
    zeichneGlow(vp, glm::mat3(ansicht));

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
}

void Applikation::speichereBild(const std::string& pfad) {
    std::vector<unsigned char> pixel(size_t(breite) * hoehe * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, breite, hoehe, GL_RGB, GL_UNSIGNED_BYTE, pixel.data());
    stbi_flip_vertically_on_write(1);
    if (stbi_write_png(pfad.c_str(), breite, hoehe, 3, pixel.data(), breite * 3))
        std::printf("Bild gespeichert: %s\n", pfad.c_str());
    else
        std::fprintf(stderr, "Bild %s konnte nicht gespeichert werden.\n", pfad.c_str());
}

void Applikation::aktualisiereTitel() {
    int j, mo, t, h, mi;
    eph::kalenderdatum(jd, j, mo, t, h, mi);
    char text[256];
    std::snprintf(text, sizeof(text), "Planetensystem  |  %02d.%02d.%04d %02d:%02d UTC  |  %s%s  |  Fokus: %s  |  %s",
                  t, mo, j, h, mi, rueckwaerts ? "rueckwaerts " : "",
                  pausiert ? "angehalten" : TEMPI[tempoStufe].name, koerper[fokus].name.c_str(),
                  echterMassstab ? "echter Massstab" : "Planeten x200, Sonne x30, Abstaende echt");
    glfwSetWindowTitle(fenster, text);
}

// ---------------------------------------------------------------------------
// Hauptschleife
// ---------------------------------------------------------------------------

void Applikation::run() {
    if (!fenster) return;
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::fprintf(stderr, "OpenGL-Funktionen konnten nicht geladen werden.\n");
        return;
    }
    std::printf("OpenGL %s, %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    koerper = erzeugeSonnensystem();
    if (!initialisiereGrafik()) return;
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_PROGRAM_POINT_SIZE);

    jd = optionen.jd != 0.0 ? optionen.jd : eph::julianischesDatumJetzt();
    echterMassstab = optionen.echterMassstab;
    pausiert = optionen.pausiert;
    fokus = fokusVorher = std::clamp(optionen.fokus, 0, static_cast<int>(koerper.size()) - 1);
    abstandRadien = optionen.abstandRadien > 0.0 ? optionen.abstandRadien : startAbstand(fokus);
    setzeMassstab();
    aktualisiereKoerper();

    // Startansicht: Fokuskoerper schraeg von der Tagseite, damit die Tag-Nacht-Grenze zu sehen ist
    glm::dvec3 zurSonne = koerper[nr::SONNE].position - koerper[fokus].position;
    if (fokus == nr::SONNE) zurSonne = -koerper[nr::ERDE].position;
    gier = std::atan2(zurSonne.x, zurSonne.z) + optionen.winkelZurSonne * eph::GRAD;
    nick = optionen.nick * eph::GRAD;
    fokusPunkt = koerper[fokus].position;
    abstandVorher = abstandRadien * koerper[fokus].radiusSzene;

    if (!optionen.bildDatei.empty()) {
        // Einzelbild: Belichtung einschwingen lassen, zeichnen, speichern, beenden
        for (int i = 0; i < 60; ++i) aktualisiereKamera(0.1);
        zeichne();
        for (GLenum f = glGetError(); f != GL_NO_ERROR; f = glGetError())
            std::fprintf(stderr, "OpenGL-Fehler 0x%04X\n", f);
        speichereBild(optionen.bildDatei);
        return;
    }

    std::printf(
        "\nSteuerung:\n"
        "  Maus links ziehen   Kamera drehen        Mausrad, W/S   zoomen\n"
        "  0-9                 Sonne, Merkur ... Pluto\n"
        "  Tab / Umschalt+Tab  naechster / vorheriger Koerper (inkl. Mond)\n"
        "  Pfeil hoch/runter   Zeitraffer schneller/langsamer\n"
        "  Leertaste           Pause                R   Zeit rueckwaerts\n"
        "  J                   aktuelles Datum      M   echter Massstab ein/aus\n"
        "  O                   Bahnen ein/aus       L   Lichtabfall 1/r^2 ein/aus\n"
        "  A                   Restlicht fuer die Nachtseite      Esc  Ende\n\n");
    std::fflush(stdout);

    double letzteZeit = glfwGetTime();
    while (!glfwWindowShouldClose(fenster)) {
        glfwPollEvents();
        double jetzt = glfwGetTime();
        double dt = std::min(jetzt - letzteZeit, 0.1);
        letzteZeit = jetzt;

        if (!pausiert)
            jd += dt * TEMPI[tempoStufe].sekundenProSekunde / 86400.0 * (rueckwaerts ? -1.0 : 1.0);
        aktualisiereKoerper();
        aktualisiereKamera(dt);
        zeichne();

        titelZeit -= dt;
        if (titelZeit <= 0.0) {
            aktualisiereTitel();
            titelZeit = 0.25;
        }
        glfwSwapBuffers(fenster);
    }
}
