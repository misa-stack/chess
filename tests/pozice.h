#ifndef TEST_POZICE_H
#define TEST_POZICE_H
#include "sachovnice.h"
#include "pesak.h"
#include "kun.h"
#include "strelec.h"
#include "Vez.h"
#include "kralovna.h"
#include "kral.h"
#include <sstream>
#include <stdexcept>
#include <string>

// FEN slouzi pouze k priprave nezavislych testovacich pozic.
inline void pozice(Sachovnice& s, const char* fen)
{
	if (!s.tahZpet.empty()) throw std::runtime_error("Pozice vyzaduje prazdnou historii tahu");
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++) {
			delete s.pozice[y][x];
			s.pozice[y][x] = NULL;
		}
	std::istringstream vstup(fen);
	std::string pole, barva, rosada, enPassant;
	vstup >> pole >> barva >> rosada >> enPassant >> s.polotahyBezBrani;
	int y = 0, x = 0;
	for (char znak : pole) {
		if (znak == '/') { ++y; x = 0; continue; }
		if (znak >= '1' && znak <= '8') { x += znak - '0'; continue; }
		int b = znak >= 'a' && znak <= 'z' ? CERNAF : BILAF;
		Figurka* f = NULL;
		switch (znak) {
			case 'p': case 'P': f = new Pesak(b, false); break;
			case 'n': case 'N': f = new Kun(b, false); break;
			case 'b': case 'B': f = new Strelec(b, false); break;
			case 'r': case 'R': f = new Vez(b, false); break;
			case 'q': case 'Q': f = new Kralovna(b, false); break;
			case 'k': case 'K': f = new Kral(b, false); break;
		}
		if (!f || y >= 8 || x >= 8) throw std::runtime_error("Neplatna testovaci pozice");
		f->tah = 1;
		s.pozice[y][x++] = f;
	}
	for (char znak : rosada) {
		if (znak == '-') continue;
		int rada = znak == 'K' || znak == 'Q' ? 7 : 0;
		int sloupec = znak == 'K' || znak == 'k' ? 7 : 0;
		s.pozice[rada][4]->tah = 0;
		s.pozice[rada][sloupec]->tah = 0;
	}
	s.barvicka = barva == "w" ? BILAF : CERNAF;
	s.enPassantX = enPassant == "-" ? -1 : enPassant[0] - 'a';
	s.enPassantY = enPassant == "-" ? -1 : '8' - enPassant[1];
	s.genHashForWholeTable();
	s.historieHash.assign(1, s.hash);
}


#endif
