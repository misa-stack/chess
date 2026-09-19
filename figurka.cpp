#include "figurka.h"
#include <SDL/SDL.h>
#include "grafika.h"

Figurka::Figurka(int barva): barva(barva)
{
	tah = 0;
	hodnota = 0.0;
	hodnotaKoncovka = 0.0;
}
void Figurka::pohlase(int fromY, int fromX, int toY, int toX, Sachovnice *s)
{
tah++;
}
double Figurka::hodnotaFigurky(int y, int x, Sachovnice* s, double faze){
	return 0.0;
}
bool Figurka::validniTahSach(int fromY, int fromX, int toY, int toX, Sachovnice *s)
{
	Tah aktualniTah;

	aktualniTah.fromX = fromX;
	aktualniTah.fromY = fromY;
	aktualniTah.toX = toX;
	aktualniTah.toY = toY;
	aktualniTah.vyhozena = s->pozice[toY][toX];

	if (aktualniTah.vyhozena && aktualniTah.vyhozena->kdoJsi() % 6 == 5)
		return false;

	Figurka* enPassantPawn = NULL;
	int enPassantY = fromY;
	if (kdoJsi() % 6 == 0 && toX == s->enPassantX && toY == s->enPassantY &&
		aktualniTah.vyhozena == NULL) {
		enPassantPawn = s->pozice[enPassantY][toX];
		if (!enPassantPawn || enPassantPawn->kdoJsi() % 6 != 0 ||
			enPassantPawn->barva == barva) return false;
		s->pozice[enPassantY][toX] = NULL;
	}
	s->pozice[toY][toX] = s->pozice[fromY][fromX];
	s->pozice[fromY][fromX] = NULL;
	if(!s->jeSach(barva))

	{
		s->pozice[fromY][fromX] = s->pozice[toY][toX];
		s->pozice[toY][toX] = aktualniTah.vyhozena;
		if (enPassantPawn) s->pozice[enPassantY][toX] = enPassantPawn;
		return true;
	}
	else
	{
		s->pozice[fromY][fromX] = s->pozice[toY][toX];
		s->pozice[toY][toX] = aktualniTah.vyhozena;
		if (enPassantPawn) s->pozice[enPassantY][toX] = enPassantPawn;
		return false;

	}
}
void Figurka::kresli(int x, int y)
{
	figurka.umisti(x,y);
	figurka.kresli();
}
bool Figurka::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s)
{

	if (!s->jeNepritel(toY, toX, barva)) return false;

	return true;


}

double Figurka::hodnotaMaterialu(double faze) const
{
	if (faze < 0.0) faze = 0.0;
	if (faze > 1.0) faze = 1.0;
	return hodnota * faze + hodnotaKoncovka * (1.0 - faze);
}

// Utok pocita i kryti vlastni figurky; kral zde nikdy nedela rosadu.
bool Figurka::ohrozujePolicko(int fromY, int fromX, int toY, int toX, const Sachovnice* s) const
{
	int dx = toX - fromX;
	int dy = toY - fromY;
	if (toY < 0 || toY > 7 || toX < 0 || toX > 7 || (dx == 0 && dy == 0))
		return false;
	switch (kdoJsi() % 6)
	{
		case 0: return abs(dx) == 1 && dy == (barva == BILAF ? -1 : 1);
		case 2: return (abs(dx) == 2 && abs(dy) == 1) || (abs(dx) == 1 && abs(dy) == 2);
		case 5: return abs(dx) <= 1 && abs(dy) <= 1;
		case 1: if (dx != 0 && dy != 0) return false; break;
		case 3: if (abs(dx) != abs(dy)) return false; break;
		case 4: if (dx != 0 && dy != 0 && abs(dx) != abs(dy)) return false; break;
		default: return false;
	}
	int smerX = (dx > 0) - (dx < 0);
	int smerY = (dy > 0) - (dy < 0);
	for (int y = fromY + smerY, x = fromX + smerX; y != toY || x != toX; y += smerY, x += smerX)
		if (s->pozice[y][x]) return false;
	return true;
}

void Figurka::pridejTah(int fromY, int fromX, int toY, int toX, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	if (toY < 0 || toY > 7 || toX < 0 || toX > 7) return;
	bool promoce = kdoJsi() % 6 == 0 && (toY == 0 || toY == 7);
	bool enPassant = kdoJsi() % 6 == 0 && toX == s->enPassantX && toY == s->enPassantY &&
		abs(toX - fromX) == 1 && !s->pozice[toY][toX];
	if (jenBrani && !s->pozice[toY][toX] && !promoce && !enPassant) return;
	if (!validniTah(fromY, fromX, toY, toX, s) || !validniTahSach(fromY, fromX, toY, toX, s)) return;

	Tah t = {};
	t.fromY = fromY; t.fromX = fromX; t.toY = toY; t.toX = toX;
	t.enPassant = enPassant;
	t.promoce = promoce;
	t.promoceTyp = 4;
	Figurka* zajata = enPassant ? s->pozice[fromY][toX] : s->pozice[toY][toX];
	t.priorita = zajata ? static_cast<int>(zajata->hodnota * 100 - hodnota) : 0;
	if (promoce)
	{
		for (int typ = 1; typ <= 4; typ++)
		{
			Tah p = t;
			p.promoceTyp = typ;
			p.priorita += 8000 + (typ == 4 ? 100 : 0);
			tahy.push_back(p);
		}
	}
	else tahy.push_back(t);
}

void Figurka::generujSmer(int y, int x, int smerY, int smerX, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	for (int r = y + smerY, c = x + smerX; r >= 0 && r < 8 && c >= 0 && c < 8; r += smerY, c += smerX)
	{
		pridejTah(y, x, r, c, s, tahy, jenBrani);
		if (s->pozice[r][c]) break;
	}
}
