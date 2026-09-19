#ifndef KRALOVNA_H
#define KRALOVNA_H

#include"figurka.h"

class Kralovna: public Figurka
{
public:
	Kralovna(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	static const double penaltaZonaDamy;
	static bool jeVZone(int damaY, int damaX, int y, int x);
	double hodnotaZony(int y, int x, const Sachovnice* s) const;
	double pohyblivost(int y, int x, const Sachovnice* s, double faze) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;
};


#endif // KRALOVNA_H
