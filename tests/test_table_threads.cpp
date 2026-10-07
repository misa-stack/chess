#include "tabulka.h"
#include <thread>
#include <atomic>
#include <cstdio>

static Hashtable zaznam(Uint64 klic, int hodnota)
{
    Hashtable t;
    t.tahHash = klic; t.hodnota = hodnota;
    t.hloubka = 5; t.typ = 0;
    t.fromX = hodnota % 8; t.toY = (hodnota / 8) % 8;
    return t;
}

int main()
{
    TranspozicniTabulka tabulka(1);
    std::atomic<bool> chyba(false);
    std::vector<std::thread> vlakna;
    // Ruzne kosiky: soubezny zapis ani starnuti nesmi poskodit zaznam.
    for (unsigned t = 0; t < 8; ++t) vlakna.emplace_back([&, t]() {
        for (int i = 0; i < 2000; ++i) {
            Uint64 klic = 1 + t * 64 + i % 64;
            tabulka.uloz(zaznam(klic, i));
            Hashtable nacteny;
            if (!tabulka.najdi(klic, nacteny) || nacteny.hodnota != i ||
                nacteny.fromX != i % 8 || nacteny.toY != (i / 8) % 8) chyba = true;
            if (i % 50 == 0) tabulka.novaGenerace();
        }
    });
    for (auto& v : vlakna) v.join();
    vlakna.clear();
    // Zamerne kolize a soubezny reset: miss je povolen, roztrzeny zaznam ne.
    for (unsigned t = 0; t < 8; ++t) vlakna.emplace_back([&, t]() {
        for (int i = 0; i < 5000; ++i) {
            Uint64 klic = (Uint64(t + 1) << 32) | 7;
            tabulka.uloz(zaznam(klic, i));
            Hashtable nacteny;
            if (tabulka.najdi(klic, nacteny) && (nacteny.tahHash != klic ||
                nacteny.fromX != nacteny.hodnota % 8 || nacteny.toY != (nacteny.hodnota / 8) % 8)) chyba = true;
        }
    });
    for (int i = 0; i < 20; ++i) { tabulka.vymaz(); tabulka.novaGenerace(); }
    for (auto& v : vlakna) v.join();
    tabulka.vymaz();
    Hashtable nacteny;
    if (tabulka.najdi((Uint64(1) << 32) | 7, nacteny)) chyba = true;
    if (chyba) { fprintf(stderr, "CHYBA: soubezny pristup k TT\n"); return 1; }
    printf("TT OK: 8 pracovniku, 56000 zapisu/cteni, kolize, starnuti a soubezny reset\n");
}
