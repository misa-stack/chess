#include "soubory.h"
#include <cstdio>

static int overSkoreTahu(const TestPozice& p, const std::string& zapis, int hloubka)
{
    srand(1);
    Sachovnice s(false);
    pozice(s, p.fen.c_str());
    s.nastaveniHledani.razeniVymen = false;
    s.nastaveniHledani.aspirace = s.nastaveniHledani.zapornaHistorie = s.nastaveniHledani.mezeMatu = false;
    s.nastaveniHledani.protitahy = s.nastaveniHledani.bezEvaluaceVSachu = false;
    Tah t = nactiTah(s, zapis);
    s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
    return -s.negaMax(hloubka - 1, -100000, 100000, s.barvicka, 1);
}

int main(int argc, char** argv)
{
    try {
        if (argc > 3) throw std::runtime_error("taktika [soubor=tests/taktika.txt] [engine|see]");
        bool see = argc == 3 && std::string(argv[2]) == "see";
        if (argc == 3 && !see && std::string(argv[2]) != "engine") throw std::runtime_error("Neznamy rezim");
        auto poziceTestu = nactiPozice(argc >= 2 ? argv[1] : "tests/taktika.txt");
        if (poziceTestu.size() < 24) throw std::runtime_error("Takticka sada vyzaduje alespon 24 pozic");
        int spravne[2][2] = {}, rozdily = 0, regrese = 0, nedokoncene = 0, chybneAlternativy = 0;
        printf("id,rezim,kandidat,hloubka,uzly,casMs,skore,tah,spravne,odhadyVymen,zaporneVymeny,overenaAlternativa\n");
        for (const auto& p : poziceTestu) {
            int skoreReference = 0;
            std::string tahReference;
            bool uspechReference[2] = {};
            for (int rezim = 0; rezim < 2; rezim++) for (int kandidat = 0; kandidat < 2; kandidat++) {
                srand(1);
                Sachovnice s(false);
                pozice(s, p.fen.c_str());
                std::istringstream pripustne(p.tahy);
                std::string tah;
                while (pripustne >> tah) nactiTah(s, tah);
                s.nastaveniHledani.razeniVymen = see && kandidat;
                s.nastaveniHledani.aspirace = s.nastaveniHledani.zapornaHistorie = s.nastaveniHledani.mezeMatu = see || kandidat;
                s.nastaveniHledani.protitahy = s.nastaveniHledani.bezEvaluaceVSachu = see || kandidat;
                Tah t = s.najdiTahRobota(rezim ? 250 : 30000, rezim ? 32 : 4, 1, false);
                bool uspel = prijatyTah(p.tahy, t);
                int alternativa = -1; // -1 = neni potreba; 0 = neshoda; 1 = overena shoda
                if (!rezim && kandidat && zapisTahu(t) != tahReference) {
                    int a = overSkoreTahu(p, tahReference, 4);
                    int b = overSkoreTahu(p, zapisTahu(t), 4);
                    alternativa = a == b;
                    if (!alternativa) ++chybneAlternativy;
                    if (alternativa && uspechReference[0]) uspel = true;
                }
                spravne[rezim][kandidat] += uspel;
                if (!kandidat) uspechReference[rezim] = uspel;
                else if (uspechReference[rezim] && !uspel) ++regrese;
                if (!rezim) {
                    if (s.statistiky.dokoncenaHloubka < 4 && abs(t.hodnota) < 90000) ++nedokoncene;
                    if (!kandidat) { skoreReference = t.hodnota; tahReference = zapisTahu(t); }
                    else if (t.hodnota != skoreReference) ++rozdily;
                }
                const auto& v = s.statistiky;
                printf("%s,%s,%d,%d,%llu,%.3f,%d,%s,%d,%llu,%llu,%d\n", p.id.c_str(), rezim ? "250ms" : "hloubka4",
                    kandidat, v.dokoncenaHloubka, (unsigned long long)v.pocetPozic, v.casMs, t.hodnota,
                    zapisTahu(t).c_str(), uspel, (unsigned long long)v.odhadyVymen, (unsigned long long)v.zaporneVymeny, alternativa);
                fflush(stdout);
            }
        }
        fprintf(stderr, "Taktika: hloubka reference %d/%zu kandidat %d/%zu; 250ms reference %d/%zu kandidat %d/%zu; rozdily skore %d; regrese %d; nedokoncene %d; chybne alternativy %d\n",
            spravne[0][0], poziceTestu.size(), spravne[0][1], poziceTestu.size(), spravne[1][0], poziceTestu.size(),
            spravne[1][1], poziceTestu.size(), rozdily, regrese, nedokoncene, chybneAlternativy);
        return rozdily || regrese || nedokoncene || chybneAlternativy ? 2 : 0;
    } catch (const std::exception& e) { fprintf(stderr, "%s\n", e.what()); return 1; }
}
