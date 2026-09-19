#ifndef PESAK_H
#define PESAK_H
#include <SDL/SDL.h>
#include "grafika.h"
#include "figurka.h"
#include "sachovnice.h"
class Pesak: public Figurka
{
public:
	Pesak(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double hodnotaPesaku(int y, int x, const Sachovnice* s, double faze) const;
	bool jeVolny(int y, int x, const Sachovnice* s) const;
	double hodnotaStruktury(int y, int x, const Sachovnice* s, double faze) const;
	double zavodPesaka(int y, int x, const Sachovnice* s) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;

};


#endif // PESAK_H
