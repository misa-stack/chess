#ifndef KRAL_H
#define KRAL_H

#include "figurka.h"

class Kral: public Figurka
{
public:
	Kral(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	void pohlase(int fromY, int fromX,int toY,int toX, Sachovnice *s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double bezpecnostKrale(int y, int x, const Sachovnice* s, double faze) const;
	double pesakovaKoncovka(int y, int x, const Sachovnice* s) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;
};

#endif // KRAL_H
