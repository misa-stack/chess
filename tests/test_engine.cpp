#include "soubory.h"
#include <cstdio>

static void over(bool ok, const char* zprava)
{
    if (!ok) throw std::runtime_error(zprava);
}

int main()
{
    try {
        const char* feny[] = {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            "r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
            "8/5pk1/6p1/3P4/4K1P1/8/8/8 w - - 0 1",
            "7k/8/5K2/6Q1/8/8/8/8 b - - 0 1",
            "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
            "7k/5P2/8/8/8/8/8/K7 w - - 0 1"
        };
        Uint64 dolni = 0, horni = 0, postihy = 0, odpovedi = 0, evaluace = 0;
        for (const char* fen : feny) {
            Sachovnice reference(false);
            pozice(reference, fen);
            reference.nastaveniHledani.aspirace = reference.nastaveniHledani.zapornaHistorie =
                reference.nastaveniHledani.mezeMatu = false;
            reference.nastaveniHledani.protitahy = reference.nastaveniHledani.bezEvaluaceVSachu = false;
            Tah vzor = reference.najdiTahRobota(30000, 4, 1, false);
            over(reference.statistiky.dokoncenaHloubka == 4 || std::abs(vzor.hodnota) > 90000,
                "Reference musi dokoncit pevnou hloubku");
            for (unsigned pracovnici : {1u, 2u, 3u, 7u}) {
                Sachovnice s(false);
                pozice(s, fen);
                s.nastaveniHledani.oknoAspirace = 1; // vynutime oba smery rozsireni okna
                const auto hash = s.hash; const auto historie = s.historieHash;
                const std::string pred = zapisFen(s);
                Tah t = s.najdiTahRobota(30000, 4, pracovnici, false);
                over(s.statistiky.dokoncenaHloubka == 4 || std::abs(t.hodnota) > 90000,
                    "Nove hledani musi dokoncit stejnou hloubku");
                over(t.hodnota == vzor.hodnota, "Aspirace, historie a meze matu zachovaji presne skore");
                over(s.hash == hash && s.historieHash == historie && zapisFen(s) == pred && s.tahZpet.empty(),
                    "Opakovane pruchody nemeni stav korene");
                nactiTah(s, zapisTahu(t));
                s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
                s.nastaveniHledani.aspirace = s.nastaveniHledani.zapornaHistorie = s.nastaveniHledani.mezeMatu = false;
                s.nastaveniHledani.protitahy = s.nastaveniHledani.bezEvaluaceVSachu = false;
                s.tabulka->vymaz();
                s.konecHledani = std::chrono::steady_clock::time_point::max();
                int skoreTahu = -s.negaMax(3, -100000, 100000, s.barvicka, 1);
                s.tahniZpet();
                over(skoreTahu == t.hodnota, "Vybrany tah se nezavisle overi s plnym oknem");
                dolni += s.statistiky.aspiraceDolni;
                horni += s.statistiky.aspiraceHorni;
                postihy += s.statistiky.postihyHistorie;
                odpovedi += s.statistiky.zasahyProtitahu;
                evaluace += s.statistiky.vynechaneEvaluace;
            }
        }
        over(dolni > 0 && horni > 0 && postihy > 0, "Test musi procvicit fail-low, fail-high i zapornou historii");
        over(odpovedi > 0 && evaluace > 0, "Test musi pouzit protitahy a vynechani evaluace v sachu");
        for (unsigned zadano : {0u, 1u, 2u, 4u, 7u, 256u}) {
            Sachovnice s(false);
            unsigned jadra = std::thread::hardware_concurrency();
            unsigned ocekavano = std::min<unsigned>(s.generujTahy(BILAF).size(), zadano ? zadano : (jadra > 1 ? jadra - 1 : 1));
            Tah t = s.najdiTahRobota(10000, 2, zadano, false);
            over(s.statistiky.pocetPracovniku == ocekavano && s.statistiky.dokoncenaHloubka == 2,
                "Pocet pracovniku respektuje explicitni limit, auto i pocet legalnich tahu");
            nactiTah(s, zapisTahu(t));
        }
        Sachovnice jeden(false);
        pozice(jeden, "R6k/8/5K2/8/8/8/8/8 b - - 0 1");
        over(jeden.generujTahy(CERNAF).size() == 1, "Test ma jedinou legalni odpoved");
        jeden.najdiTahRobota(10000, 2, 7, false);
        over(jeden.statistiky.pocetPracovniku == 1, "Pro jeden tah staci jeden pracovnik i pri vyssim limitu");
        Sachovnice s(false);
        s.nastaveniHledani.oknoAspirace = 1;
        const auto hash = s.hash; const auto historie = s.historieHash;
        for (int cas : {0, 1, 25, 100}) {
            s.tabulka->vymaz();
            Tah t = s.najdiTahRobota(cas, 32, 3, false);
            nactiTah(s, zapisTahu(t));
            over(s.hash == hash && s.historieHash == historie && s.tahZpet.empty(), "Timeout vrati vsechny tahy zpet");
            over(s.prubehHledani.size() == size_t(s.statistiky.dokoncenaHloubka),
                "Nedokonceny aspiracni pruchod nesmi publikovat hloubku");
            if (!s.prubehHledani.empty())
                over(t.hodnota == s.prubehHledani.back().hodnota, "Timeout zachova posledni uplny vysledek");
            if (!cas) over(s.statistiky.pocetPozic == 0 && s.statistiky.pocetPracovniku == 0,
                "Nulovy rozpocet nespousti hledani");
        }
        // Matove okno, ktere uz nemuze byt zlepseno, nic neprohledava.
        s.konecHledani = std::chrono::steady_clock::time_point::max();
        s.statistiky = StatistikyHledani();
        int mez = s.negaMax(4, 99996, 99997, BILAF, 4);
        over(mez <= 99996 && s.statistiky.odriznutiMatem == 1 && s.statistiky.pocetPozic == 1,
            "Mez nejkratsiho mozneho matu bezpecne odrizne hledani");
        printf("Engine OK: plne skore a vybrane tahy, 1/2/3/7 pracovnici + auto/limit, fail-low %llu, fail-high %llu, historie %llu, protitahy %llu, vynechane evaluace %llu, timeout a meze matu\n",
            (unsigned long long)dolni, (unsigned long long)horni, (unsigned long long)postihy, (unsigned long long)odpovedi, (unsigned long long)evaluace);
    } catch (const std::exception& e) { fprintf(stderr, "%s\n", e.what()); return 1; }
}
