#ifndef VEZ_H
#define VEZ_H
#include"figurka.h"

class Vez : public Figurka
{
public:
	Vez(const int barva, bool nactiGrafiku = true);
	bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s);
	double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double aktivitaVeze(int y, int x, const Sachovnice* s, double faze) const;
	void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) override;
	int kdoJsi() const;
};

#endif // VEZ_H
