
#include "kralovna.h"
#include "kral.h"

Kralovna::Kralovna(const int barva, bool nactiGrafiku): Figurka(barva)
{
	if (nactiGrafiku && barva == BILAF)
	{
		figurka.nacti("kralovnab.png");
	}
	else if (nactiGrafiku && barva == CERNAF)
	{
		figurka.nacti("kalovnac.png");
	}
	hodnota = 90;
	hodnotaKoncovka = 95;

}
int Kralovna::kdoJsi() const{
	if(barva == CERNAF)
		return 10;
	if(barva == BILAF)
		return 4;
	return 0;
}
double Kralovna::hodnotaFigurky(int y, int x, Sachovnice* s, double faze){

	double hodnota[8][8] =
	{
	    {-2.0, -1.0, -1.0, -0.5, -0.5, -1.0, -1.0, -2.0},
	    {-1.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0, -1.0},
	    {-1.0,  0.0,  0.5,  0.5,  0.5,  0.5,  0.0, -1.0},
	    {-0.5,  0.0,  0.5,  0.5,  0.5,  0.5,  0.0, -0.5},
	    {0.0,   0.0,  0.5,  0.5,  0.5,  0.5,  0.0, -0.5},
	    {-1.0,  0.5,  0.5,  0.5,  0.5,  0.5,  0.0, -1.0},
	    {-1.0,  0.0,  0.5,  0.0,  0.0,  0.0,  0.0, -1.0},
	    {-2.0, -1.0, -1.0, -0.5, -0.5, -1.0, -1.0, -2.0}
	};


			int rada = (barva == BILAF) ? y : 7 - y;
			return hodnota[rada][x] + hodnotaMaterialu(faze) + s->nastaveni.zonaDamy * hodnotaZony(y, x, s) +
				s->nastaveni.pohyblivostDamy * pohyblivost(y, x, s, faze);

}
bool Kralovna::validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s)
{
	int dx = toX - fromX;
	int dy = toY - fromY;

	if (!(dx == 0 || dy == 0 || abs(dx) == abs(dy)))
		return false;

	int smerX = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
	int smerY = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);

	int x = fromX + smerX;
	int y = fromY + smerY;

	while (x != toX || y != toY)
	{
		if (s->jeFigurka(y, x))
			return false;

		x += smerX;
		y += smerY;
	}

	if (!s->jeFigurka(toY, toX))
		return true;

	return s->jeNepritel(toY, toX, barva);
}

const double Kralovna::penaltaZonaDamy = 0.35;

bool Kralovna::jeVZone(int damaY, int damaX, int y, int x)
{
	// Presne 4x4: dva kroky nahoru/vlevo, jeden dolu/vpravo.
	return y >= 0 && y < 8 && x >= 0 && x < 8 &&
		y >= damaY - 2 && y <= damaY + 1 && x >= damaX - 2 && x <= damaX + 1;
}

double Kralovna::hodnotaZony(int y, int x, const Sachovnice* s) const
{
	double bonus = 0.0;
	for (int r = y - 2; r <= y + 1; r++)
		for (int c = x - 2; c <= x + 1; c++)
		{
			if (!jeVZone(y, x, r, c)) continue;
			Figurka* f = s->pozice[r][c];
			if (!f || f->barva == barva) continue;
			// Bonus dame odpovida penalte souperovych figurek.
			bonus += penaltaZonaDamy * (f->kdoJsi() % 6 == 5 ? 2.0 : 1.0);
		}
	return bonus;
}

double Kralovna::pohyblivost(int y, int x, const Sachovnice* s, double faze) const
{
	for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
		Figurka* f = s->pozice[r][c];
		if (!f || f->barva != barva || f->kdoJsi() % 6 != 5) continue;
		if (static_cast<Kral*>(f)->bezpecnostKrale(r, c, s, faze) < -1.0) return 0;
		for (int py = 0; py < 8; py++) for (int px = 0; px < 8; px++) {
			Figurka* utocnik = s->pozice[py][px];
			if (utocnik && utocnik->barva != barva && utocnik->ohrozujePolicko(py, px, r, c, s)) return 0;
		}
	}
	int smery[8][2] = {{0,-1}, {0,1}, {-1,0}, {1,0}, {-1,-1}, {-1,1}, {1,-1}, {1,1}};
	int dostupna = 0;
	for (const auto& smer : smery)
		for (int r = y + smer[0], c = x + smer[1]; r >= 0 && r < 8 && c >= 0 && c < 8;
			r += smer[0], c += smer[1]) {
			Figurka* f = s->pozice[r][c];
			if (f && f->barva == barva) break;
			bool pesakUtoci = false;
			int radaPesaka = r + (barva == BILAF ? -1 : 1);
			if (radaPesaka >= 0 && radaPesaka < 8)
				for (int px = c - 1; px <= c + 1; px += 2) {
					if (px < 0 || px > 7) continue;
					Figurka* p = s->pozice[radaPesaka][px];
					if (p && p->barva != barva && p->kdoJsi() % 6 == 0) pesakUtoci = true;
				}
			if (!pesakUtoci) ++dostupna;
			if (f) break;
		}
	double bonusPohyblivost = 0.025;
	return dostupna * bonusPohyblivost;
}

void Kralovna::generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani)
{
	int smery[8][2] = {{0,-1}, {0,1}, {-1,0}, {1,0}, {-1,-1}, {-1,1}, {1,-1}, {1,1}};
	for (int i = 0; i < 8; i++)
		generujSmer(y, x, smery[i][0], smery[i][1], s, tahy, jenBrani);
}
