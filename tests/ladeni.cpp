#include "pozice.h"
#include "souboj.h"
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cmath>
#include <cstring>

static int kladne(const char* text)
{
	char* konec;
	errno = 0;
	long cislo = strtol(text, &konec, 10);
	if (errno || !*text || *konec || cislo <= 0 || cislo > 100000)
		throw std::runtime_error("Ocekavano kladne cele cislo do 100000");
	return int(cislo);
}

static double vaha(const char* text)
{
	char* konec;
	errno = 0;
	double cislo = strtod(text, &konec);
	if (errno || !*text || *konec || !std::isfinite(cislo) || cislo < 0 || cislo > 4)
		throw std::runtime_error("Vaha musi byt 0 az 4");
	return cislo;
}

static void nastav(NastaveniHodnoceni& n, int index, double hodnota)
{
	switch (index) {
		case 0: n.pesaci = hodnota; break;
		case 1: n.veze = hodnota; break;
		case 2: n.kone = hodnota; break;
		case 3: n.pohyblivostDamy = hodnota; break;
		case 4: n.koncovky = hodnota; break;
		case 5: n.zonaDamy = hodnota; break;
		case 6: n.pozicni = hodnota; break;
	}
}

static const char* pozicePartii[] = {
	"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
	"rnbqkbnr/ppp2ppp/4p3/3p4/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3",
	"8/5pk1/6p1/3P4/4K1P1/8/8/8 w - - 0 1",
	"6k1/5ppp/8/3r4/3P4/8/5PPP/3R2K1 w - - 0 1"
};

// Vaha kandidata proti vychozimu nastaveni, kazda pozice s obema barvami.
// Nedokoncene partie se nepocitaji jako remizy ani jako vyhry podle evaluace.
static void zapas(const char* jmeno, const NastaveniHodnoceni& kandidat, int pary, int cas, int limit, int hloubka)
{
	int vyhry = 0, prohry = 0, remizy = 0, nedohrane = 0;
	for (int par = 0; par < pary; par++) for (int barva = BILAF; barva <= CERNAF; barva++) {
		srand(1 + par);
		Sachovnice s(false);
		pozice(s, pozicePartii[par % 4]);
		int polotahy = 0, nedokoncenaHloubka = 0;
		std::string zapis;
		while (polotahy < limit && !s.jeKonecHry()) {
			s.nastaveni = s.barvicka == barva ? kandidat : NastaveniHodnoceni();
			Tah t = s.najdiTahRobota(cas, hloubka, 1, false);
			if (t.fromX < 0) break;
			if (s.statistiky.dokoncenaHloubka < hloubka) ++nedokoncenaHloubka;
			char tah[8];
			snprintf(tah, sizeof(tah), "%c%d%c%d", 'a' + t.fromX, 8 - t.fromY, 'a' + t.toX, 8 - t.toY);
			zapis += tah;
			if (t.promoce) zapis += t.promoceTyp == 1 ? 'r' : t.promoceTyp == 2 ? 'n' : t.promoceTyp == 3 ? 'b' : 'q';
			zapis += ' ';
			s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
			++polotahy;
		}
		const char* vysledek = "nedohrano";
		if (s.jeMat(s.barvicka)) {
			bool vyhra = s.barvicka != barva;
			vysledek = vyhra ? "vyhra" : "prohra";
			if (vyhra) ++vyhry; else ++prohry;
		} else if (s.jeKonecHry()) { vysledek = "remiza"; ++remizy; }
		else ++nedohrane;
		printf("%s,%d,%s,%s,%d,%d,\"%s\"\n", jmeno, par + 1, barva == BILAF ? "bila" : "cerna",
			vysledek, polotahy, nedokoncenaHloubka, zapis.c_str());
		fflush(stdout);
	}
	fprintf(stderr, "%s: %d vyher, %d proher, %d remiz, %d nedohranych\n", jmeno, vyhry, prohry, remizy, nedohrane);
}

int main(int argc, char** argv)
{
	try {
		if (argc > 1 && !strcmp(argv[1], "souboj")) {
			if (argc > 5) throw std::runtime_error("ladeni souboj [casMs=50] [polotahy=240] [zahajeni=tests/zahajeni.txt]");
			return souboj(argc > 2 ? kladne(argv[2]) : 50, argc > 3 ? kladne(argv[3]) : 240,
				argc > 4 ? argv[4] : "tests/zahajeni.txt");
		}
		if (argc > 12) throw std::runtime_error("ladeni [pary=4] [casMs=100] [polotahy=160] [hloubka=3] [pesaci=1|grid] [veze=1] [kone=1] [mobilita=1] [koncovky=1] [zona=1] [pozicni=1]");
		int pary = argc > 1 ? kladne(argv[1]) : 4;
		int cas = argc > 2 ? kladne(argv[2]) : 100;
		int limit = argc > 3 ? kladne(argv[3]) : 160;
		int hloubka = argc > 4 ? kladne(argv[4]) : 3;
		printf("kandidat,par,barva,vysledek,polotahy,nedokonceneHloubky,tahy\n");
		if (argc == 6 && !strcmp(argv[5], "grid")) {
			const char* nazvy[] = {"pesaci", "veze", "kone", "mobilita", "koncovky", "zona", "pozicni"};
			for (int i = 0; i < 7; i++) for (double hodnota : {0.5, 1.5}) {
				NastaveniHodnoceni kandidat;
				nastav(kandidat, i, hodnota);
				char nazev[32]; snprintf(nazev, sizeof(nazev), "%s-%.1f", nazvy[i], hodnota);
				zapas(nazev, kandidat, pary, cas, limit, hloubka);
			}
		} else {
			NastaveniHodnoceni kandidat;
			for (int i = 5; i < argc; i++) nastav(kandidat, i - 5, vaha(argv[i]));
			zapas("kandidat", kandidat, pary, cas, limit, hloubka);
		}
	} catch (const std::exception& chyba) {
		fprintf(stderr, "%s\n", chyba.what());
		return 1;
	}
}
