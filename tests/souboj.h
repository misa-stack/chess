#ifndef TEST_SOUBOJ_H
#define TEST_SOUBOJ_H
#include "soubory.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

// Dva nezavisle cache, ale stejne Zobristovy klice a historie pozice.
inline void stejneDesky(const Sachovnice& a, const Sachovnice& b)
{
    if (a.tabulka == b.tabulka || a.hash != b.hash || a.historieHash != b.historieHash ||
        a.tahZpet.size() != b.tahZpet.size() || zapisFen(a) != zapisFen(b))
        throw std::runtime_error("Souboj: desky se rozesly nebo sdileji cache");
}

inline void prehrajTah(Sachovnice& a, Sachovnice& b, const std::string& zapis)
{
    Tah ta = nactiTah(a, zapis), tb = nactiTah(b, zapis);
    a.pohni(ta.fromY, ta.fromX, ta.toY, ta.toX, ta.promoceTyp);
    b.pohni(tb.fromY, tb.fromX, tb.toY, tb.toX, tb.promoceTyp);
    stejneDesky(a, b);
}

inline int prehrajZahajeni(Sachovnice& a, Sachovnice& b, const TestPozice& p)
{
    std::istringstream vstup(p.tahy);
    std::string zapis;
    int polotahy = 0;
    while (vstup >> zapis) { prehrajTah(a, b, zapis); ++polotahy; }
    if (zapisFen(a, polotahy / 2 + 1) != p.fen || a.jeKonecHry())
        throw std::runtime_error("Souboj: FEN neodpovida legalnimu zahajeni " + p.id);
    return polotahy;
}

struct IntervalSouboje { double prumer, dolni, horni; };

// Hoeffdingova 95% mez nad skore celych paru v [0,1]. Nesmi se
// povazovat 40 barevne prohozenych partii za 40 nezavislych vzorku.
inline IntervalSouboje intervalSouboje(const std::vector<double>& pary)
{
    if (pary.empty()) return {0.5, 0, 1};
    double prumer = 0;
    for (double skore : pary) prumer += skore;
    prumer /= pary.size();
    double chyba = std::sqrt(std::log(40.0) / (2 * pary.size()));
    return {prumer, std::max(0.0, prumer - chyba), std::min(1.0, prumer + chyba)};
}

inline int souboj(int cas, int limit, const char* cesta)
{
    auto zacatky = nactiPozice(cesta);
    if (zacatky.size() != 20) throw std::runtime_error("Pilot vyzaduje prave 20 ruznych zahajeni");
    std::set<std::string> klice;
    // Overeni vsech vstupu jeste pred prvnim merenym tahem.
    for (const auto& p : zacatky) {
        srand(1);
        Sachovnice a(false), b(a, true);
        b.tabulka.reset(new TranspozicniTabulka());
        prehrajZahajeni(a, b, p);
        std::istringstream fen(p.fen);
        std::string pole, strana, rosada, ep;
        fen >> pole >> strana >> rosada >> ep;
        if (!klice.insert(pole + strana + rosada + ep).second)
            throw std::runtime_error("Duplicitni pozice zahajeni " + p.id);
    }
    printf("# souboj SEE; casMs=%d; limitPolotahu=%d; hloubka=32; pracovnici=1; kniha=0; seed=1\n", cas, limit);
    printf("# reference: hlavniVarianta=1 rychlaQuiescence=1 razeniVymen=0\n");
    printf("# kandidat: hlavniVarianta=1 rychlaQuiescence=1 razeniVymen=1\n");
    printf("# vahy obou: pesaci=1 veze=1 kone=1 pohyblivostDamy=1 koncovky=1 zonaDamy=1; cache=16MiB/hrac, prazdna na zacatku partie\n");
    printf("typ,id,kandidatBarva,polotah,hrac,tah,hloubka,uzly,casMs,skore,odhadyVymen,zaporneVymeny,vysledek,fen,tahy\n");
    int vyhry = 0, prohry = 0, remizy = 0, nedohrane = 0, partie = 0;
    std::vector<double> skoreParu;
    for (const auto& p : zacatky) {
        double body = 0;
        bool uplnyPar = true;
        for (int barva : {BILAF, CERNAF}) {
            srand(1);
            Sachovnice reference(false), kandidat(reference, true);
            kandidat.tabulka.reset(new TranspozicniTabulka());
            reference.nastaveniHledani = NastaveniHledani();
            reference.nastaveniHledani.razeniVymen = false;
            kandidat.nastaveniHledani = reference.nastaveniHledani;
            kandidat.nastaveniHledani.razeniVymen = true;
            int zahajeni = prehrajZahajeni(reference, kandidat, p);
            const char* barvaText = barva == BILAF ? "bila" : "cerna";
            printf("zacatek,%s,%s,0,,,,,,,,,,\"%s\",\"%s\"\n", p.id.c_str(), barvaText, p.fen.c_str(), p.tahy.c_str());
            int polotahy = 0;
            std::string zapis;
            while (polotahy < limit && !reference.jeKonecHry()) {
                bool hrajeKandidat = reference.barvicka == barva;
                Sachovnice& s = hrajeKandidat ? kandidat : reference;
                Tah t = s.najdiTahRobota(cas, 32, 1, false);
                if (t.fromX < 0) throw std::runtime_error("Hledani nevratilo tah v rozehrane partii");
                std::string tah = zapisTahu(t);
                const auto v = s.statistiky;
                prehrajTah(reference, kandidat, tah);
                if (!zapis.empty()) zapis += ' ';
                zapis += tah;
                ++polotahy;
                printf("tah,%s,%s,%d,%s,%s,%d,%llu,%.3f,%d,%llu,%llu,,,\n", p.id.c_str(), barvaText,
                    polotahy, hrajeKandidat ? "kandidat" : "reference", tah.c_str(), v.dokoncenaHloubka,
                    (unsigned long long)v.pocetPozic, v.casMs, t.hodnota,
                    (unsigned long long)v.odhadyVymen, (unsigned long long)v.zaporneVymeny);
                fflush(stdout);
            }
            const char* vysledek = "nedohrano";
            if (reference.jeMat(reference.barvicka)) {
                if (reference.barvicka != barva) { ++vyhry; body += 1; vysledek = "vyhra"; }
                else { ++prohry; vysledek = "prohra"; }
            } else if (reference.jeKonecHry()) { ++remizy; body += 0.5; vysledek = "remiza"; }
            else { ++nedohrane; uplnyPar = false; }
            printf("konec,%s,%s,%d,,,,,,,,,%s,\"%s\",\"%s\"\n", p.id.c_str(), barvaText, polotahy,
                vysledek, zapisFen(reference, (zahajeni + polotahy) / 2 + 1).c_str(), zapis.c_str());
            fflush(stdout);
            fprintf(stderr, "Souboj %d/40: %s %s %s (%d polotahu)\n", ++partie, p.id.c_str(), barvaText, vysledek, polotahy);
        }
        if (uplnyPar) skoreParu.push_back(body / 2);
    }
    IntervalSouboje ci = intervalSouboje(skoreParu);
    printf("# souhrn: vyhry=%d prohry=%d remizy=%d nedohrano=%d uplnePary=%zu skoreParu=%.6f CI95=[%.6f,%.6f]\n",
        vyhry, prohry, remizy, nedohrane, skoreParu.size(), ci.prumer, ci.dolni, ci.horni);
    printf("# herniPodminka=%s; vychozi prepinac se automaticky nemeni; nutne take testy a taktika bez regrese\n",
        nedohrane == 0 && skoreParu.size() == 20 && ci.dolni > 0.5 ? "splnena" : "nesplnena");
    fprintf(stderr, "SEE: %d vyher, %d proher, %d remiz, %d nedohranych; %zu paru, 95%% interval %.3f..%.3f\n",
        vyhry, prohry, remizy, nedohrane, skoreParu.size(), ci.dolni, ci.horni);
    return 0;
}
#endif
