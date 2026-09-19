#include "sachovnice.h"
#include "figurka.h"
#include <map>
#include <string>
#include <sstream>
#include <stdexcept>

static std::string klicKnihy(const Sachovnice& s)
{
    std::string klic;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
        klic += s.pozice[y][x] ? char('a' + s.pozice[y][x]->kdoJsi()) : '.';
    klic += char('a' + s.barvicka);
    klic += char('a' + s.pravaRosady());
    klic += char('a' + s.enPassantX + 1);
    klic += char('a' + s.enPassantY + 1);
    return klic;
}

bool Sachovnice::tahZOteviraciKnihy(Tah& tah) const
{
    // Overene legalni vyvojove varianty. Poradi urcuje prednost pri shode.
    static const std::map<std::string, Tah> kniha = []() {
        const char* varianty[] = {
            "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8", // italska
            "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6", // sicilska
            "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7", // spanelska
            "e2e4 e7e5 b1c3 g8f6 f1c4 f8c5 d2d3 d7d6", // videnska
            "e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7", // francouzska
            "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5", // Caro-Kann
            "e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5", // ruska
            "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8", // damin gambit
            "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 g1f3 b8c6 c2c3 e7e6", // londyn
            "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5", // Nimcovicova
            "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8", // kralovska indicka
            "c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 d7d5", // anglicka
            "g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3 f8e7" // transpozice
        };
        std::map<std::string, Tah> vysledek;
        Sachovnice s(false);
        for (const char* varianta : varianty) {
            s.reset();
            std::istringstream vstup(varianta);
            std::string zapis;
            while (vstup >> zapis) {
                bool nalezen = false;
                for (const Tah& t : s.generujTahy(s.barvicka)) {
                    if (t.fromX != zapis[0] - 'a' || t.fromY != '8' - zapis[1] ||
                        t.toX != zapis[2] - 'a' || t.toY != '8' - zapis[3]) continue;
                    vysledek.emplace(klicKnihy(s), t);
                    s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
                    nalezen = true;
                    break;
                }
                if (!nalezen) throw std::logic_error("Nelegalni tah v oteviraci knize");
            }
        }
        return vysledek;
    }();
    auto nalezen = kniha.find(klicKnihy(*this));
    if (nalezen == kniha.end()) return false;
    tah = nalezen->second;
    return true;
}
