#include "soubory.h"
#include "souboj.h"
#include "kniha.h"
#include <cstdio>

static void over(bool ok, const std::string& zprava)
{
    if (!ok) throw std::runtime_error(zprava);
}

static bool obsahuje(const std::vector<Tah>& tahy, const std::string& zapis)
{
    for (const Tah& t : tahy) if (zapisTahu(t) == zapis) return true;
    return false;
}

static void prehraj(Sachovnice& s, const char* radek)
{
    std::istringstream vstup(radek);
    std::string z;
    while (vstup >> z) {
        Tah t = nactiTah(s, z);
        s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
    }
}

int main()
{
    try {
        size_t pocet = 0, polotahy = 0;
        const LichessVarianta* linie = variantyLichess(pocet);
        over(pocet == 3815, "Import musi obsahovat vsech 3815 zdrojovych radku");
        Sachovnice s(false);
        s.tabulka.reset(new TranspozicniTabulka(1));
        std::set<std::string> overenePozice, eco;
        for (size_t i = 0; i < pocet; ++i) {
            s.reset();
            eco.insert(linie[i].eco);
            std::istringstream vstup(linie[i].tahy);
            std::string z;
            while (vstup >> z) {
                std::vector<Tah> kniha = tahyLichess(s);
                std::vector<Tah> legalni = s.generujTahy(s.barvicka);
                over(obsahuje(kniha, z), std::string("Chybejici tah: ") + linie[i].jmeno + " " + z);
                if (overenePozice.insert(klicOteviraciKnihy(s)).second)
                    for (const Tah& t : kniha)
                        over(obsahuje(legalni, zapisTahu(t)), std::string("Nelegalni kandidat: ") + linie[i].jmeno);
                Tah t = nactiTah(s, z);
                s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
                ++polotahy;
            }
            // Nezavisle FEN z python-chess proti skutecnemu prehrani nasim enginem.
            const std::string skutecny = zapisFen(s);
            std::string ocekavany = linie[i].fen;
            over(skutecny.substr(0, skutecny.rfind(' ')) == ocekavany.substr(0, ocekavany.rfind(' ')),
                 std::string("Neshoda konecne pozice: ") + linie[i].jmeno + "\n" + skutecny + "\n" + ocekavany);
        }
        over(eco.size() == 500, "Pokryti vsech ECO kodu A00-E99");
        // Konkretní zameny v novych rodinach, vcetne mezilehle pozice.
        for (const char* z : {
            "d2d4 g8f6 b1c3", // Nc3 pred c4 v Nimcovicke
            "e2e4 c7c6 b1c3", // Nc3 pred d4 v Caro-Kann
            "e2e4 c7c5 d2d4", // d4 pred Nf3 v Sicilske
            "e2e4 e7e6 b1c3"  // Nc3 pred d4 ve Francouzske
        }) {
            s.reset(); prehraj(s, z);
            auto kandidati = tahyLichess(s);
            over(!kandidati.empty(), std::string("Chybejici zamenene poradi: ") + z);
            for (const Tah& t : kandidati) nactiTah(s, zapisTahu(t));
            Sachovnice kopie(s, true);
            over(kopie.tahZpet.empty() && tahyLichess(kopie).size() == kandidati.size(),
                "Kniha musi fungovat bez seznamu tahu");
        }

        // Po 1.f3 e5 obsahuje zdroj g4?? Qh4#. Engine musi umet knihu odmitnout.
        s.reset(); prehraj(s, "f2f3 e7e5");
        over(obsahuje(tahyLichess(s), "g2g4"), "I spatne pojmenovane linie se importuji");
        const auto hash = s.hash; const auto historie = s.historieHash;
        Tah dobry = s.najdiTahRobota(10000, 3, 1, true);
        over(s.statistiky.kandidatiKnihy > 0 && s.statistiky.dokoncenaHloubka == 3 &&
            zapisTahu(dobry) != "g2g4" && dobry.hodnota > -90000,
            "Kniha nesmi vnutit matovou chybu g4");
        over(s.hash == hash && s.historieHash == historie, "Vyber kandidata nemeni pozici");
        prehraj(s, "g2g4");
        Tah mat = s.najdiTahRobota(10000, 3, 1, true);
        over(zapisTahu(mat) == "d8h4" && mat.hodnota == 99998, "Engine najde mat i v knihovni pozici");

        // Skutecne EP se nesleje s pozici bez prava; nepouzitelne ano.
        s.reset(); prehraj(s, "e2e4");
        const std::string pred = klicOteviraciKnihy(s);
        s.enPassantX = s.enPassantY = -1;
        over(klicOteviraciKnihy(s) == pred && !tahyLichess(s).empty(), "Nevyuzitelne EP nebrani transpozici");
        s.reset();
        pozice(s, "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
        const std::string ep = klicOteviraciKnihy(s);
        s.enPassantX = s.enPassantY = -1;
        over(klicOteviraciKnihy(s) != ep, "Skutecne EP se rozlisuje");
        s.reset();
        std::string rosada = klicOteviraciKnihy(s);
        s.pozice[7][7]->tah = 1;
        over(klicOteviraciKnihy(s) != rosada && tahyLichess(s).empty(), "Prava rosady se rozlisuji");
        printf("Lichess OK: %zu linii, %zu ECO kodu, %zu polotahu, %zu primych pozic; transpozice a odmítnuti matove chyby\n",
            pocet, eco.size(), polotahy, overenePozice.size());
    } catch (const std::exception& e) { fprintf(stderr, "%s\n", e.what()); return 1; }
}
