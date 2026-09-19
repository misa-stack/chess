
#include "kral.h"
#include "Vez.h"
#include <algorithm>

Kral::Kral(const int barva, bool nactiGrafiku): Figurka(barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("kralb.png");
	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("kralc.png");
	}

	hodnota = 900;
	hodnotaKoncovka = 900;
}
int Kral::kdoJsi() const{
	if(barva == CERNAF)
		return 11;
	if(barva == BILAF)
		return 5;
	return 0;
}
double Kral::hodnotaFigurky(int y, int x, Sachovnice* s, double faze)
{
	double hodnotaKralMG[8][8] = {
		{-3, -4, -4, -5, -5, -4, -4, -3},
		{-3, -4, -4, -5, -5, -4, -4, -3},
		{-3, -4, -4, -5, -5, -4, -4, -3},
		{-3, -4, -4, -5, -5, -4, -4, -3},
		{-2, -3, -3, -4, -4, -3, -3, -2},
		{-1, -2, -2, -2, -2, -2, -2, -1},
		{ 2,  2,  0,  0,  0,  0,  2,  2},
		{ 2,  3,  1,  0,  0,  1,  3,  2}
	};
	double hodnotaKralEG[8][8] = {
		{-5, -3, -1, 0, 0, -1, -3, -5},
		{-3, -1,  1, 2, 2,  1, -1, -3},
		{-1,  1,  3, 4, 4,  3,  1, -1},
		{ 0,  2,  4, 5, 5,  4,  2,  0},
		{ 0,  2,  4, 5, 5,  4,  2,  0},
		{-1,  1,  3, 4, 4,  3,  1, -1},
		{-3, -1,  1, 2, 2,  1, -1, -3},
		{-5, -3, -1, 0, 0, -1, -3, -5}
	};
	int rada = (barva == BILAF) ? y : 7 - y;
	return hodnotaMaterialu(faze) + hodnotaKralMG[rada][x] * faze +
		hodnotaKralEG[rada][x] * (1.0 - faze) + bezpecnostKrale(y, x, s, faze) +
		s->nastaveni.koncovky * (1.0 - faze) * pesakovaKoncovka(y, x, s);
}

double Kral::pesakovaKoncovka(int y, int x, const Sachovnice* s) const
{
	int souperY = -1, souperX = -1, pesakY = -1, pesakX = -1, vlastniPesaci = 0;
	int nejblizsi = 8;
	for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
		Figurka* f = s->pozice[r][c];
		if (!f) continue;
		int typ = f->kdoJsi() % 6;
		if (typ != 0 && typ != 5) return 0;
		if (typ == 5 && f->barva != barva) { souperY = r; souperX = c; }
		if (typ == 0) {
			nejblizsi = std::min(nejblizsi, std::max(abs(y - r), abs(x - c)));
			if (f->barva == barva) { ++vlastniPesaci; pesakY = r; pesakX = c; }
		}
	}
	if (nejblizsi == 8) return 0;
	double bonusBlizkoPesaku = 0.08 * (7 - nejblizsi);
	double bonusOpozice = 0.4;
	int smer = barva == BILAF ? -1 : 1;
	// Opozice pred vlastnim pesakem, kdy musi ustoupit souper.
	bool opozice = souperY >= 0 && ((x == souperX && abs(y - souperY) == 2) ||
		(y == souperY && abs(x - souperX) == 2));
	if (vlastniPesaci == 1 && opozice && s->barvicka != barva &&
		(y - pesakY) * smer > 0 && abs(x - pesakX) <= 1)
		bonusBlizkoPesaku += bonusOpozice;
	return bonusBlizkoPesaku;
}

double Kral::bezpecnostKrale(int y, int x, const Sachovnice* s, double faze) const
{
	if (faze <= 0.0) return 0.0;
	double bezpecnost = 0.0;
	int smer = (barva == BILAF) ? -1 : 1;
	for (int c = x - 1; c <= x + 1; c++)
	{
		if (c < 0 || c > 7) continue;
		int pred = y + smer;
		if (pred >= 0 && pred < 8)
		{
			Figurka* f = s->pozice[pred][c];
			if (f && f->barva == barva && f->kdoJsi() % 6 == 0)
				bezpecnost += 0.25;
			else bezpecnost -= 0.25;
		}
		bool vlastniPesak = false, ciziPesak = false;
		for (int r = 0; r < 8; r++)
		{
			Figurka* f = s->pozice[r][c];
			if (!f || f->kdoJsi() % 6 != 0) continue;
			if (f->barva == barva) vlastniPesak = true;
			else ciziPesak = true;
		}
		if (!vlastniPesak) bezpecnost -= ciziPesak ? 0.2 : 0.4;
	}

	for (int r = y - 1; r <= y + 1; r++)
		for (int c = x - 1; c <= x + 1; c++)
		{
			if (r < 0 || r > 7 || c < 0 || c > 7 || (r == y && c == x)) continue;
			bool kryte = false;
			for (int fy = 0; fy < 8; fy++)
				for (int fx = 0; fx < 8; fx++)
				{
					Figurka* f = s->pozice[fy][fx];
					if (!f || f == this || !f->ohrozujePolicko(fy, fx, r, c, s)) continue;
					if (f->barva == barva) kryte = true;
					else
					{
						int typ = f->kdoJsi() % 6;
						double penaltaUtoku = (typ == 4) ? 0.45 : (typ == 1 ? 0.35 : 0.2);
						bezpecnost -= penaltaUtoku;
					}
				}
			if (kryte) bezpecnost += 0.08;
		}
	return bezpecnost * faze;
}
void Kral::pohlase(int fromY, int fromX,int toY,int toX, Sachovnice *s)
{
	int dy = abs(toY - fromY);
	int dx = abs(toX - fromX);
	if (fromX == 4 && dy == 0 && dx == 2 && tah == 0)
	{
		if (toX == 6) {
			Figurka* vez = s->pozice[toY][7];
			if (vez && vez->tah == 0) {
				s->pozice[toY][5] = vez;
				s->pozice[fromY][7] = NULL;
				vez->pohlase(fromY,7,toY,5,s);

			}
		}

		if (toX == 2) {
			Figurka* vez = s->pozice[toY][0];
			if (vez && vez->tah == 0) {
				s->pozice[toY][3] = vez;
				s->pozice[fromY][0] = NULL;
				vez->pohlase(fromY,0,toY,3,s);
			}
		}
	}

tah++;
}
bool Kral::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s)
{
	int dx = abs(toX - fromX);
	int dy = abs(toY - fromY);


	if (fromX == 4 && dy == 0 && dx == 2 && tah == 0)
	{
		int nepritel = (barva == BILAF) ? CERNAF : BILAF;
		if (s->jeSach(barva)) return false;
		if (toX == 6) {
			Figurka* vez = s->pozice[toY][7];
			if (vez && vez->barva == barva && dynamic_cast<Vez*>(vez) && vez->tah == 0) {
				if (!s->jeFigurka(toY, 5) && !s->jeFigurka(toY, 6))
				{
					return !s->jePolickoOhrozeno(5, toY, nepritel) &&
					       !s->jePolickoOhrozeno(6, toY, nepritel);
				}
			}
		}

		if (toX == 2) {
			Figurka* vez = s->pozice[toY][0];
			if (vez && vez->barva == barva && dynamic_cast<Vez*>(vez) && vez->tah == 0) {
				if (!s->jeFigurka(toY, 1) && !s->jeFigurka(toY, 2) && !s->jeFigurka(toY, 3))
				{
					return !s->jePolickoOhrozeno(3, toY, nepritel) &&
					       !s->jePolickoOhrozeno(2, toY, nepritel);
				}
			}
		}
	}

	//int barvaUtocnika = (barva == BILAF) ? CERNAF : BILAF;
	//if(s->jePolickoOhrozeno(toX,toY,barvaUtocnika)) return false;

	if (dx > 1 || dy > 1)
		return false;

	if (dx == 0 && dy == 0)
		return false;

	if (!s->jeFigurka(toY, toX))
		return true;

	if (s->jeNepritel(toY, toX, barva))
		return true;

	return false;
}

void Kral::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	for (int dy = -1; dy <= 1; dy++)
		for (int dx = -1; dx <= 1; dx++)
			if (dy != 0 || dx != 0)
				pridejTah(y, x, y + dy, x + dx, s, tahy, jenBrani);
	if (!jenBrani && tah == 0 && x == 4)
	{
		pridejTah(y, x, y, 2, s, tahy, false);
		pridejTah(y, x, y, 6, s, tahy, false);
	}
}
