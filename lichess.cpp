#include "kniha.h"
#include "sachovnice.h"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace {
struct PoziceLichess {
    const char* klic;
    unsigned zacatek, pocet;
};
#include "data/lichess-openings/lines.inc"
#include "data/lichess-openings/index.inc"
}

const LichessVarianta* variantyLichess(size_t& pocet)
{
    pocet = sizeof(lichessLinie) / sizeof(lichessLinie[0]);
    return lichessLinie;
}

std::vector<Tah> tahyLichess(const Sachovnice& s)
{
    const std::string klic = klicOteviraciKnihy(s);
    const auto konec = std::end(lichessPozice);
    const auto p = std::lower_bound(std::begin(lichessPozice), konec, klic,
        [](const PoziceLichess& pozice, const std::string& hledany) { return pozice.klic < hledany; });
    std::vector<Tah> tahy;
    if (p == konec || p->klic != klic) return tahy;
    tahy.reserve(p->pocet);
    for (unsigned i = 0; i < p->pocet; ++i) {
        unsigned kod = lichessTahy[p->zacatek + i];
        Tah t = {};
        t.fromX = kod & 7; t.fromY = (kod >> 3) & 7;
        t.toX = (kod >> 6) & 7; t.toY = (kod >> 9) & 7;
        t.promoce = (kod >> 12) != 0;
        t.promoceTyp = t.promoce ? kod >> 12 : 4;
        tahy.push_back(t);
    }
    return tahy;
}
