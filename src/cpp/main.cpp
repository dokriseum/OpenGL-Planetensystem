#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "Applikation.h"

namespace {

// Gregorianisches Datum (UTC) -> julianisches Datum, nach Meeus
double julianischesDatum(int jahr, int monat, double tag) {
    if (monat <= 2) { jahr -= 1; monat += 12; }
    int a = jahr / 100;
    int b = 2 - a + a / 4;
    return std::floor(365.25 * (jahr + 4716)) + std::floor(30.6001 * (monat + 1)) + tag + b - 1524.5;
}

bool leseDatum(const char* text, double& jd) {
    int j = 0, mo = 0, t = 0, h = 0, mi = 0;
    int n = std::sscanf(text, "%d-%d-%dT%d:%d", &j, &mo, &t, &h, &mi);
    if (n < 3) n = std::sscanf(text, "%d-%d-%d %d:%d", &j, &mo, &t, &h, &mi);
    if (n < 3 || mo < 1 || mo > 12 || t < 1 || t > 31) return false;
    jd = julianischesDatum(j, mo, t + (h + mi / 60.0) / 24.0);
    return true;
}

bool gleichOhneGross(const char* a, const char* b) {
    for (; *a && *b; ++a, ++b)
        if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) return false;
    return *a == *b;
}

int leseFokus(const char* text) {
    const char* namen[] = {"sonne", "merkur", "venus", "erde", "mars", "jupiter",
                           "saturn", "uranus", "neptun", "pluto", "mond"};
    for (int i = 0; i < 11; ++i)
        if (gleichOhneGross(text, namen[i])) return i;
    return std::atoi(text);
}

void hilfe() {
    std::printf(
        "Aufruf: Planetensystem [Optionen]\n"
        "  --datum JJJJ-MM-TT[THH:MM]  Startzeitpunkt in UTC (Vorgabe: jetzt)\n"
        "  --fokus NAME|NR             sonne, merkur, ..., pluto, mond oder 0-10\n"
        "  --abstand R                 Kameraabstand in Radien des Fokuskoerpers\n"
        "  --winkel GRAD               Winkel zwischen Kamera und Sonne, vom Fokus aus gesehen\n"
        "  --hoehe GRAD                Kamerahoehe ueber der Ekliptik\n"
        "  --echt                      echter Massstab\n"
        "  --pause                     Zeit angehalten starten\n"
        "  --bild DATEI.png            ein Bild rendern, speichern und beenden\n");
}

} // namespace

int main(int argc, char** argv) {
    Startoptionen opt;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        bool wert = i + 1 < argc;
        if (a == "--datum" && wert) {
            if (!leseDatum(argv[++i], opt.jd)) { std::fprintf(stderr, "Datum nicht lesbar: %s\n", argv[i]); return 1; }
        } else if (a == "--fokus" && wert) opt.fokus = leseFokus(argv[++i]);
        else if (a == "--abstand" && wert) opt.abstandRadien = std::atof(argv[++i]);
        else if (a == "--winkel" && wert) opt.winkelZurSonne = std::atof(argv[++i]);
        else if (a == "--hoehe" && wert) opt.nick = std::atof(argv[++i]);
        else if (a == "--echt") opt.echterMassstab = true;
        else if (a == "--pause") opt.pausiert = true;
        else if (a == "--bild" && wert) opt.bildDatei = argv[++i];
        else { hilfe(); return a == "--hilfe" || a == "-h" ? 0 : 1; }
    }
    Applikation app(1280, 720, "Planetensystem", opt);
    app.run();
    return 0;
}
