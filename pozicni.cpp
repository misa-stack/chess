#include "sachovnice.h"
#include "figurka.h"
#include <algorithm>

namespace {
bool naDesce(int y, int x)
{
    return y >= 0 && y < 8 && x >= 0 && x < 8;
}
}

// Stejne jednotky jako hodnotaFigurky: pesak v zahajeni = 10.
// Pouze geometrie pozice, bez generovani tahu, alokaci a zmen stavu desky.
double Sachovnice::pozicniHodnoceni(double faze) const
{
    bool utokPesaku[2][8][8] = {};
    int stred[2][8][8] = {};
    double blokovaniPesaci[2][2] = {}; // barva hrace a barva pole
    double skore[2] = {};
    int kralY[2] = {-1, -1}, kralX[2] = {-1, -1};
    int utocnici[2] = {}, tlak[2] = {};
    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
        const Figurka* f = pozice[y][x];
        if (f && f->kdoJsi() % 6 == 5) {
            kralY[f->barva] = y;
            kralX[f->barva] = x;
        }
    }

    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
        const Figurka* f = pozice[y][x];
        if (!f || f->kdoJsi() % 6 != 0) continue;
        int barva = f->barva;
        int pred = y + (barva == BILAF ? -1 : 1);
        for (int dx : {-1, 1}) {
            if (!naDesce(pred, x + dx)) continue;
            utokPesaku[barva][pred][x + dx] = true;
            ++stred[barva][pred][x + dx];
        }
        if (naDesce(pred, x) && pozice[pred][x] && pozice[pred][x]->kdoJsi() % 6 == 0)
            blokovaniPesaci[barva][(y + x) % 2] += (x >= 2 && x <= 5) ? 2.0 : 1.0;
    }

    static const int skoky[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2},
        {1,-2}, {1,2}, {2,-1}, {2,1}};
    static const int diagonaly[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    static const int spojeni[2][2] = {{0,1}, {1,0}};

    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
        const Figurka* f = pozice[y][x];
        if (!f) continue;
        int barva = f->barva, typ = f->kdoJsi() % 6;
        // Odmena za souhru u ciziho krale. Samotna dama bonus nedostane.
        // Geometrie respektuje blokady; figurka napadena pesakem se nepocita.
        if (faze > 0 && typ >= 1 && typ <= 4 && kralY[1 - barva] >= 0 &&
            !utokPesaku[1 - barva][y][x]) {
            int zasahy = 0;
            int ky = kralY[1 - barva], kx = kralX[1 - barva];
            for (int r = ky - 1; r <= ky + 1; ++r)
                for (int c = kx - 1; c <= kx + 1; ++c) {
                    if (!naDesce(r, c) || (pozice[r][c] && pozice[r][c]->barva == barva)) continue;
                    if (f->ohrozujePolicko(y, x, r, c, this)) ++zasahy;
                }
            if (zasahy) {
                ++utocnici[barva];
                tlak[barva] += std::min(3, zasahy) * (typ == 4 ? 3 : typ == 1 ? 2 : 1);
            }
        }
        if (typ == 2 || typ == 3) {
            int dostupna = 0;
            auto zapocti = [&](int r, int c) {
                if (!naDesce(r, c)) return;
                ++stred[barva][r][c]; // vcetne kryti vlastnich figurek
                const Figurka* cil = pozice[r][c];
                if ((!cil || (cil->barva != barva && cil->kdoJsi() % 6 != 5)) &&
                    !utokPesaku[1 - barva][r][c]) ++dostupna;
            };
            if (typ == 2) {
                for (const auto& skok : skoky) zapocti(y + skok[0], x + skok[1]);
                skore[barva] += (dostupna - 4) * (0.45 * faze + 0.25 * (1.0 - faze));
            } else {
                for (const auto& smer : diagonaly)
                    for (int r = y + smer[0], c = x + smer[1]; naDesce(r, c);
                         r += smer[0], c += smer[1]) {
                        zapocti(r, c);
                        if (pozice[r][c]) break; // zadne utoky skrz blokujici figurku
                    }
                skore[barva] += (dostupna - 6) * (0.40 * faze + 0.35 * (1.0 - faze));
                skore[barva] -= blokovaniPesaci[barva][(y + x) % 2] *
                    (0.35 * faze + 0.20 * (1.0 - faze));
            }
        } else if (typ == 1) {
            // Kazdou viditelnou dvojici vezi zapocteme jen jednou.
            for (const auto& smer : spojeni)
                for (int r = y + smer[0], c = x + smer[1]; naDesce(r, c);
                     r += smer[0], c += smer[1]) {
                    const Figurka* cil = pozice[r][c];
                    if (!cil) continue;
                    if (cil->barva == barva && cil->kdoJsi() % 6 == 1)
                        skore[barva] += 0.8 * faze + 1.2 * (1.0 - faze);
                    break;
                }
        }
    }

    // Kontrola d4/e4/d5/e5 pesaky a lehkymi figurkami, se stropem na poli.
    for (int barva = BILAF; barva <= CERNAF; ++barva)
        for (int y = 3; y <= 4; ++y) for (int x = 3; x <= 4; ++x)
            skore[barva] += std::min(2, stred[barva][y][x]) *
                (0.4 * faze + 0.1 * (1.0 - faze));
    for (int barva = BILAF; barva <= CERNAF; ++barva)
        if (utocnici[barva] >= 2)
            skore[barva] += std::min(8.0, 0.30 * tlak[barva] * std::min(4, utocnici[barva])) * faze;
    return skore[BILAF] - skore[CERNAF];
}
