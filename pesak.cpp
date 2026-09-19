#include "pesak.h"
#include <algorithm>
#include "sachovnice.h"
#include <SDL/SDL.h>
#include "grafika.h"

Pesak::Pesak(const int barva, bool nactiGrafiku): Figurka(barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("pesak.png");
	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("pesakcerny.png");
	}
	hodnota = 10;
	hodnotaKoncovka = 13;

}
int Pesak::kdoJsi() const
{
	if(barva == CERNAF)
		return 6;
	if(barva == BILAF)
		return 0;
	return 0;
}
double Pesak::hodnotaFigurky(int y, int x, Sachovnice* s, double faze)
{
	double hodnotapesakaC[8][8] =
	{
		{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
		{0.5, 1.0, 1.0, -2.0, -2.0, 1.0, 1.0, 0.5},
		{0.5, -0.5, -1.0, 0.0, 0.0, -1.0, -0.5, 0.5},
		{0.0, 0.0, 0.0, 2.0, 2.0, 0.0, 0.0, 0.0},
		{0.5, 0.5, 1.0, 2.5, 2.5, 1.0, 0.5, 0.5},
		{1.0, 1.0, 2.0, 3.0, 3.0, 2.0, 1.0, 1.0},
		{5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0},
		{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}
	};
	double hodnotapesakaB[8][8] =
	{
	    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
	    {5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0},
	    {1.0, 1.0, 2.0, 3.0, 3.0, 2.0, 1.0, 1.0},
	    {0.5, 0.5, 1.0, 2.5, 2.5, 1.0, 0.5, 0.5},
	    {0.0, 0.0, 0.0, 2.0, 2.0, 0.0, 0.0, 0.0},
	    {0.5, -0.5, -1.0, 0.0, 0.0, -1.0, -0.5, 0.5},
	    {0.5, 1.0, 1.0, -2.0, -2.0, 1.0, 1.0, 0.5},
	    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}
	};

	if (barva == CERNAF)
	{
		return hodnotapesakaC[y][x] + hodnotaMaterialu(faze) + hodnotaPesaku(y, x, s, faze) +
			s->nastaveni.pesaci * hodnotaStruktury(y, x, s, faze) + s->nastaveni.koncovky * (1.0 - faze) * zavodPesaka(y, x, s);
	}
	else if(barva == BILAF)
	{
		return hodnotapesakaB[y][x] + hodnotaMaterialu(faze) + hodnotaPesaku(y, x, s, faze) +
			s->nastaveni.pesaci * hodnotaStruktury(y, x, s, faze) + s->nastaveni.koncovky * (1.0 - faze) * zavodPesaka(y, x, s);

	}
	return 0.0;
}
bool Pesak::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s)
{
	int smer = (barva == BILAF) ? -1 : 1;
	int start = (barva == BILAF) ? 6 : 1;

	int dy = toY - fromY;
	int dx = toX - fromX;

	if (dx == 0 && dy == smer && !s->jeFigurka(toY, toX))
		return true;

	if (dx == 0 && dy == 2*smer && fromY == start &&
			!s->jeFigurka(toY, toX) &&
			!s->jeFigurka(fromY + smer, fromX))
		return true;

	if (abs(dx) == 1 && dy == smer && s->jeNepritel(toY, toX, barva))
		return true;


	if (abs(dx) == 1 && dy == smer && toX == s->enPassantX && toY == s->enPassantY) {
		Figurka* vedle = s->pozice[fromY][toX];
		return vedle && vedle->barva != barva && vedle->kdoJsi() % 6 == 0;
	}

	return false;
}

/*
bool Sachovnice::validniTahPesak(int fromY, int fromX, int toY, int toX)
{
    Figurka* p = pozice[fromY][fromX];
    int smer = (p->barva == BILAF) ? -1 : 1;
    int startovniRada = (p->barva == BILAF) ? 6 : 1;
    int dy = toY - fromY;
    int dx = toX - fromX;

    if (dx == 0 && dy == smer && pozice[toY][toX] == NULL) return true;
    if (dx == 0 && dy == 2 * smer && fromY == startovniRada && pozice[toY][toX] == NULL && pozice[fromY + smer][fromX] == NULL) return true;
    if (std::abs(dx) == 1 && dy == smer && pozice[toY][toX] != NULL && pozice[toY][toX]->barva != p->barva) return true;

    return false;
}
*/

double Pesak::hodnotaPesaku(int y, int x, const Sachovnice* s, double faze) const
{
	double koncovka = 1.0 - faze;
	double bonusVedle = 0.15 + 0.15 * koncovka;
	double bonusKryty = 0.12 + 0.18 * koncovka;
	double bonusPred = 0.08;
	double penaltaIzolovanyPesak = 0.18 + 0.12 * koncovka;
	double hodnotaPesaka = 0.0;
	int smer = (barva == BILAF) ? -1 : 1;
	bool vedle = false, kryty = false, pred = false, volny = true, soused = false;

	for (int r = 0; r < 8; r++)
		for (int c = x - 1; c <= x + 1; c++)
		{
			if (c < 0 || c > 7) continue;
			Figurka* f = s->pozice[r][c];
			if (!f || f->kdoJsi() % 6 != 0 || (r == y && c == x)) continue;
			if (f->barva == barva)
			{
				if (c != x) soused = true;
				if (r == y && c != x) vedle = true;
				if (r == y - smer && c != x) kryty = true;
				if ((r - y) * smer > 0) pred = true;
			}
			else if ((r - y) * smer > 0) volny = false;
		}

	if (vedle) hodnotaPesaka += bonusVedle;
	if (kryty) hodnotaPesaka += bonusKryty;
	if (pred) hodnotaPesaka += bonusPred;
	if (!soused) hodnotaPesaka -= penaltaIzolovanyPesak;
	if (volny && jeVolny(y, x, s))
	{
		int postup = (barva == BILAF) ? 6 - y : y - 1;
		if (postup < 0) postup = 0;
		double bonusVolnyPesak = 0.25 + 0.35 * postup + 0.55 * postup * koncovka;
		hodnotaPesaka += bonusVolnyPesak;
	}
	return hodnotaPesaka;
}

bool Pesak::jeVolny(int y, int x, const Sachovnice* s) const
{
	int smer = barva == BILAF ? -1 : 1;
	for (int r = y + smer; r >= 0 && r < 8; r += smer)
		for (int c = x - 1; c <= x + 1; c++) {
			if (c < 0 || c > 7) continue;
			Figurka* f = s->pozice[r][c];
			if (f && f->kdoJsi() % 6 == 0 && (f->barva != barva || c == x)) return false;
		}
	return true;
}

double Pesak::hodnotaStruktury(int y, int x, const Sachovnice* s, double faze) const
{
	double penaltaZdvojenyPesak = 0.35 + 0.20 * (1.0 - faze);
	double penaltaZaostalyPesak = 0.30;
	double penaltaOstrov = 0.15;
	double skore = 0;
	int smer = barva == BILAF ? -1 : 1;
	bool pred = false, za = false, sousedVlevo = false, podpora = false;
	for (int r = 0; r < 8; r++) for (int c = x - 1; c <= x + 1; c++) {
		if (c < 0 || c > 7) continue;
		Figurka* f = s->pozice[r][c];
		if (!f || f->barva != barva || f->kdoJsi() % 6 != 0) continue;
		if (c == x && (r - y) * smer > 0) pred = true;
		if (c == x && (r - y) * smer < 0) za = true;
		if (c == x - 1) sousedVlevo = true;
		if (c != x && (r - y) * smer <= 0) podpora = true;
	}
	if (pred) skore -= penaltaZdvojenyPesak;
	// Jeden poplatek za ostrov, i kdyz je v prvnim sloupci vice pesaku.
	if (!sousedVlevo && !za) skore -= penaltaOstrov;
	int dalsi = y + smer;
	if (dalsi >= 0 && dalsi < 8) {
		bool napadenyPostup = false;
		int radaUtocnika = dalsi + smer;
		if (radaUtocnika >= 0 && radaUtocnika < 8)
			for (int c = x - 1; c <= x + 1; c += 2) {
				if (c < 0 || c > 7) continue;
				Figurka* f = s->pozice[radaUtocnika][c];
				if (f && f->barva != barva && f->kdoJsi() % 6 == 0) napadenyPostup = true;
			}
		if (!podpora && napadenyPostup) skore -= penaltaZaostalyPesak;
		if (jeVolny(y, x, s) && s->pozice[dalsi][x]) {
			int postup = barva == BILAF ? 6 - y : y - 1;
			double penaltaBlokovanyPesak = (0.3 + 0.2 * postup) * (1.0 - faze);
			skore -= penaltaBlokovanyPesak;
		}
	}
	return skore;
}

double Pesak::zavodPesaka(int y, int x, const Sachovnice* s) const
{
	if (!jeVolny(y, x, s)) return 0;
	int smer = barva == BILAF ? -1 : 1;
	int cil = barva == BILAF ? 0 : 7;
	int kralY = -1, kralX = -1;
	for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
		Figurka* f = s->pozice[r][c];
		if (!f) continue;
		int typ = f->kdoJsi() % 6;
		if (typ != 0 && typ != 5) return 0; // pouze pesakova koncovka
		if (typ == 5 && f->barva != barva) { kralY = r; kralX = c; }
	}
	if (kralY < 0) return 0;
	for (int r = y + smer; r >= 0 && r < 8; r += smer)
		if (s->pozice[r][x]) return 0;
	int kroky = abs(cil - y);
	if (y == (barva == BILAF ? 6 : 1)) --kroky;
	int casKrale = kroky - (s->barvicka == barva ? 1 : 0);
	int vzdalenost = std::max(abs(kralY - cil), abs(kralX - x));
	// Pravidlo ctverce je bonus, ne dukaz vyhry; zavod druhe strany se take hodnoti.
	double bonusMimoCtverec = 4.0;
	return vzdalenost > casKrale ? bonusMimoCtverec : 0;
}

void Pesak::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	int smer = (barva == BILAF) ? -1 : 1;
	pridejTah(y, x, y + smer, x, s, tahy, jenBrani);
	if (y == (barva == BILAF ? 6 : 1))
		pridejTah(y, x, y + 2 * smer, x, s, tahy, jenBrani);
	pridejTah(y, x, y + smer, x - 1, s, tahy, jenBrani);
	pridejTah(y, x, y + smer, x + 1, s, tahy, jenBrani);
}
