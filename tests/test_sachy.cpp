#include "sachovnice.h"
#include "pozice.h"
#include "soubory.h"
#include "souboj.h"
#include "kniha.h"
#include "pesak.h"
#include "kun.h"
#include "strelec.h"
#include "Vez.h"
#include "kralovna.h"
#include "kral.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <algorithm>

static int pocetKontrol = 0;

static void over(bool podminka, const char* zprava)
{
	++pocetKontrol;
	if (!podminka) {
		fprintf(stderr, "CHYBA: %s\n", zprava);
		exit(1);
	}
}

static bool stejne(double a, double b)
{
	return std::abs(a - b) < 0.000001;
}

static bool maTah(Sachovnice& s, int fy, int fx, int ty, int tx, bool jenBrani = false)
{
	for (const Tah& t : s.generujTahy(s.barvicka, jenBrani))
		if (t.fromY == fy && t.fromX == fx && t.toY == ty && t.toX == tx) return true;
	return false;
}

static void tah(Sachovnice& s, int fy, int fx, int ty, int tx)
{
	over(maTah(s, fy, fx, ty, tx), "test provadi legalni tah");
	s.pohni(fy, fx, ty, tx);
	Uint64 hash = s.hash;
	s.genHashForWholeTable();
	over(s.hash == hash && s.historieHash.back() == hash, "prubezny hash odpovida cele pozici");
}

static void hodnoty()
{
	Sachovnice s(false);
	Pesak p(BILAF, false);
	Kun k(BILAF, false);
	Strelec b(BILAF, false);
	over(stejne(p.hodnotaMaterialu(1), 10) && stejne(p.hodnotaMaterialu(0), 13), "pesak 10 MG a 13 EG");
	over(stejne(k.hodnotaMaterialu(1), 32) && stejne(k.hodnotaMaterialu(0), 28), "kun 32 MG a 28 EG");
	over(stejne(b.hodnotaMaterialu(1), 33) && stejne(b.hodnotaMaterialu(0), 35), "strelec 33 MG a 35 EG");
	over(stejne(p.hodnotaMaterialu(0.5), 11.5), "plynuly prechod materialu");
	pozice(s, "7k/8/8/8/3P4/8/8/K7 w - - 0 1");
	int pred = s.statickeHodnoceni();
	s.pozice[4][3]->hodnotaKoncovka += 2;
	over(s.statickeHodnoceni() == pred + 20, "hodnota koncovky skutecne vstupuje do hodnoceni sachovnice");
	Sachovnice kopie(s, true);
	over(kopie.statickeHodnoceni() == s.statickeHodnoceni(), "kopie hledani zachova hodnoceni");
	over(kopie.hash == s.hash && kopie.hashHledani() == s.hashHledani(), "kopie zachova historii i hash");
	over(b.hodnotaFigurky(4, 4, &s, 0) > k.hodnotaFigurky(4, 4, &s, 0), "strelec lepsi nez kun v koncovce");
	pozice(s, "7k/8/8/8/2B5/8/8/K7 w - - 0 1");
	double bezDvojice = s.pozice[4][2]->hodnotaFigurky(4, 2, &s, 0);
	s.pozice[4][3] = new Strelec(BILAF, false);
	over(stejne(s.pozice[4][2]->hodnotaFigurky(4, 2, &s, 0) - bezDvojice, 0.6), "bonus dvojice strelcu");
	over(stejne(static_cast<Strelec*>(s.pozice[4][3])->bonusDvojice(4, 3, &s, 0), 0), "bonus dvojice jen jednou");
}

static void pozicniHodnoceni()
{
	Sachovnice s(false);
	over(stejne(s.pozicniHodnoceni(1), 0) && s.statickeHodnoceni() == 0,
		"vychozi pozice nema pozicni vyhodu pro zadnou barvu");
	// Kazda testovaci pozice se overi i s prohozenymi barvami a radami.
	auto skore = [&](const char* fen, double faze) {
		pozice(s, fen);
		const std::string pred = zapisFen(s);
		Uint64 hash = s.hash;
		auto historie = s.historieHash;
		double vysledek = s.pozicniHodnoceni(faze);
		over(pred == zapisFen(s) && hash == s.hash && historie == s.historieHash && s.tahZpet.empty(),
			"pozicni hodnoceni nemeni stav desky");
		for (int y = 0; y < 4; ++y) for (int x = 0; x < 8; ++x)
			std::swap(s.pozice[y][x], s.pozice[7-y][x]);
		for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x)
			if (s.pozice[y][x]) s.pozice[y][x]->barva = 1 - s.pozice[y][x]->barva;
		s.barvicka = 1 - s.barvicka;
		over(stejne(s.pozicniHodnoceni(faze), -vysledek), "pozicni bonusy jsou symetricke pro obe barvy");
		return vysledek;
	};
	for (double faze : {0.0, 0.5, 1.0}) {
		double aktivni = skore("7k/8/8/8/3N4/8/8/K7 w - - 0 1", faze);
		double kraj = skore("7k/8/8/8/8/8/8/KN6 w - - 0 1", faze);
		over(aktivni > kraj, "aktivni kun ma vice bezpecnych poli nez kun v rohu");
		double bezpecny = skore("7k/p7/8/8/3N4/8/8/K7 w - - 0 1", faze);
		double napadeny = skore("7k/8/p7/8/3N4/8/8/K7 w - - 0 1", faze);
		over(bezpecny > napadeny, "kun nedostava mobilitu za pole pod utokem pesaka");
		bezpecny = skore("7k/8/p7/8/3B4/8/8/K7 w - - 0 1", faze);
		napadeny = skore("7k/p7/8/8/3B4/8/8/K7 w - - 0 1", faze);
		over(bezpecny > napadeny, "strelec nedostava mobilitu za pole pod utokem pesaka");
		double otevreny = skore("7k/8/8/8/3B4/8/PP4PP/K7 w - - 0 1", faze);
		double uzavreny = skore("7k/8/8/2P1P3/3B4/2P1P3/8/K7 w - - 0 1", faze);
		over(otevreny > uzavreny, "strelec s volnymi diagonalami je lepsi nez uzavreny strelec");
		double spatny = skore("7k/8/8/8/p2B4/P7/8/K7 w - - 0 1", faze);
		double dobry = skore("7k/8/8/p7/P2B4/8/8/K7 w - - 0 1", faze);
		over(dobry > spatny, "blokovani vlastni pesaci na barve strelce snizuji jeho hodnotu");
		double spojene = skore("7k/8/8/8/8/8/R6R/3K4 w - - 0 1", faze);
		double oddelene = skore("7k/8/8/8/8/7R/R7/3K4 w - - 0 1", faze);
		double blokovane = skore("7k/8/8/8/8/8/R2K3R/8 w - - 0 1", faze);
		over(spojene > oddelene && stejne(oddelene, blokovane), "spojeni vezi respektuje blokujici figurky");
		double sloupec = skore("7k/8/8/R7/8/8/R7/3K4 w - - 0 1", faze);
		over(stejne(spojene, sloupec), "spojeni vezi je stejne na rade a sloupci");
		double zajeti = skore("7k/8/8/8/8/1p6/B7/K7 w - - 0 1", faze);
		double zaPrekazkou = skore("7k/8/8/8/2r5/1p6/B7/K7 w - - 0 1", faze);
		over(stejne(zajeti, zaPrekazkou), "mobilita strelce nepokracuje za prvni zajatelnou figurku");
		double vlastni = skore("7k/8/8/8/8/1P6/B7/K7 w - - 0 1", faze);
		over(zajeti > vlastni, "nepratelska figurka je cil brani, vlastni figurka mobilitu blokuje");
		double stred = skore("7k/8/8/8/8/2P5/8/K7 w - - 0 1", faze);
		double okraj = skore("7k/8/8/8/8/P7/8/K7 w - - 0 1", faze);
		over(stred > okraj, "pesak kontrolujici stred ma pozicni bonus");
	}
	for (double faze : {0.0, 0.5, 1.0}) {
		// Rozdil souhry od souctu samostatnych figurek izoluje utocny bonus.
		double souhra = skore("6k1/8/8/7Q/8/8/8/K4R2 w - - 0 1", faze)
			- skore("6k1/8/8/7Q/8/8/8/K7 w - - 0 1", faze)
			- skore("6k1/8/8/8/8/8/8/K4R2 w - - 0 1", faze)
			+ skore("6k1/8/8/8/8/8/8/K7 w - - 0 1", faze);
		over(faze ? souhra > 0 && souhra <= 8 * faze : stejne(souhra, 0),
			"souhra u krale ma omezeny utocny bonus, ktery v koncovce zmizi");
		double blokovany = skore("6k1/8/6PP/7Q/8/8/5P2/K4R2 w - - 0 1", faze)
			- skore("6k1/8/6PP/7Q/8/8/5P2/K7 w - - 0 1", faze)
			- skore("6k1/8/6PP/8/8/8/5P2/K4R2 w - - 0 1", faze)
			+ skore("6k1/8/6PP/8/8/8/5P2/K7 w - - 0 1", faze);
		over(stejne(blokovany, 0), "utocny bonus neprochazi skrz blokujici figurky");
		double napadeny = skore("6k1/8/6p1/7Q/8/8/8/K4R2 w - - 0 1", faze)
			- skore("6k1/8/6p1/7Q/8/8/8/K7 w - - 0 1", faze)
			- skore("6k1/8/6p1/8/8/8/8/K4R2 w - - 0 1", faze)
			+ skore("6k1/8/6p1/8/8/8/8/K7 w - - 0 1", faze);
		over(stejne(napadeny, 0), "dama napadena pesakem neziskava bonus za souhru");
	}
	pozice(s, "7k/8/8/8/3N4/8/8/K7 w - - 0 1");
	over(stejne(s.pozicniHodnoceni(0.5), (s.pozicniHodnoceni(0) + s.pozicniHodnoceni(1)) / 2),
		"pozicni hodnoceni plynule prechazi do koncovky");
	int nove = s.statickeHodnoceni();
	Uint64 novyHash = s.hashHledani();
	s.nastaveni.pozicni = 0;
	int puvodni = s.statickeHodnoceni();
	over(nove > puvodni && s.hashHledani() != novyHash, "pozicni vaha ovlivnuje hodnoceni i klic TT");
	double soucet = 0;
	for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
		Figurka* f = s.pozice[y][x];
		if (f) soucet += (f->barva == BILAF ? 1 : -1) * f->hodnotaFigurky(y, x, &s, 1.0 / 24.0);
	}
	over(puvodni == int(std::lround(soucet * 10)), "nulova pozicni vaha obnovi puvodni hodnotici funkci");
	s.nastaveni.pozicni = 1;
	Sachovnice kopie(s, true);
	over(kopie.statickeHodnoceni() == nove && kopie.hashHledani() == novyHash,
		"pracovni kopie zachova novou pozicni vahu");
}

static void pesaci()
{
	for (int barva = BILAF; barva <= CERNAF; barva++) {
		Sachovnice s(false);
		pozice(s, "7k/8/8/8/8/8/8/K7 w - - 0 1");
		int y = barva == BILAF ? 4 : 3;
		int smer = barva == BILAF ? -1 : 1;
		Pesak* p = new Pesak(barva, false);
		s.pozice[y][3] = p;
		double samotny = p->hodnotaPesaku(y, 3, &s, 0);
		s.pozice[y][4] = new Pesak(barva, false);
		double vedle = p->hodnotaPesaku(y, 3, &s, 0);
		over(vedle > samotny, "pesak vedle a neizolovany pesak maji bonus");
		s.pozice[y + 2 * smer][4] = s.pozice[y][4]; s.pozice[y][4] = NULL;
		double pred = p->hodnotaPesaku(y, 3, &s, 0);
		s.pozice[y - smer][4] = s.pozice[y + 2 * smer][4]; s.pozice[y + 2 * smer][4] = NULL;
		double kryty = p->hodnotaPesaku(y, 3, &s, 0);
		s.pozice[y + smer][4] = s.pozice[y - smer][4]; s.pozice[y - smer][4] = NULL;
		over(stejne(p->hodnotaPesaku(y, 3, &s, 0), pred), "pesak pred ma stejny bonus bez ohledu na vzdalenost");
		s.pozice[y - 2 * smer][4] = s.pozice[y + smer][4]; s.pozice[y + smer][4] = NULL;
		double pouzeSoused = p->hodnotaPesaku(y, 3, &s, 0);
		over(stejne(pred - pouzeSoused, 0.08), "bonusPred");
		over(stejne(kryty - pouzeSoused, 0.30), "bonusKryty z diagonalne stojiciho pesaka");
		over(stejne(vedle - pouzeSoused, 0.30), "bonusVedle");
		over(p->hodnotaFigurky(y, 3, &s, 0) > p->hodnotaFigurky(y, 3, &s, 1), "pesak lepsi v koncovce");
		s.pozice[y + smer][3] = new Pesak(1 - barva, false);
		over(p->hodnotaPesaku(y, 3, &s, 0) < pouzeSoused, "souperuv pesak pred zrusi volneho pesaka");
		delete s.pozice[y + smer][3]; s.pozice[y + smer][3] = NULL;
		double predPostupem = p->hodnotaPesaku(y, 3, &s, 0);
		s.pozice[y + smer][3] = p; s.pozice[y][3] = NULL;
		over(p->hodnotaPesaku(y + smer, 3, &s, 0) > predPostupem, "volny pesak ziskava postupem");
	}
}

static void kralove()
{
	Sachovnice s(false);
	pozice(s, "7k/8/8/8/8/8/8/6K1 w - - 0 1");
	Kral* k = static_cast<Kral*>(s.pozice[7][6]);
	double okrajEG = k->hodnotaFigurky(7, 6, &s, 0);
	double okrajMG = k->hodnotaFigurky(7, 6, &s, 1);
	s.pozice[4][3] = k; s.pozice[7][6] = NULL;
	over(k->hodnotaFigurky(4, 3, &s, 0) > okrajEG, "kral v koncovce do stredu");
	over(k->hodnotaFigurky(4, 3, &s, 1) < okrajMG, "kral v zahajeni zustava v bezpeci");
	pozice(s, "k7/8/8/8/8/8/8/6K1 w - - 0 1");
	k = static_cast<Kral*>(s.pozice[7][6]);
	double bezStitu = k->bezpecnostKrale(7, 6, &s, 1);
	for (int x = 5; x <= 7; x++) s.pozice[6][x] = new Pesak(BILAF, false);
	over(k->bezpecnostKrale(7, 6, &s, 1) > bezStitu, "pesakovy stit chrani krale");
	over(stejne(k->bezpecnostKrale(7, 6, &s, 0), 0), "bezpecnost plynule mizi v koncovce");
	over(stejne(k->bezpecnostKrale(7, 6, &s, 0.5), k->bezpecnostKrale(7, 6, &s, 1) / 2), "bezpecnost se skaluje podle faze");
	pozice(s, "k5r1/8/8/8/6p1/8/8/6K1 w - - 0 1");
	k = static_cast<Kral*>(s.pozice[7][6]);
	double blokovana = k->bezpecnostKrale(7, 6, &s, 1);
	over(!s.pozice[0][6]->ohrozujePolicko(0, 6, 6, 6, &s), "blokovana vez neutoci skrz pesaka");
	s.pozice[1][7] = s.pozice[4][6]; s.pozice[4][6] = NULL;
	over(s.pozice[0][6]->ohrozujePolicko(0, 6, 6, 6, &s), "otevrena draha veze utoci");
	over(k->bezpecnostKrale(7, 6, &s, 1) < blokovana, "skutecny utok snizuje bezpecnost");
	pozice(s, "k7/8/8/8/8/5N2/8/6K1 w - - 0 1");
	k = static_cast<Kral*>(s.pozice[7][6]);
	double sObranou = k->bezpecnostKrale(7, 6, &s, 1);
	delete s.pozice[5][5]; s.pozice[5][5] = NULL;
	over(sObranou > k->bezpecnostKrale(7, 6, &s, 1), "kryti okolnich poli chrani krale");
}

static void zonaDamy()
{
	int pocet = 0;
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
		if (Kralovna::jeVZone(3, 3, y, x)) ++pocet;
	over(pocet == 16, "zona damy je presne 4x4");
	over(Kralovna::jeVZone(3, 3, 1, 1) && Kralovna::jeVZone(3, 3, 4, 4) &&
		!Kralovna::jeVZone(3, 3, 5, 4), "hranice zony -2 az +1");
	for (int barva = BILAF; barva <= CERNAF; barva++) {
		Sachovnice s(false);
		pozice(s, "k7/8/8/8/8/8/8/7K w - - 0 1");
		Kralovna* q = new Kralovna(barva, false); s.pozice[3][3] = q;
		s.pozice[2][2] = new Kun(1 - barva, false);
		over(stejne(q->hodnotaZony(3, 3, &s), 0.35), "zona penalizuje souperovu figurku");
		int uvnitr = s.statickeHodnoceni();
		s.pozice[2][5] = s.pozice[2][2]; s.pozice[2][2] = NULL;
		int venku = s.statickeHodnoceni();
		over(barva == BILAF ? uvnitr > venku : uvnitr < venku, "zona ovlivnuje celkove hodnoceni se spravnym znamenkem");
		delete s.pozice[2][5]; s.pozice[2][5] = NULL;
		int kr = barva == BILAF ? 0 : 7;
		int kc = barva == BILAF ? 0 : 7;
		s.pozice[2][2] = s.pozice[kr][kc]; s.pozice[kr][kc] = NULL;
		over(stejne(q->hodnotaZony(3, 3, &s), 0.7), "kral ma dvojnasobnou penaltu zony");
	}
	Sachovnice s(false);
	pozice(s, "k7/8/8/3q4/8/8/2N4K/8 w - - 0 1");
	bool uvnitr = false, venku = false;
	for (const Tah& t : s.generujTahy(BILAF)) {
		if (t.fromY != 6 || t.fromX != 2) continue;
		if (t.toY == 4 && t.toX == 1) { uvnitr = true; over(t.priorita < 0, "tah do zony ma nizsi prioritu"); }
		if (t.toY == 5 && t.toX == 0) { venku = true; over(t.priorita == 0, "tah mimo zonu nema penaltu"); }
	}
	over(uvnitr && venku, "oba testovaci tahy zustavaji legalni");
}

static void remizy()
{
	Sachovnice s(false);
	Uint64 zacatek = s.hash;
	for (int i = 0; i < 2; i++) {
		tah(s, 7, 6, 5, 5); tah(s, 0, 6, 2, 5);
		tah(s, 5, 5, 7, 6); tah(s, 2, 5, 0, 6);
		over(s.jeRemizaOpakovanim() == (i == 1), "az treti vyskyt znamena remizu");
	}
	over(s.hash == zacatek && s.jeKonecHry(), "opakovani ukonci hru");
	over(!strcmp(s.textKonceHry(), "Remiza opakovani"), "UI rozlisuje opakovani");
	over(s.negaMax(2, -100000, 100000, s.barvicka) == 0, "hledani hodnoti opakovani nulou");
	over(s.najdiTahRobota().fromX == -1, "robot po remize nehraje");
	s.pohni(6, 4, 4, 4);
	s.klik(750, 750);
	over(s.hash == zacatek && s.tahZpet.size() == 8 && !s.vybrano, "dalsi tahy a kliknuti po remize jsou blokovany");
	s.tahniZpet();
	over(!s.jeRemiza(), "undo zrusi remizu");
	s.reset();
	over(!s.jeRemiza() && s.historieHash.size() == 1 && s.polotahyBezBrani == 0, "reset smaze historii remizy");
	s.polotahyBezBrani = 99;
	tah(s, 7, 6, 5, 5);
	over(s.jeRemizaFifty() && s.polotahyBezBrani == 100, "100 polotahu je 50 tahu kazde strany");
	over(!strcmp(s.textKonceHry(), "Remiza 50 tahu"), "UI rozlisuje 50 tahu");
	over(s.quiescence(-100000, 100000, s.barvicka, 0) == 0, "quiescence respektuje 50 tahu");
	s.tahniZpet();
	over(s.polotahyBezBrani == 99 && !s.jeRemizaFifty(), "undo obnovi pocitadlo 50 tahu");
	tah(s, 6, 4, 4, 4);
	over(s.polotahyBezBrani == 0, "tah pesakem nuluje pocitadlo");
	s.reset();
	pozice(s, "7k/8/8/8/8/8/n7/R6K w - - 99 1");
	tah(s, 7, 0, 6, 0);
	over(s.polotahyBezBrani == 0, "brani nuluje pocitadlo");
	s.tahniZpet();
	over(s.polotahyBezBrani == 99 && s.pozice[6][0]->kdoJsi() % 6 == 2, "undo brani obnovi figurku i pocitadlo");
}

static void enPassant()
{
	Sachovnice s(false);
	tah(s, 6, 4, 4, 4);
	over(s.enPassantX == 4 && s.indexEnPassant() == 64, "neproveditelny en passant nevstupuje do hashe");
	Uint64 hash = s.hash;
	s.enPassantX = s.enPassantY = -1; s.genHashForWholeTable();
	over(s.hash == hash, "bez moznosti brani jde o stejnou pozici");
	s.reset();
	pozice(s, "k7/3p4/8/4P3/8/8/8/7K b - - 12 1");
	tah(s, 1, 3, 3, 3);
	over(s.indexEnPassant() == 19 && maTah(s, 3, 4, 2, 3, true), "legalni en passant je v hashi i mezi branimi");
	hash = s.hash;
	std::vector<Uint64> historie = s.historieHash;
	s.enPassantX = s.enPassantY = -1; s.genHashForWholeTable();
	over(s.hash != hash, "legalni en passant rozlisuje pozice");
	s.enPassantX = 3; s.enPassantY = 2; s.genHashForWholeTable();
	tah(s, 3, 4, 2, 3);
	over(!s.pozice[3][3] && s.polotahyBezBrani == 0, "en passant odebere spravneho pesaka");
	s.tahniZpet();
	over(s.hash == hash && s.historieHash == historie && s.pozice[3][3], "undo en passant obnovi vse");
	s.tahniZpet();
	pozice(s, "k3r3/3p4/8/4P3/8/8/8/4K3 b - - 0 1");
	tah(s, 1, 3, 3, 3);
	over(s.indexEnPassant() == 64 && !maTah(s, 3, 4, 2, 3), "vazany pesak nema legalni en passant");
	hash = s.hash;
	s.enPassantX = s.enPassantY = -1; s.genHashForWholeTable();
	over(s.hash == hash, "nelegalni en passant nemení hash");
	s.reset();
	pozice(s, "k7/8/8/r4pPK/8/8/8/8 w - f6 0 1");
	over(s.indexEnPassant() == 64 && !maTah(s, 3, 6, 2, 5), "en passant nesmi odkryt vodorovny sach");
}

static void rosadaAPromoce()
{
	Sachovnice s(false);
	pozice(s, "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
	Uint64 hash = s.hash;
	int prava = s.pravaRosady();
	tah(s, 7, 4, 7, 6);
	over(s.pozice[7][5] && !s.pozice[7][7], "rosada presune vez");
	s.tahniZpet();
	over(s.hash == hash && s.pravaRosady() == prava, "undo rosady obnovi hash i prava");
	tah(s, 7, 4, 7, 2); s.tahniZpet();
	over(s.hash == hash && s.pravaRosady() == prava, "undo dlouhe rosady");
	tah(s, 7, 7, 6, 7); tah(s, 0, 4, 1, 4);
	tah(s, 6, 7, 7, 7); tah(s, 1, 4, 0, 4);
	over(s.hash != hash && !s.jeRemizaOpakovanim(), "stejne figurky s jinymi pravy rosady nejsou opakovani");
	for (int i = 0; i < 4; i++) s.tahniZpet();
	over(s.hash == hash && s.pravaRosady() == prava, "undo celeho cyklu obnovi prava");
	pozice(s, "k4r2/8/8/8/8/8/8/4K2R w K - 0 1");
	over(!maTah(s, 7, 4, 7, 6), "rosada pres napadene pole zakazana");
	pozice(s, "7k/P7/8/8/8/8/8/7K w - - 63 1");
	Figurka* pesak = s.pozice[1][0];
	pesak->hodnotaKoncovka = 14;
	hash = s.hash;
	for (int typ = 1; typ <= 4; typ++) {
		s.pohni(1, 0, 0, 0, typ);
		over(s.pozice[0][0]->kdoJsi() % 6 == typ && s.polotahyBezBrani == 0, "vsechny druhy promoce");
		Uint64 poPromoci = s.hash; s.genHashForWholeTable();
		over(s.hash == poPromoci, "hash po promoci");
		s.tahniZpet();
		over(s.hash == hash && s.pozice[1][0] == pesak && pesak->hodnotaKoncovka == 14 &&
			s.polotahyBezBrani == 63, "undo promoce obnovi puvodniho pesaka a hodnoty");
	}
	s.pohni(1, 0, 0, 0, 4);
	s.reset(); // Kontrola vlastnictvi puvodniho pesaka pod sanitizery.
}

static void hledani()
{
	Sachovnice s(false);
	pozice(s, "7k/8/8/8/8/8/8/R6K w - - 0 1");
	int vyhra = s.negaMax(1, -100000, 100000, BILAF);
	over(vyhra > 0, "hledani vidi materialni vyhodu");
	Uint64 klic = s.hashHledani();
	s.polotahyBezBrani = 99;
	over(s.hashHledani() != klic, "klic hledani rozlisuje pocitadlo remizy");
	over(s.negaMax(1, -100000, 100000, BILAF) == 0, "stary zaznam tabulky neprekryje remizu v dalsim tahu");
	s.polotahyBezBrani = 4;
	klic = s.hashHledani();
	s.historieHash.insert(s.historieHash.begin(), s.hash);
	over(s.hashHledani() != klic, "klic hledani rozlisuje historii opakovani");
	pozice(s, "7k/6Q1/5K2/8/8/8/8/8 b - - 100 1");
	over(!strcmp(s.textKonceHry(), "Mat") && s.hodnotaSachovnice() == 99999, "mat ma prednost pred remizou");
	over(s.negaMax(1, -100000, 100000, CERNAF) == -99999, "hledani respektuje mat na hranici 50 tahu");
	pozice(s, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
	over(!strcmp(s.textKonceHry(), "Remiza pat") && s.jeKonecHry(), "pat ukonci hru");
	over(s.quiescence(-10000, -5000, CERNAF, 0) == 0, "pat se zkontroluje pred statickym orezanim");
}


static int klicTahu(const Tah& t)
{
	return (((t.fromY * 8 + t.fromX) * 64 + t.toY * 8 + t.toX) * 5) + t.promoceTyp;
}

// Nezavisla kontrola novych generatoru puvodnim zkousenim vsech cilovych poli.
static void porovnejGeneratory(Sachovnice& s, bool jenBrani)
{
	std::vector<int> stare, nove;
	Uint64 hash = s.hash;
	int hodnota = s.statickeHodnoceni();
	for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
		Figurka* f = s.pozice[r][c];
		if (!f || f->barva != s.barvicka) continue;
		for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
			bool promoce = f->kdoJsi() % 6 == 0 && (y == 0 || y == 7);
			bool enPassant = f->kdoJsi() % 6 == 0 && x == s.enPassantX &&
				y == s.enPassantY && abs(x - c) == 1 && !s.pozice[y][x];
			if (jenBrani && !s.pozice[y][x] && !promoce && !enPassant) continue;
			if (!f->validniTah(r, c, y, x, &s) || !f->validniTahSach(r, c, y, x, &s)) continue;
			Tah t = {};
			t.fromY = r; t.fromX = c; t.toY = y; t.toX = x;
			for (int typ = promoce ? 1 : 4; typ <= 4; typ++) {
				t.promoceTyp = typ;
				stare.push_back(klicTahu(t));
			}
		}
	}
	for (const Tah& t : s.generujTahy(s.barvicka, jenBrani)) nove.push_back(klicTahu(t));
	std::sort(stare.begin(), stare.end());
	std::sort(nove.begin(), nove.end());
	over(stare == nove, "prime generatory vraceji stejne tahy jako vycerpavajici kontrola");
	over(std::adjacent_find(nove.begin(), nove.end()) == nove.end(), "generator nema duplicitni tahy");
	over(s.hash == hash && s.statickeHodnoceni() == hodnota, "generovani nemeni pozici");
}

static void generatory()
{
	const char* feny[] = {
		"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
		"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1",
		"k7/8/8/3pP3/8/8/8/7K w - d6 0 1",
		"k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
		"1r5k/P7/8/8/8/8/7p/K5R1 w - - 0 1",
		"1r5k/P7/8/8/8/8/7p/K5R1 b - - 0 1",
		"k7/8/8/r4pPK/8/8/8/8 w - f6 0 1",
		"k4r2/8/8/8/8/8/8/4K2R w K - 0 1"
	};
	for (const char* fen : feny) {
		Sachovnice s(false);
		pozice(s, fen);
		porovnejGeneratory(s, false);
		porovnejGeneratory(s, true);
		for (const Tah& t : s.generujTahy(s.barvicka)) {
			s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
			porovnejGeneratory(s, false);
			porovnejGeneratory(s, true);
			s.tahniZpet();
		}
	}
}

static void vzdalenostMatu()
{
	Sachovnice s(false);
	pozice(s, "7k/8/5K2/6Q1/8/8/8/8 w - - 0 1");
	tah(s, 3, 6, 1, 6); // Qg7#
	int rychly = -s.negaMax(0, -100000, 100000, CERNAF, 1);
	s.tahniZpet();
	tah(s, 3, 6, 4, 6); // Qg4, Kh7, Qg7#
	int pomaly = -s.negaMax(3, -100000, 100000, CERNAF, 1);
	s.tahniZpet();
	over(rychly == 99998 && pomaly == 99996 && rychly > pomaly, "kratsi mat ma vyssi hodnotu");
	Tah nejlepsi = s.najdiTahRobota(10000, 4, 2, false);
	s.konecHledani = std::chrono::steady_clock::time_point::max();
	over(nejlepsi.hodnota == rychly, "robot vybere nejrychlejsi mat");
	tah(s, nejlepsi.fromY, nejlepsi.fromX, nejlepsi.toY, nejlepsi.toX);
	over(s.jeMat(CERNAF), "vybrany tah opravdu dava mat");
	s.tahniZpet();

	int koren = s.negaMax(2, -100000, 100000, BILAF, 0);
	Uint64 zasahy = s.statistiky.zasahyTabulky;
	int hloubeji = s.negaMax(2, -100000, 100000, BILAF, 4);
	over(koren == 99998 && hloubeji == 99994 && s.statistiky.zasahyTabulky > zasahy,
		"kladny mat se pri nacteni z tabulky prepocita na vzdalenost od korene");

	pozice(s, "7k/8/5K2/6Q1/8/8/8/8 b - - 0 1");
	koren = s.negaMax(3, -100000, 100000, CERNAF, 0);
	zasahy = s.statistiky.zasahyTabulky;
	hloubeji = s.negaMax(3, -100000, 100000, CERNAF, 4);
	over(koren == -99997 && hloubeji == -99993 && s.statistiky.zasahyTabulky > zasahy,
		"zaporny mat se pri nacteni z tabulky prepocita a pozdejsi prohra je lepsi");

	pozice(s, "7k/8/5K2/4Q3/8/8/8/8 b - - 0 1");
	nejlepsi = s.najdiTahRobota(10000, 6, 1, false);
	// Kg8 i Kh7 vedou pri uplnem prohledani ke stejne vzdalenosti matu.
	over(((nejlepsi.toY == 0 && nejlepsi.toX == 6) || (nejlepsi.toY == 1 && nejlepsi.toX == 7)) &&
		nejlepsi.hodnota == -99995, "shodne dlouhe obrany jsou obe pripustne");
	pozice(s, "7k/8/8/5K2/3Q4/8/8/8 b - - 0 1");
	nejlepsi = s.najdiTahRobota(30000, 4, 1, false);
	over(nejlepsi.toY == 1 && nejlepsi.toX == 7 && nejlepsi.hodnota == -99993,
		"Kh7 odlozi mat na sest polotahu, Kg8 prohrava za ctyri");

	pozice(s, "7k/8/8/8/8/8/8/R6K w - - 0 1");
	s.konecHledani = std::chrono::steady_clock::time_point::max();
	koren = s.negaMax(2, -100000, 100000, BILAF, 0);
	over(s.negaMax(2, -100000, 100000, BILAF, 4) == koren, "bezna hodnota z tabulky se vzdalenosti nemeni");
}

static void pracovniciAStatistiky()
{
	Sachovnice s(false);
	Uint64 hash = s.hash;
	std::vector<Uint64> historie = s.historieHash;
	Tah jeden = s.najdiTahRobota(10000, 3, 1, false);
	over(s.statistiky.dokoncenaHloubka == 3 && s.statistiky.pocetPracovniku == 1,
		"hledani dokonci zadane hloubky se zadanym poctem pracovniku");
	over(s.statistiky.pocetPozic > 0 && s.statistiky.casMs > 0 &&
		s.statistiky.zasahyTabulky > 0, "mereni pozic a casu i znovupouziti tabulky mezi hloubkami");
	over(s.prubehHledani.size() == 3, "statistiky obsahují kazdou dokoncenu hloubku");
	for (size_t i = 1; i < s.prubehHledani.size(); i++) {
		over(s.prubehHledani[i].pocetPozic > s.prubehHledani[i-1].pocetPozic &&
			s.prubehHledani[i].casMs >= s.prubehHledani[i-1].casMs,
			"prubezne statistiky jsou kumulativni");
	}
	Tah vice = s.najdiTahRobota(10000, 3, 3, false);
	over(vice.hodnota == jeden.hodnota && s.statistiky.dokoncenaHloubka == 3 &&
		s.statistiky.pocetPracovniku == 3, "vice pracovniku dava stejny vysledek hledani");
	over(maTah(s, vice.fromY, vice.fromX, vice.toY, vice.toX), "paralelni hledani vraci legalni tah");
	over(s.hash == hash && s.historieHash == historie && s.tahZpet.empty(),
		"pracovnici nemeni puvodni sachovnici");

	Tah bezCasu = s.najdiTahRobota(0, 32, 3, false);
	over(maTah(s, bezCasu.fromY, bezCasu.fromX, bezCasu.toY, bezCasu.toX) &&
		s.statistiky.dokoncenaHloubka == 0 && s.statistiky.pocetPozic == 0 &&
		s.statistiky.pocetPracovniku == 0, "nulovy cas vrati legalni tah bez spousteni pracovniku");
	Tah kratky = s.najdiTahRobota(25, 32, 3, false);
	over(maTah(s, kratky.fromY, kratky.fromX, kratky.toY, kratky.toX) &&
		s.hash == hash && s.historieHash == historie, "timeout bezpecne ukonci pracovniky a zachova stav");
	over(s.prubehHledani.size() == size_t(s.statistiky.dokoncenaHloubka),
		"nedokoncena hloubka nenahradi posledni vysledek");
	if (!s.prubehHledani.empty())
		over(kratky.hodnota == s.prubehHledani.back().hodnota, "po timeoutu zustane posledni dokonceny tah");

	Tah znovu = s.najdiTahRobota(10000, 2, 2, false);
	over(s.statistiky.dokoncenaHloubka == 2 && maTah(s, znovu.fromY, znovu.fromX, znovu.toY, znovu.toX),
		"dalsi hledani po timeoutu znovu funguje");
	Tah zKnihy = s.najdiTahRobota(0, 32, 1, true);
	over(s.statistiky.zKnihy && s.statistiky.dokoncenaHloubka == 0 && s.statistiky.pocetPozic == 0 &&
		zKnihy.fromX >= 0, "tah z knihy se nevydava za prohledanou hloubku");
}

static unsigned long perft(Sachovnice& s, int hloubka)
{
	if (hloubka == 0) return 1;
	Uint64 hash = s.hash;
	size_t historie = s.historieHash.size();
	unsigned long pocet = 0;
	for (const Tah& t : s.generujTahy(s.barvicka)) {
		s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
		pocet += perft(s, hloubka - 1);
		s.tahniZpet();
		over(s.hash == hash && s.historieHash.size() == historie, "perft undo zachova stav");
	}
	return pocet;
}

static void novaHodnoceni()
{
	Sachovnice s(false);
	for (int barva = BILAF; barva <= CERNAF; barva++) {
		pozice(s, "7k/8/8/8/8/8/8/K7 w - - 0 1");
		int y = barva == BILAF ? 4 : 3, smer = barva == BILAF ? -1 : 1;
		Pesak* p = new Pesak(barva, false); s.pozice[y][3] = p;
		double samotny = p->hodnotaStruktury(y, 3, &s, 0);
		s.pozice[y + smer][3] = new Pesak(barva, false);
		over(p->hodnotaStruktury(y, 3, &s, 0) < samotny && !p->jeVolny(y, 3, &s), "zdvojeny zadni pesak je slabsi a neni volny");
		delete s.pozice[y + smer][3]; s.pozice[y + smer][3] = new Kun(1 - barva, false);
		over(p->hodnotaStruktury(y, 3, &s, 0) < samotny, "blokada snizuje hodnotu volneho pesaka");
		delete s.pozice[y + smer][3]; s.pozice[y + smer][3] = NULL;
		s.pozice[y + 2 * smer][4] = new Pesak(1 - barva, false);
		over(p->hodnotaStruktury(y, 3, &s, 0) < samotny, "zaostaly pesak ma napadeny postup");
		delete s.pozice[y + 2 * smer][4]; s.pozice[y + 2 * smer][4] = NULL;
		s.pozice[y][2] = new Pesak(barva, false);
		over(p->hodnotaStruktury(y, 3, &s, 0) > samotny, "spojeni ostrovu zrusi dalsi poplatek");

		pozice(s, "7k/8/8/8/8/8/8/K7 w - - 0 1");
		Kun* k = new Kun(barva, false); s.pozice[y][3] = k;
		over(stejne(k->bonusOpornyBod(y, 3, &s), 0), "nekryty kun neni oporny bod");
		s.pozice[y - smer][2] = new Pesak(barva, false);
		over(k->bonusOpornyBod(y, 3, &s) > 0, "kryty centralni kun ma oporny bod");
		s.pozice[y + 2 * smer][4] = new Pesak(1 - barva, false);
		over(stejne(k->bonusOpornyBod(y, 3, &s), 0), "souperuv pesak muze oporny bod vyhnat");
	}
	pozice(s, "7k/8/8/8/8/8/8/K2R4 w - - 0 1");
	Vez* v = static_cast<Vez*>(s.pozice[7][3]);
	double otevreny = v->aktivitaVeze(7, 3, &s, 1);
	s.pozice[2][3] = new Pesak(CERNAF, false);
	double polootevreny = v->aktivitaVeze(7, 3, &s, 1);
	s.pozice[5][3] = new Pesak(BILAF, false);
	over(otevreny > polootevreny && polootevreny > v->aktivitaVeze(7, 3, &s, 1), "vez otevreny > polootevreny > zavreny sloupec");
	delete s.pozice[2][3]; s.pozice[2][3] = NULL;
	double zaPesakem = v->aktivitaVeze(7, 3, &s, 0);
	s.pozice[5][4] = s.pozice[5][3]; s.pozice[5][3] = NULL;
	s.pozice[6][3] = new Pesak(CERNAF, false); // zabrani vyhode otevreneho sloupce
	over(zaPesakem > v->aktivitaVeze(7, 3, &s, 0), "vez za volnym pesakem je aktivni");
	pozice(s, "7k/8/8/8/3Q4/8/PPP5/1K6 w - - 0 1");
	Kralovna* q = static_cast<Kralovna*>(s.pozice[4][3]);
	double pohyb = q->pohyblivost(4, 3, &s, 1);
	over(pohyb > 0, "bezpecny kral dovoluje mobilitu damy");
	s.pozice[4][2] = new Pesak(BILAF, false);
	over(q->pohyblivost(4, 3, &s, 1) < pohyb, "mobilita damy respektuje blokady");
	pozice(s, "1r5k/8/8/8/3Q4/8/8/1K6 w - - 0 1");
	q = static_cast<Kralovna*>(s.pozice[4][3]);
	over(stejne(q->pohyblivost(4, 3, &s, 1), 0), "ohrozeny kral vypne bonus mobility damy");
	pozice(s, "7k/8/8/3pPP2/4K3/8/Q7/8 w - - 0 1");
	q = static_cast<Kralovna*>(s.pozice[6][0]);
	over(s.jeSach(BILAF) && stejne(q->pohyblivost(6, 0, &s, 0), 0), "sach vypne bonus damy i pri nulove vaze stitu v koncovce");
	pozice(s, "8/8/8/8/4P2k/8/8/K7 w - - 0 1");
	Pesak* p = static_cast<Pesak*>(s.pozice[4][4]);
	double zavod = p->zavodPesaka(4, 4, &s);
	s.barvicka = CERNAF;
	over(zavod > p->zavodPesaka(4, 4, &s), "ctverec pesaka respektuje stranu na tahu");
	pozice(s, "8/4k3/8/4K3/4P3/8/8/8 b - - 0 1");
	Kral* k = static_cast<Kral*>(s.pozice[3][4]);
	double opozice = k->pesakovaKoncovka(3, 4, &s);
	s.barvicka = BILAF;
	over(opozice > k->pesakovaKoncovka(3, 4, &s), "opozice zavisi na tahu");
}

static void materialAKniha()
{
	Sachovnice s(false);
	const char* remizy[] = {
		"7k/8/8/8/8/8/8/K7 w - - 0 1", "7k/8/8/8/8/8/8/KN6 w - - 0 1",
		"7k/8/8/8/8/8/8/KB6 w - - 0 1", "7k/8/4b3/8/8/8/8/KB6 w - - 0 1"
	};
	for (const char* fen : remizy) {
		pozice(s, fen);
		over(s.jeRemizaMaterialem() && s.jeKonecHry() && !strcmp(s.textKonceHry(), "Remiza material"), "mrtvy material ukonci hru");
		over(s.negaMax(2, -100000, 100000, s.barvicka) == 0 && s.najdiTahRobota().fromX == -1, "robot respektuje materialni remizu");
	}
	const char* zive[] = {
		"7k/8/8/8/8/8/8/KNN5 w - - 0 1", "7k/8/3b4/8/8/8/8/KB6 w - - 0 1",
		"7k/8/8/8/8/8/8/KBN5 w - - 0 1", "7k/8/8/8/8/8/P7/K7 w - - 0 1"
	};
	for (const char* fen : zive) { pozice(s, fen); over(!s.jeRemizaMaterialem(), "mozny mat se neoznaci za mrtvou pozici"); }
	s.reset();
	Tah kniha;
	over(s.tahZOteviraciKnihy(kniha), "vychozi kniha existuje");
	tah(s, 6, 4, 4, 4);
	Sachovnice kopie(s, true);
	over(kopie.tahZpet.empty() && kopie.tahZOteviraciKnihy(kniha) && kniha.fromY == 1, "kniha funguje v AI kopii bez historie tahu");
	Tah odpoved = kopie.najdiTahRobota(1000, 2, 1, true);
	over(kopie.statistiky.kandidatiKnihy > 0 && maTah(kopie, odpoved.fromY, odpoved.fromX, odpoved.toY, odpoved.toX), "robot opravdu pouzije legalni cernou odpoved");
	s.reset();
	pozice(s, "7k/8/8/8/8/8/4P3/K7 w - - 0 1");
	over(!s.tahZOteviraciKnihy(kniha), "jina pozice nedostane tah z knihy jen protoze e4 je legalni");
}

static void poradiKnihy()
{
    Sachovnice start(false);
    for (const Tah& prvni : start.generujTahy(BILAF)) {
        Sachovnice s(start, true);
        s.pohni(prvni.fromY, prvni.fromX, prvni.toY, prvni.toX);
        Tah t = s.najdiTahRobota(100, 2, 1, true);
        over(s.statistiky.kandidatiKnihy > 0 && maTah(s, t.fromY, t.fromX, t.toY, t.toX),
            "kniha odpovida na vsech 20 legalnich prvnich tahu bileho");
    }
    const char* prohozene[] = {
        "e2e4 e7e5 d2d3", // treti tah Nf3/d3 v opacnem poradi
        "e2e4 e7e5 d2d3 b8c6 g1f3",
        "d2d4 d7d5 c2c4 e7e6 c1g5", // Bg5 pred Nc3
        "d2d4 d7d5 c2c4 e7e6 c1g5 g8f6 b1c3",
        "d2d4 d7d5 c1f4 g8f6 g1f3", // Nf3 pred e3
        "d2d4 d7d5 c1f4 g8f6 g1f3 c7c5 e2e3",
        "c2c4 e7e5 b1c3 g8f6 g2g3 d7d5 c4d5 f6d5 g1f3", // Nf3 pred Bg2
        "e2e4 e7e5 f1c4 b8c6 g1f3" // zpet do teze pozice jinym poradim
    };
    for (const char* zapis : prohozene) {
        Sachovnice s(false);
        std::istringstream vstup(zapis); std::string z;
        while (vstup >> z) {
            Tah t = nactiTah(s, z);
            s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
        }
        Sachovnice kopie(s, true);
        const std::string fen = zapisFen(kopie);
        const Uint64 hash = kopie.hash;
        const auto historie = kopie.historieHash;
        Tah t = kopie.najdiTahRobota(100, 2, 1, true);
        if (!kopie.statistiky.kandidatiKnihy) fprintf(stderr, "Mimo knihu: %s\n", zapis);
        over(kopie.statistiky.kandidatiKnihy > 0 && maTah(kopie, t.fromY, t.fromX, t.toY, t.toX),
            "prohozene tahy zustavaji v knize vcetne mezilehle pozice");
        over(kopie.tahZpet.empty() && zapisFen(kopie) == fen && kopie.hash == hash &&
            kopie.historieHash == historie, "transpozice nepotrebuje ani nemeni historii AI kopie");
    }
    Sachovnice s(false);
    tah(s, 6, 3, 4, 3);
    Tah sEP, bezEP;
    over(s.tahZOteviraciKnihy(sEP), "d4 ma knihovni odpoved");
    s.enPassantX = s.enPassantY = -1;
    over(s.tahZOteviraciKnihy(bezEP) && zapisTahu(sEP) == zapisTahu(bezEP),
        "nevyuzitelne en passant nerozbije shodu pozice");
    s.pozice[7][4]->tah = 1;
    over(!s.tahZOteviraciKnihy(bezEP), "odlisna prava rosady se nespojuji");

    Sachovnice ep(false);
    std::istringstream gambit("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 g1f3 f8e7 d2d4 e8g8 f1d3 f7f5");
    std::string z;
    while (gambit >> z) { Tah t = nactiTah(ep, z); ep.pohni(t.fromY, t.fromX, t.toY, t.toX); }
    over(ep.tahZOteviraciKnihy(sEP) && zapisTahu(sEP) == "e5f6", "kniha rozpoznava skutecne en passant");
    ep.enPassantX = ep.enPassantY = -1;
    over(!ep.tahZOteviraciKnihy(bezEP), "bez prava en passant se nevrati zakazane brani");
    Sachovnice mimo(false);
    tah(mimo, 6, 4, 4, 4); tah(mimo, 1, 4, 3, 4); tah(mimo, 6, 0, 5, 0);
    over(!mimo.tahZOteviraciKnihy(bezEP), "neznama odbocka se neshoduje pouze podle prvniho tahu");
}

static void rozsirenaKniha()
{
	std::set<std::string> nazvy, varianty;
	std::set<Uint64> cernePozice;
	int nejdelsi = 0, nejdelsiCerna = 0, cerneVetve = 0, overeneTahy = 0;
	for (const VariantaKnihy& v : variantyKnihy()) {
		over(nazvy.insert(v.jmeno).second && varianty.insert(v.tahy).second, "varianty knihy nejsou duplicitni");
		srand(1);
		Sachovnice s(false);
		s.tabulka.reset(new TranspozicniTabulka(1));
		std::istringstream vstup(v.tahy);
		std::string zapis;
		bool cernaVetev = true;
		int delka = 0;
		while (vstup >> zapis) {
			Tah skutecny = nactiTah(s, zapis), knihovni;
			over(!s.jeKonecHry() && s.tahZOteviraciKnihy(knihovni), "kazdy prefix varianty ma pokracovani v knize");
			nactiTah(s, zapisTahu(knihovni));
			if (s.barvicka == CERNAF) {
				cernePozice.insert(s.hash);
				if (zapisTahu(knihovni) != zapis) cernaVetev = false;
			}
			s.pohni(skutecny.fromY, skutecny.fromX, skutecny.toY, skutecny.toX, skutecny.promoceTyp);
			++delka; ++overeneTahy;
		}
		over(delka >= 18, "zadna nova varianta nekonci pred devatym tahem");
		nejdelsi = std::max(nejdelsi, delka);
		if (cernaVetev) { ++cerneVetve; nejdelsiCerna = std::max(nejdelsiCerna, delka); }
	}
	over(varianty.size() >= 80 && cernePozice.size() >= 400, "kniha pokryva mnoho odlisnych cernych pozic");
	over(cerneVetve >= 40 && nejdelsiCerna >= 28 && nejdelsi >= 36,
		"delsi vetve jsou dosazitelne skutecnymi prioritami cerneho");
	// Souper smi volit jine bile tahy nez prvni variantu knihy.
	const char* scenare[] = {
		"e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6", // spanelska vymenna
		"e2e4 e7e5 g1f3 b8c6 d2d4", // skotska
		"e2e4 e7e5 b1c3 g8f6 f2f4", // vidensky gambit
		"e2e4 e7e5 f2f4", // kralovsky gambit
		"d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 f1d3", // Londyn
		"d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c4d5", // QGD vymenna
		"e2e4 e7e5 d1h5 b8c6 f1c4" // hrozba matu na f7
	};
	for (const char* scenar : scenare) {
		Sachovnice s(false);
		std::istringstream vstup(scenar); std::string z;
		while (vstup >> z) { Tah t = nactiTah(s, z); s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp); }
		Sachovnice kopie(s, true);
		std::string pred = zapisFen(kopie); auto historie = kopie.historieHash;
		Tah t = kopie.najdiTahRobota(100, 2, 1, true);
		nactiTah(kopie, zapisTahu(t));
		over(kopie.statistiky.kandidatiKnihy > 0 && kopie.statistiky.pocetPozic > 0 && pred == zapisFen(kopie) &&
			historie == kopie.historieHash, "cerny robot pouziva nove odbocky i v kopii bez historie tahu");
	}
	Sachovnice dlouha(false);
	std::istringstream hlavni(variantyKnihy().front().tahy);
	std::string z;
	int ply = 0;
	while (hlavni >> z) {
		Tah t = dlouha.najdiTahRobota(0, 0, 1, true);
		over(dlouha.statistiky.zKnihy && zapisTahu(t) == z, "robot zustava v hlavni knize i po sestem tahu");
		dlouha.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
		++ply;
	}
	over(ply >= 24, "hlavni varianta pokryva alespon dvanact tahu obou stran");
	printf("Kniha: %zu variant, %d legalnich polotahu, %zu cernych pozic, %d dosazitelnych cernych vetvi, hloubka %d/%d polotahu\n",
		varianty.size(), overeneTahy, cernePozice.size(), cerneVetve, nejdelsiCerna, nejdelsi);
}

static void taktikaATabulka()
{
	Sachovnice s(false);
	pozice(s, "4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1");
	int uplneHledani = -100000;
	for (const Tah& t : s.generujTahy(s.barvicka)) {
		s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
		uplneHledani = std::max(uplneHledani, -s.negaMax(1, -100000, 100000, s.barvicka, 1));
		s.tahniZpet();
	}
	s.tabulka->vymaz();
	Tah sOrezanim = s.najdiTahRobota(10000, 2, 3, false);
	over(s.statistiky.dokoncenaHloubka == 2 && sOrezanim.hodnota == uplneHledani &&
		sOrezanim.toY == 3 && sOrezanim.toX == 3, "korenova alpha a vice pracovniku zachovaji optimum uplneho hledani");
	s.konecHledani = std::chrono::steady_clock::time_point::max();
	const char* specialniSachy[] = {
		"5k2/8/8/8/8/8/8/4K2R w K - 0 1",
		"8/8/8/R2pP2k/8/8/8/7K w - d6 0 1",
		"7k/5P2/8/8/8/8/8/K7 w - - 0 1"
	};
	for (const char* fen : specialniSachy) {
		pozice(s, fen);
		std::vector<Tah> tahy = s.generujTahy(s.barvicka);
		s.seradTahy(tahy, 0);
		for (const Tah& t : tahy) {
			Uint64 hash = s.hash;
			s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
			over(t.davaSach == s.jeSach(s.barvicka), "razeni vidi sach rosadou, en passant i kazdou promoci");
			s.tahniZpet();
			over(s.hash == hash && s.tahZpet.empty(), "razeni a overeni sachu zachova stav");
		}
	}
	pozice(s, "8/k1P5/2K5/8/8/8/8/8 w - - 0 1");
	Tah podpromoce = s.najdiTahRobota(10000, 2, 1, false);
	over(podpromoce.promoce && podpromoce.promoceTyp == 1, "robot zvoli vez misto patove promoce na damu");
	s.konecHledani = std::chrono::steady_clock::time_point::max();
	pozice(s, "7k/8/5K2/6Q1/8/8/8/8 w - - 0 1");
	Uint64 hash = s.hash;
	over(s.quiescence(-100000, 100000, BILAF, 0) == 99998 && s.statistiky.ticheSachy > 0,
		"quiescence vidi tichy mat Qg7");
	over(s.hash == hash && s.tahZpet.empty(), "quiescence vraci vsechny tahy zpet");
	pozice(s, "7k/P7/8/8/8/8/8/7K w - - 0 1");
	int statika = s.statickeHodnoceni();
	over(s.quiescence(-100000, 100000, BILAF, 0) > statika + 500, "quiescence prohledava i tichou promoci");
	pozice(s, "7k/8/5K2/6Q1/8/8/8/8 w - - 0 1");
	s.statistiky = StatistikyHledani();
	over(s.negaMax(1, -100000, 100000, BILAF) == 99998 && s.statistiky.prodlouzeni > 0, "forcing tahy maji omezene prodlouzeni");
	std::vector<Tah> tahy = s.generujTahy(BILAF);
	s.seradTahy(tahy, 0);
	over(tahy.front().davaSach && s.hash == s.historieHash.back() && s.tahZpet.empty(), "sachy se radi vpredu a razeni zachova pozici");
	Sachovnice kopie(s, true);
	over(kopie.tabulka == s.tabulka && s.tabulka->velikostBajtu() <= 16 * 1024 * 1024, "AI kopie sdili jednu omezenou tabulku");
	kopie.negaMax(1, -100000, 100000, BILAF);
	over(kopie.statistiky.zasahyTabulky > 0, "vysledek prezije zanik pracovniku i kopii");
	Uint64 klic = kopie.hashHledani();
	kopie.nastaveni.zonaDamy = 0.5;
	over(kopie.hashHledani() != klic, "jine vahy hodnoceni maji jiny klic tabulky");
	TranspozicniTabulka tabulka(1);
	Hashtable zaznam; zaznam.tahHash = 42; zaznam.hloubka = 8; zaznam.typ = 0; zaznam.hodnota = 123;
	tabulka.uloz(zaznam);
	zaznam.hloubka = 2; zaznam.typ = 1; zaznam.hodnota = 40;
	tabulka.uloz(zaznam);
	over(tabulka.najdi(42, zaznam) && zaznam.hloubka == 8 && zaznam.hodnota == 123, "melka mez nezahodi hluboky presny zaznam");
	for (int i = 0; i < 4; i++) tabulka.novaGenerace();
	// Vsechny tri klice patri do stejneho dvouprvkoveho kosiku.
	zaznam.tahHash = 42 + tabulka.velikostBajtu() / sizeof(Hashtable) / 2;
	zaznam.hloubka = 2; tabulka.uloz(zaznam);
	zaznam.tahHash += tabulka.velikostBajtu() / sizeof(Hashtable) / 2;
	tabulka.uloz(zaznam);
	over(!tabulka.najdi(42, zaznam), "stary zaznam uvolni misto nove generaci");
	tabulka.vymaz();
	over(!tabulka.najdi(zaznam.tahHash, zaznam), "reset tabulky vymaze zaznamy");
}

static void pvsAQuiescence()
{
	const char* feny[] = {
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
		"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
		"4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1",
		"8/k1P5/2K5/8/8/8/8/8 w - - 0 1",
		"k7/8/8/3pP3/8/8/8/7K w - d6 0 1",
		"7k/8/8/5K2/3Q4/8/8/8 b - - 0 1",
		"7k/8/8/8/8/8/7P/K7 w - - 0 1",
		"8/4k3/8/4K3/4P3/8/8/8 w - - 0 1",
		"6k1/5ppp/8/3r4/3P4/8/5PPP/3R2K1 w - - 0 1"
	};
	Uint64 pokusy = 0, opakovani = 0, jenBrani = 0;
	for (const char* fen : feny) {
		Sachovnice s(false);
		pozice(s, fen);
		Uint64 hash = s.hash;
		std::vector<Uint64> historie = s.historieHash;
		over(s.maLegalniTah(s.barvicka) == !s.generujTahy(s.barvicka).empty(), "rychly test existence tahu souhlasi s generatorem");
		s.nastaveniHledani.hlavniVarianta = false;
		s.nastaveniHledani.rychlaQuiescence = false;
		int reference = s.negaMax(3, -100000, 100000, s.barvicka);
		int klid = s.quiescence(-100000, 100000, s.barvicka, 3, 1);
		s.tabulka->vymaz();
		s.nastaveniHledani = NastaveniHledani();
		s.statistiky = StatistikyHledani();
		over(s.negaMax(3, -100000, 100000, s.barvicka) == reference, "PVS zachovava hodnotu uplneho alpha-beta hledani");
		over(s.quiescence(-100000, 100000, s.barvicka, 3, 1) == klid, "capture-only quiescence zachovava hodnotu");
		pokusy += s.statistiky.pvsPokusy;
		opakovani += s.statistiky.pvsOpakovani;
		jenBrani += s.statistiky.qJenBrani;
		// Meze nemuseji vracet stejne cislo, ale museji spravne rozhodnout o odriznuti.
		for (int alpha : {reference - 20, reference + 20}) {
			s.tabulka->vymaz();
			int vysledek = s.negaMax(3, alpha, alpha + 1, s.barvicka);
			over(reference <= alpha ? vysledek <= alpha : vysledek >= alpha + 1, "uzke okno ma spravnou mez");
		}
		over(s.hash == hash && s.historieHash == historie && s.tahZpet.empty(), "PVS i pomocne generovani obnovi pozici");
	}
	over(pokusy > 0 && opakovani > 0 && jenBrani > 0, "testy prochazeji nulova okna, opakovani i rychlou quiescence");
	Sachovnice s(false);
	pozice(s, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
	over(!s.maLegalniTah(CERNAF) && s.quiescence(-10000, -5000, CERNAF, 5, 2) == 0,
		"pat zustava remizou i bez generovani vsech tahu a pred stand-pat");
	pozice(s, "7k/8/8/8/8/8/7P/K7 w - - 0 1");
	over(s.generujTahy(BILAF, true).empty() && s.maLegalniTah(BILAF) &&
		s.quiescence(-100000, 100000, BILAF, 5, 2) > 0, "pozice bez brani se nezameni za pat");
}

static void vymeny()
{
	struct Pripad { const char* fen; const char* tah; int minimum, maximum; };
	const Pripad pripady[] = {
		{"4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1", "d2d5", 938, 938},
		{"k2r4/8/8/3p4/8/8/3Q3r/K7 w - - 0 1", "d2d5", -813, -813},
		{"4k3/4n3/8/3q4/8/8/3R4/K3R3 w - - 0 1", "d2d5", 931, 931},
		{"k2r4/8/8/3q4/8/8/3R2B1/K7 w - - 0 1", "g2d5", 931, 931},
		{"k2r4/8/8/3p4/8/8/3R2B1/K7 w - - 0 1", "d2d5", 100, 130},
		{"8/8/8/3pk3/8/8/3Q4/K7 w - - 0 1", "d2d5", -817, -817},
		{"8/8/8/3pk3/8/8/3Q2B1/K7 w - - 0 1", "d2d5", 100, 130},
		{"8/8/8/R2pP2k/8/8/8/7K w - d6 0 1", "e5d6", 100, 130},
		{"k7/8/8/3pP3/8/8/7K/3r4 w - d6 0 1", "e5d6", 0, 0},
		{"8/k1P5/2K5/8/8/8/8/8 w - - 0 1", "c7c8q", 820, 820},
		{"8/k1P5/2K5/8/8/8/8/8 w - - 0 1", "c7c8r", 420, 420},
		{"8/k1P5/2K5/8/8/8/8/8 w - - 0 1", "c7c8b", 220, 220},
		{"8/k1P5/2K5/8/8/8/8/8 w - - 0 1", "c7c8n", 150, 150},
		{"1r5k/P7/8/8/8/8/8/K7 w - - 0 1", "a7b8q", 1364, 1364},
		// Po Rxb1 bere c2xb1Q; pozdejsi promoce se zapocita do vymeny.
		{"7k/8/8/8/8/8/2p5/1n1R3K w - - 0 1", "d1b1", -1077, -1077},
		{"4k3/3r4/8/8/3Q4/8/8/4K3 b - - 0 1", "d7d4", 938, 938}
	};
	for (const auto& p : pripady) {
		Sachovnice s(false);
		pozice(s, p.fen);
		Tah t = nactiTah(s, p.tah);
		Figurka* figurky[8][8]; memcpy(figurky, s.pozice, sizeof(figurky));
		int pocty[8][8];
		for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
			pocty[y][x] = s.pozice[y][x] ? s.pozice[y][x]->tah : 0;
		std::string fen = zapisFen(s);
		auto historie = s.historieHash;
		Uint64 hash = s.hash, klic = s.hashHledani();
		int odhad = s.odhadVymeny(t);
		if (odhad < p.minimum || odhad > p.maximum)
			fprintf(stderr, "SEE %s: %d (ocekavano %d..%d)\n", p.tah, odhad, p.minimum, p.maximum);
		over(odhad >= p.minimum && odhad <= p.maximum, "materialni odhad vymeny, vazby, x-ray, kral a promoce");
		over(!memcmp(figurky, s.pozice, sizeof(figurky)) && fen == zapisFen(s) && historie == s.historieHash &&
			hash == s.hash && klic == s.hashHledani() && s.tahZpet.empty(), "SEE nemeni ukazatele, historii, hash, EP ani prava");
		for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
			over(!s.pozice[y][x] || s.pozice[y][x]->tah == pocty[y][x], "SEE zachova pocty tahu figurek");
	}
	for (const auto& p : nactiPozice("tests/taktika.txt")) {
		Sachovnice s(false);
		pozice(s, p.fen.c_str());
		auto tahy = s.generujTahy(s.barvicka);
		std::set<std::string> pred, po;
		for (const Tah& t : tahy) pred.insert(zapisTahu(t));
		s.nastaveniHledani.razeniVymen = true;
		s.seradTahy(tahy, 0);
		int posledni = 7;
		for (const Tah& t : tahy) {
			po.insert(zapisTahu(t));
			over(t.skupinaRazeni <= posledni, "skupiny SEE jsou serazene");
			posledni = t.skupinaRazeni;
			over(!t.davaSach || t.skupinaRazeni >= 3, "i ztratove sachujici brani zustava pred tichymi tahy");
		}
		over(pred == po && pred.size() == tahy.size(), "razeni nevynecha zadnou obet ani promoci");
		Tah posledniTah = tahy.back();
		Hashtable tt;
		tt.fromX = posledniTah.fromX; tt.fromY = posledniTah.fromY;
		tt.toX = posledniTah.toX; tt.toY = posledniTah.toY; tt.promoceTyp = posledniTah.promoceTyp;
		tahy = s.generujTahy(s.barvicka);
		s.seradTahy(tahy, 0, &tt);
		over(zapisTahu(tahy.front()) == zapisTahu(posledniTah) && tahy.front().skupinaRazeni == 6, "TT tah ma prednost pred SEE");
		s.nastaveniHledani.razeniVymen = false;
		int reference = s.negaMax(3, -100000, 100000, s.barvicka);
		s.tabulka->vymaz();
		s.nastaveniHledani.razeniVymen = true;
		over(s.negaMax(3, -100000, 100000, s.barvicka) == reference, "SEE zachova skore uplneho hledani");
	}
	Sachovnice s(false);
	for (const char* z : {"e2e4", "d7d5"}) {
		Tah t = nactiTah(s, z); s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
	}
	s.nastaveniHledani.razeniVymen = true;
	std::string fen = zapisFen(s); auto historie = s.historieHash;
	for (unsigned pracovnici : {1u, 2u}) {
		Tah t = s.najdiTahRobota(25, 32, pracovnici, false);
		nactiTah(s, zapisTahu(t));
		over(s.statistiky.odhadyVymen > 0 && s.statistiky.pocetPracovniku == pracovnici, "SEE statistiky se scitaji z pracovniku");
		over(fen == zapisFen(s) && historie == s.historieHash && s.tahZpet.size() == 2, "SEE timeout zachova rozehranou pozici");
	}
}

static void souboryASouboj()
{
	auto zacatky = nactiPozice("tests/zahajeni.txt");
	over(zacatky.size() == 20 && nactiPozice("tests/taktika.txt").size() >= 24, "pevne sady obsahuje 20 zahajeni a alespon 24 taktik");
	std::set<Uint64> klice;
	for (const auto& p : zacatky) {
		srand(1);
		Sachovnice a(false), b(a, true);
		b.tabulka.reset(new TranspozicniTabulka());
		prehrajZahajeni(a, b, p);
		over(klice.insert(a.hash).second, "zahajeni maji ruzne pozice i bez hodin");
		Hashtable zaznam; zaznam.tahHash = 123; zaznam.hloubka = 4;
		a.tabulka->uloz(zaznam);
		over(!b.tabulka->najdi(123, zaznam), "souperi si nepredavaji zaznamy TT");
		prehrajTah(a, b, zapisTahu(a.generujTahy(a.barvicka).front()));
	}
	IntervalSouboje ci = intervalSouboje({});
	over(ci.dolni == 0 && ci.horni == 1, "bez uplnych paru neni dukaz zlepseni");
	ci = intervalSouboje(std::vector<double>(20, 0.5));
	over(stejne(ci.prumer, 0.5) && ci.dolni < 0.5 && ci.horni > 0.5, "same remizy nezapnou experiment");
	ci = intervalSouboje(std::vector<double>(20, 1));
	over(ci.dolni > 0.5 && ci.dolni < 1 && ci.horni == 1, "i stoprocentni vzorek ma nenulovou nejistotu");
}

int main()
{
	hodnoty(); pesaci(); kralove(); zonaDamy(); remizy(); enPassant(); rosadaAPromoce(); hledani();
	pozicniHodnoceni();
	generatory(); vzdalenostMatu(); pracovniciAStatistiky();
	novaHodnoceni(); materialAKniha(); taktikaATabulka();
	rozsirenaKniha(); poradiKnihy();
	pvsAQuiescence();
	vymeny();
	souboryASouboj();
	Sachovnice s(false);
	over(perft(s, 1) == 20 && perft(s, 2) == 400 && perft(s, 3) == 8902, "perft vychozi pozice 20 / 400 / 8902");
	over(perft(s, 4) == 197281, "perft vychozi pozice hloubka 4");
	pozice(s, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
	over(perft(s, 1) == 48 && perft(s, 2) == 2039 && perft(s, 3) == 97862, "perft Kiwipete 48 / 2039 / 97862");
	printf("OK: hodnoceni, pravidla, prime generatory, vzdalenost matu, pracovnici a statistiky; perft start 197281, Kiwipete 97862 (%d kontrol)\n", pocetKontrol);
}
