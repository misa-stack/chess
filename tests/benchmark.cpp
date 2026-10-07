#include "pozice.h"
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <cstring>

static int cislo(const char* text)
{
	char* konec = NULL;
	errno = 0;
	long n = strtol(text, &konec, 10);
	if (errno || *text == 0 || *konec || n <= 0 || n > INT_MAX)
		throw std::runtime_error("Parametry musi byt kladna cela cisla");
	return static_cast<int>(n);
}

int main(int argc, char** argv)
{
	try {
		if (argc > 6) throw std::runtime_error("Pouziti: benchmark [hloubka=3] [casMs=10000] [pracovnici=1] [opakovani=3] [nove|predchozi|reference|puvodni|pvs|quiescence|vymeny]");
		int hloubka = argc > 1 ? cislo(argv[1]) : 3;
		int cas = argc > 2 ? cislo(argv[2]) : 10000;
		unsigned pracovnici = argc > 3 ? cislo(argv[3]) : 1;
		int opakovani = argc > 4 ? cislo(argv[4]) : 3;
		const char* rezim = argc > 5 ? argv[5] : "nove";
		if (strcmp(rezim, "nove") && strcmp(rezim, "predchozi") && strcmp(rezim, "puvodni") && strcmp(rezim, "pvs") && strcmp(rezim, "quiescence") && strcmp(rezim, "vymeny") && strcmp(rezim, "reference"))
			throw std::runtime_error("Neznamy rezim hledani");
		const char* nazvy[] = {"zahajeni", "stredniHra", "koncovka"};
		const char* feny[] = {
			"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
			"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
			"8/5pk1/6p1/3P4/4K1P1/8/8/8 w - - 0 1"
		};
		printf("nazev,opakovani,hloubka,pocetPozic,casMs,poziceZaSekundu,zasahyTabulky,pracovnici,hodnota,tah,prodlouzeni,ticheSachy,odriznuti,rezim,pvsPokusy,pvsOpakovani,qJenBrani,odhadyVymen,zaporneVymeny,aspirace,failLow,failHigh,mezeMatu,postihy,protitahy,vynechaneEvaluace\n");
		for (int i = 0; i < 3; i++) for (int n = 1; n <= opakovani; n++) {
			srand(1);
			Sachovnice s(false);
			s.nastaveniHledani.razeniVymen = !strcmp(rezim, "vymeny");
			s.nastaveniHledani.hlavniVarianta = !strcmp(rezim, "nove") || !strcmp(rezim, "pvs") || s.nastaveniHledani.razeniVymen || !strcmp(rezim, "reference");
			s.nastaveniHledani.rychlaQuiescence = !strcmp(rezim, "nove") || !strcmp(rezim, "quiescence") || s.nastaveniHledani.razeniVymen || !strcmp(rezim, "reference");
			s.nastaveniHledani.aspirace = s.nastaveniHledani.zapornaHistorie = s.nastaveniHledani.mezeMatu = !strcmp(rezim, "nove");
			s.nastaveniHledani.protitahy = s.nastaveniHledani.bezEvaluaceVSachu = !strcmp(rezim, "nove");
			if (!strcmp(rezim, "predchozi")) {
				s.nastaveniHledani.hlavniVarianta = s.nastaveniHledani.rychlaQuiescence = true;
				s.nastaveniHledani.aspirace = s.nastaveniHledani.zapornaHistorie = s.nastaveniHledani.mezeMatu = true;
			}
			pozice(s, feny[i]);
			Tah t = s.najdiTahRobota(cas, hloubka, pracovnici, false);
			const StatistikyHledani& v = s.statistiky;
			printf("%s,%d,%d,%llu,%.3f,%.0f,%llu,%u,%d,%c%d%c%d,%llu,%llu,%llu,%s,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
				nazvy[i], n, v.dokoncenaHloubka, (unsigned long long)v.pocetPozic,
				v.casMs, v.casMs > 0 ? v.pocetPozic * 1000.0 / v.casMs : 0,
				(unsigned long long)v.zasahyTabulky, v.pocetPracovniku, v.hodnota,
				'a' + t.fromX, 8 - t.fromY, 'a' + t.toX, 8 - t.toY,
				(unsigned long long)v.prodlouzeni, (unsigned long long)v.ticheSachy, (unsigned long long)v.odriznuti,
				rezim, (unsigned long long)v.pvsPokusy, (unsigned long long)v.pvsOpakovani, (unsigned long long)v.qJenBrani,
				(unsigned long long)v.odhadyVymen, (unsigned long long)v.zaporneVymeny,
				(unsigned long long)v.aspiracniPokusy, (unsigned long long)v.aspiraceDolni, (unsigned long long)v.aspiraceHorni,
				(unsigned long long)v.odriznutiMatem, (unsigned long long)v.postihyHistorie, (unsigned long long)v.zasahyProtitahu, (unsigned long long)v.vynechaneEvaluace);
			fflush(stdout);
		}
	}
	catch (const std::exception& chyba) {
		fprintf(stderr, "%s\n", chyba.what());
		return 1;
	}
}
