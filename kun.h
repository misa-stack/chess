#ifndef KUN_H
#define KUN_H
#include "figurka.h"

class Kun : public Figurka
{
public:
	Kun(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double bonusOpornyBod(int y, int x, const Sachovnice* s) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;
};

#endif // KUN_H
