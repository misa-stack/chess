#include "tabulka.h"
#include <algorithm>

TranspozicniTabulka::TranspozicniTabulka(size_t megabajty)
{
    size_t limit = std::max<size_t>(1, std::min<size_t>(megabajty, 1024)) * 1024 * 1024;
    size_t pocet = 2;
    while (pocet * 2 * sizeof(Hashtable) <= limit) pocet *= 2;
    pole.resize(pocet);
}

bool TranspozicniTabulka::najdi(Uint64 klic, Hashtable& zaznam)
{
    std::lock_guard<std::mutex> zamek(zamyk);
    size_t index = (klic & (pole.size() / 2 - 1)) * 2;
    for (size_t i = index; i < index + 2; i++)
        if (pole[i].platny && pole[i].tahHash == klic) {
            zaznam = pole[i];
            return true;
        }
    return false;
}

void TranspozicniTabulka::uloz(Hashtable zaznam)
{
    std::lock_guard<std::mutex> zamek(zamyk);
    size_t index = (zaznam.tahHash & (pole.size() / 2 - 1)) * 2;
    size_t cil = index;
    for (size_t i = index; i < index + 2; i++) {
        if (!pole[i].platny) { cil = i; break; }
        if (pole[i].tahHash == zaznam.tahHash) {
            // Hlubsi presny vysledek nezahodime kvuli melke mezi.
            if (pole[i].hloubka > zaznam.hloubka && pole[i].typ == 0) return;
            cil = i;
            break;
        }
        int kvalita = pole[i].hloubka + (pole[i].typ == 0 ? 2 : 0) -
            8 * int(std::min<unsigned>(generace - pole[i].generace, 8));
        int nejmensi = pole[cil].hloubka + (pole[cil].typ == 0 ? 2 : 0) -
            8 * int(std::min<unsigned>(generace - pole[cil].generace, 8));
        if (kvalita < nejmensi) cil = i;
    }
    zaznam.platny = true;
    zaznam.generace = generace;
    pole[cil] = zaznam;
}

void TranspozicniTabulka::novaGenerace()
{
    std::lock_guard<std::mutex> zamek(zamyk);
    ++generace;
}

void TranspozicniTabulka::vymaz()
{
    std::lock_guard<std::mutex> zamek(zamyk);
    std::fill(pole.begin(), pole.end(), Hashtable());
    generace = 1;
}
