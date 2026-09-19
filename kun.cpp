#include "kun.h"

Kun::Kun(const int barva, bool nactiGrafiku): Figurka(barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("kunb.png");
	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("kunc.png");
	}
	hodnota = 32;
	hodnotaKoncovka = 28;

}
int Kun::kdoJsi() const{
	if(barva == CERNAF)
		return 8;
	if(barva == BILAF)
		return 2;
	return 0;
}
double Kun::hodnotaFigurky(int y, int x, Sachovnice* s, double faze){
	double hodnotakone[8][8] =
	{
		{-5.0, -4.0, -3.0, -3.0, -3.0, -3.0, -4.0, -5.0},
		{-4.0, -2.0,  0.0,  0.0,  0.0,  0.0, -2.0, -4.0},
		{-3.0,  0.0,  1.0,  1.5,  1.5,  1.0,  0.0, -3.0},
		{-3.0,  0.5,  1.5,  2.0,  2.0,  1.5,  0.5, -3.0},
		{-3.0,  0.0,  1.5,  2.0,  2.0,  1.5,  0.0, -3.0},
		{-3.0,  0.5,  1.0,  1.5,  1.5,  1.0,  0.5, -3.0},
		{-4.0, -2.0,  0.0,  0.5,  0.5,  0.0, -2.0, -4.0},
		{-5.0, -4.0, -3.0, -3.0, -3.0, -3.0, -4.0, -5.0}
	};
	int rada = (barva == BILAF) ? y : 7 - y;
	return hodnotaMaterialu(faze) + hodnotakone[rada][x] + s->nastaveni.kone * bonusOpornyBod(y, x, s);
}
double Kun::bonusOpornyBod(int y, int x, const Sachovnice* s) const
{
	int rada = barva == BILAF ? y : 7 - y;
	if (rada < 2 || rada > 4 || x < 2 || x > 5) return 0;
	int smer = barva == BILAF ? -1 : 1;
	bool kryty = false;
	for (int c = x - 1; c <= x + 1; c += 2) {
		Figurka* f = s->pozice[y - smer][c];
		if (f && f->barva == barva && f->kdoJsi() % 6 == 0) kryty = true;
		for (int r = y + smer; r >= 0 && r < 8; r += smer) {
			f = s->pozice[r][c];
			if (f && f->barva != barva && f->kdoJsi() % 6 == 0) return 0;
		}
	}
	double bonusKrytyKun = 0.75;
	return kryty ? bonusKrytyKun : 0;
}
bool Kun::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s)
{
	int dx = abs(toX - fromX);
	int dy = abs(toY - fromY);

	if (!((dx == 2 && dy == 1) || (dx == 1 && dy == 2)))
		return false;

	if (!s->jeFigurka(toY, toX))
		return true;

	if (s->jeNepritel(toY, toX, barva))
		return true;

	return false;
}

void Kun::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	int skoky[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
	for (int i = 0; i < 8; i++)
		pridejTah(y, x, y + skoky[i][0], x + skoky[i][1], s, tahy, jenBrani);
}
