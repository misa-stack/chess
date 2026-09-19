#include "Vez.h"
#include "pesak.h"
#include <SDL/SDL.h>
#include "pesak.h"
#include "grafika.h"
#include <list>
Vez::Vez(const int barva, bool nactiGrafiku): Figurka (barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("vezb.png");

	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("vezc.png");
	}
	hodnota = 50;
	hodnotaKoncovka = 55;




}
int Vez::kdoJsi() const
{
	if(barva == CERNAF)
		return 7;
	if(barva == BILAF)
		return 1;
	return 0;
}
double Vez::hodnotaFigurky(int y, int x, Sachovnice* s, double faze){
	double hodnotaC[8][8] =
	{
	    {0.0, 0.0, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0},
	    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
	    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
	    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
	    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
	    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
	    {0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.5},
	    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}
	};
	double hodnotaB[8][8] =

		{
		    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
		    {0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.5},
		    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
		    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
		    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
		    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
		    {-0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5},
		    {0.0, 0.0, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0}
		};

		if (barva == CERNAF)
		{
			return hodnotaC[y][x] + hodnotaMaterialu(faze) + s->nastaveni.veze * aktivitaVeze(y, x, s, faze);
		}
		else if(barva == BILAF)
		{
			return hodnotaB[y][x] + hodnotaMaterialu(faze) + s->nastaveni.veze * aktivitaVeze(y, x, s, faze);

		}
	return 0.0;
	}

double Vez::aktivitaVeze(int y, int x, const Sachovnice* s, double faze) const
{
	bool vlastniPesak = false, ciziPesak = false;
	for (int r = 0; r < 8; r++) {
		Figurka* f = s->pozice[r][x];
		if (!f || f->kdoJsi() % 6 != 0) continue;
		if (f->barva == barva) vlastniPesak = true;
		else ciziPesak = true;
	}
	double bonusOtevrenySloupec = 0.8, bonusPolootevrenySloupec = 0.4;
	double bonusSedmaRada = 0.5, bonusZaPesakem = 0.7;
	double skore = vlastniPesak ? 0 : (ciziPesak ? bonusPolootevrenySloupec : bonusOtevrenySloupec);
	int rada = barva == BILAF ? y : 7 - y;
	if (rada == 1) skore += bonusSedmaRada;
	int smer = barva == BILAF ? -1 : 1;
	for (int r = y + smer; r >= 0 && r < 8; r += smer) {
		Figurka* f = s->pozice[r][x];
		if (!f) continue;
		if (f->barva == barva && f->kdoJsi() % 6 == 0 &&
			static_cast<Pesak*>(f)->jeVolny(r, x, s)) skore += bonusZaPesakem * (1.0 - faze);
		break;
	}
	// V koncovce mala odmena za skutecne dostupna pole na radach a sloupcich.
	int smery[4][2] = {{0,-1}, {0,1}, {-1,0}, {1,0}};
	for (const auto& smerTahu : smery)
		for (int r = y + smerTahu[0], c = x + smerTahu[1]; r >= 0 && r < 8 && c >= 0 && c < 8;
			r += smerTahu[0], c += smerTahu[1]) {
			Figurka* f = s->pozice[r][c];
			if (f && f->barva == barva) break;
			skore += 0.025 * (1.0 - faze);
			if (f) break;
		}
	return skore;
}

bool Vez::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s)
{

	if (fromY != toY && fromX != toX) return false;

	int smerX = (toX > fromX) ? 1 : (toX < fromX ? -1 : 0);
	int smerY = (toY > fromY) ? 1 : (toY < fromY ? -1 : 0);

	int x = fromX + smerX;
	int y = fromY + smerY;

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

void Vez::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	int smery[4][2] = {{0,-1}, {0,1}, {-1,0}, {1,0}};
	for (int i = 0; i < 4; i++)
		generujSmer(y, x, smery[i][0], smery[i][1], s, tahy, jenBrani);
}
