#ifndef STRELEC_H
#define STRELEC_H
#include "figurka.h"

class Strelec : public Figurka
{
public:
	Strelec(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double bonusDvojice(int y, int x, const Sachovnice* s, double faze) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;

};

#endif // STRELEC_H
