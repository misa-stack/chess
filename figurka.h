#ifndef FIGURKA_H
#define FIGURKA_H

#include <SDL/SDL.h>
#include "grafika.h"
#include "sachovnice.h"

#define BILAF 0
#define CERNAF 1

class Figurka
{
public:
	Obrazek figurka;
	int barva;
int tah;
double hodnota;
double hodnotaKoncovka;
	virtual ~Figurka() {}
	Figurka(int barva);
	virtual void pohlase(int fromY, int fromX, int toY, int toX, Sachovnice *s);
	void kresli(int x, int y);
	virtual bool validniTah(int fromY, int fromX, int toY, int toX, Sachovnice* s);
	virtual bool validniTahSach(int fromY, int fromX, int toY, int toX, Sachovnice* s);
	virtual double hodnotaFigurky(int y, int x, Sachovnice* s, double faze);
	double hodnotaMaterialu(double faze) const;
	bool ohrozujePolicko(int fromY, int fromX, int toY, int toX, const Sachovnice* s) const;
	virtual void generujTahy(int y, int x, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani) = 0;
	virtual int kdoJsi() const = 0;

protected:
	void pridejTah(int fromY, int fromX, int toY, int toX, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani);
	void generujSmer(int y, int x, int smerY, int smerX, Sachovnice* s, std::vector<Tah>& tahy, bool jenBrani);
};

#endif // FIGURKA_H
