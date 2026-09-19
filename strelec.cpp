#include "strelec.h"

Strelec::Strelec(const int barva, bool nactiGrafiku): Figurka(barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("strelecb.png");

	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("strelecc.png");
	}
	hodnota = 33;
	hodnotaKoncovka = 35;

}
int Strelec::kdoJsi() const{
	if(barva == CERNAF)
		return 9;
	if(barva == BILAF)
		return 3;
	return 0;
}
double Strelec::hodnotaFigurky(int y, int x, Sachovnice* s, double faze){
	double hodnotaC[8][8] =
	{
	    {-2.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -2.0},
	    {-1.0,  0.5,  0.0,  0.0,  0.0,  0.0,  0.5, -1.0},
	    {-1.0,  1.0,  1.0,  1.0,  1.0,  1.0,  1.0, -1.0},
	    {-1.0,  0.0,  1.0,  1.0,  1.0,  1.0,  0.0, -1.0},
	    {-1.0,  0.5,  0.5,  1.0,  1.0,  0.5,  0.5, -1.0},
	    {-1.0,  0.0,  0.5,  1.0,  1.0,  0.5,  0.0, -1.0},
	    {-1.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0, -1.0},
	    {-2.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -2.0}
	};
	double hodnotaB[8][8] =
	{
	    {-2.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -2.0},
	    {-1.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0, -1.0},
	    {-1.0,  0.0,  0.5,  1.0,  1.0,  0.5,  0.0, -1.0},
	    {-1.0,  0.5,  0.5,  1.0,  1.0,  0.5,  0.5, -1.0},
	    {-1.0,  0.0,  1.0,  1.0,  1.0,  1.0,  0.0, -1.0},
	    {-1.0,  1.0,  1.0,  1.0,  1.0,  1.0,  1.0, -1.0},
	    {-1.0,  0.5,  0.0,  0.0,  0.0,  0.0,  0.5, -1.0},
	    {-2.0, -1.0, -1.0, -1.0, -1.0, -1.0, -1.0, -2.0}
	};

		if (barva == CERNAF)
		{
			return hodnotaC[y][x] + hodnotaMaterialu(faze) + bonusDvojice(y, x, s, faze);
		}
		else if(barva == BILAF)
		{
			return hodnotaB[y][x] + hodnotaMaterialu(faze) + bonusDvojice(y, x, s, faze);

		}
	return 0.0;
	}


bool Strelec::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s)
{


	int smerX = (toX > fromX) ? 1 : (toX < fromX ? -1 : 0);
	int smerY = (toY > fromY) ? 1 : (toY < fromY ? -1 : 0);

	if (smerX == 0) return false;
	if (smerY == 0) return false;

	int x = fromX + smerX;
	int y = fromY + smerY;

	if (abs(fromX - toX) - abs(fromY - toY) != 0) return false;

	while (x != toX || y != toY)
	{
		if (s->jeFigurka(y, x)) return false;
		x += smerX;
		y += smerY;
	}
	if (!s->jeFigurka(toY, toX)) return true;
	if (s->jeNepritel(toY, toX, barva)) return true;
	return false;
}

double Strelec::bonusDvojice(int y, int x, const Sachovnice* s, double faze) const
{
	// Bonus jen jednou za dvojici strelcu na ruznych barvach poli.
	for (int r = 0; r < 8; r++)
		for (int c = 0; c < 8; c++)
		{
			Figurka* f = s->pozice[r][c];
			if (!f || f->barva != barva || f->kdoJsi() % 6 != 3) continue;
			if (r * 8 + c < y * 8 + x) return 0.0;
		}
	for (int r = 0; r < 8; r++)
		for (int c = 0; c < 8; c++)
		{
			Figurka* f = s->pozice[r][c];
			if (f && f->barva == barva && f->kdoJsi() % 6 == 3 &&
				(r + c) % 2 != (y + x) % 2)
				return 0.35 + 0.25 * (1.0 - faze);
		}
	return 0.0;
}

void Strelec::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	int smery[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
	for (int i = 0; i < 4; i++)
		generujSmer(y, x, smery[i][0], smery[i][1], s, tahy, jenBrani);
}
