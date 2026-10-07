#include "sachovnice.h"
#include "figurka.h"
#include "kralovna.h"
#include "Vez.h"
#include "kun.h"
#include "strelec.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

int Sachovnice::odhadVymeny(const Tah& t)
{
    // Vstup je legalni tah z generatoru. Odhad slouzi jen k razeni.
    Figurka* puvodni = pozice[t.fromY][t.fromX];
    Figurka* obet = t.enPassant ? pozice[t.fromY][t.toX] : pozice[t.toY][t.toX];
    if (!obet && !t.promoce) return 0;
    double faze = fazeHry();
    auto cena = [faze](const Figurka* f) {
        return f ? int(std::lround(10 * f->hodnotaMaterialu(faze))) : 0;
    };
    Kralovna bilaDama(BILAF, false), cernaDama(CERNAF, false);
    std::unique_ptr<Figurka> promoce;
    if (t.promoce) {
        switch (t.promoceTyp) {
            case 1: promoce.reset(new Vez(puvodni->barva, false)); break;
            case 2: promoce.reset(new Kun(puvodni->barva, false)); break;
            case 3: promoce.reset(new Strelec(puvodni->barva, false)); break;
            default: promoce.reset(new Kralovna(puvodni->barva, false)); break;
        }
    }
    // Obnovi i brani en passant a vsechny odkryte rady, bez pohni/tahniZpet.
    struct Obnova {
        Sachovnice& s;
        Figurka* figurky[8][8];
        explicit Obnova(Sachovnice& s): s(s) { memcpy(figurky, s.pozice, sizeof(figurky)); }
        ~Obnova() { memcpy(s.pozice, figurky, sizeof(figurky)); }
    } obnova(*this);
    int zisk[64] = {};
    zisk[0] = cena(obet) + (promoce ? cena(promoce.get()) - cena(puvodni) : 0);
    pozice[t.fromY][t.fromX] = NULL;
    if (t.enPassant) pozice[t.fromY][t.toX] = NULL;
    pozice[t.toY][t.toX] = promoce ? promoce.get() : puvodni;
    int strana = 1 - puvodni->barva, hloubka = 0;
    while (hloubka < 63 && pozice[t.toY][t.toX]->kdoJsi() % 6 != 5) {
        int nejY = -1, nejX = -1, nejCena = 100000;
        Figurka* cil = pozice[t.toY][t.toX];
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            Figurka* f = pozice[y][x];
            if (!f || f->barva != strana || cena(f) >= nejCena ||
                !f->ohrozujePolicko(y, x, t.toY, t.toX, this)) continue;
            pozice[y][x] = NULL;
            pozice[t.toY][t.toX] = f;
            bool legalni = !jeSach(strana);
            pozice[y][x] = f;
            pozice[t.toY][t.toX] = cil;
            if (legalni) { nejY = y; nejX = x; nejCena = cena(f); }
        }
        if (nejY < 0) break;
        Figurka* bere = pozice[nejY][nejX];
        Figurka* poTahu = bere;
        if (bere->kdoJsi() % 6 == 0 && (t.toY == 0 || t.toY == 7))
            poTahu = strana == BILAF ? &bilaDama : &cernaDama;
        ++hloubka;
        zisk[hloubka] = cena(cil) + cena(poTahu) - cena(bere) - zisk[hloubka - 1];
        pozice[nejY][nejX] = NULL;
        pozice[t.toY][t.toX] = poTahu;
        strana = 1 - strana;
    }
    // Kazda strana muze v materialnim modelu dalsi vymenu odmitnout.
    while (hloubka > 0) {
        zisk[hloubka - 1] = std::min(zisk[hloubka - 1], -zisk[hloubka]);
        --hloubka;
    }
    return zisk[0];
}
