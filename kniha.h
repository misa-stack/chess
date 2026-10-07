#ifndef KNIHA_H
#define KNIHA_H
#include <vector>
#include <string>
#include <cstddef>

class Sachovnice;
struct Tah;

struct VariantaKnihy {
    const char* jmeno;
    const char* tahy;
};

// Poradi urcuje prednost, hodnoty figurek do knihy nepatri.
const std::vector<VariantaKnihy>& variantyKnihy();

struct LichessVarianta {
    const char* eco;
    const char* jmeno;
    const char* tahy;
    const char* fen;
};
const LichessVarianta* variantyLichess(size_t& pocet);
std::string klicOteviraciKnihy(const Sachovnice& s);
std::vector<Tah> tahyLichess(const Sachovnice& s);

#endif
