#ifndef TEST_SOUBORY_H
#define TEST_SOUBORY_H
#include "pozice.h"
#include <fstream>
#include <set>
#include <vector>

struct TestPozice { std::string id, fen, tahy, duvod; };

inline std::vector<TestPozice> nactiPozice(const char* cesta)
{
    std::ifstream vstup(cesta);
    if (!vstup) throw std::runtime_error(std::string("Nelze cist ") + cesta);
    std::vector<TestPozice> vysledek;
    std::set<std::string> ids, feny;
    std::string radek;
    while (std::getline(vstup, radek)) {
        if (radek.empty() || radek[0] == '#') continue;
        TestPozice p;
        std::istringstream pole(radek);
        if (!std::getline(pole, p.id, '|') || !std::getline(pole, p.fen, '|') ||
            !std::getline(pole, p.tahy, '|') || !std::getline(pole, p.duvod) ||
            !ids.insert(p.id).second || !feny.insert(p.fen).second)
            throw std::runtime_error("Neplatny nebo duplicitni radek: " + radek);
        vysledek.push_back(p);
    }
    if (vysledek.empty()) throw std::runtime_error("Prazdny soubor pozic");
    return vysledek;
}

inline std::string zapisTahu(const Tah& t)
{
    if (t.fromX < 0) return "-";
    std::string z;
    z += char('a' + t.fromX); z += char('8' - t.fromY);
    z += char('a' + t.toX); z += char('8' - t.toY);
    if (t.promoce) z += t.promoceTyp == 1 ? 'r' : t.promoceTyp == 2 ? 'n' : t.promoceTyp == 3 ? 'b' : 'q';
    return z;
}

inline Tah nactiTah(Sachovnice& s, const std::string& zapis)
{
    for (const Tah& t : s.generujTahy(s.barvicka))
        if (zapisTahu(t) == zapis) return t;
    throw std::runtime_error("Nelegalni tah: " + zapis);
}

inline bool prijatyTah(const std::string& seznam, const Tah& t)
{
    std::istringstream vstup(seznam);
    std::string zapis;
    while (vstup >> zapis) if (zapis == zapisTahu(t)) return true;
    return false;
}

inline std::string zapisFen(const Sachovnice& s, int celeTahy = 1)
{
    std::string fen;
    const char* znaky = "PRNBQKprnbqk";
    for (int y = 0; y < 8; y++) {
        int prazdna = 0;
        for (int x = 0; x < 8; x++) {
            Figurka* f = s.pozice[y][x];
            if (!f) { ++prazdna; continue; }
            if (prazdna) { fen += char('0' + prazdna); prazdna = 0; }
            fen += znaky[f->kdoJsi()];
        }
        if (prazdna) fen += char('0' + prazdna);
        if (y != 7) fen += '/';
    }
    fen += s.barvicka == BILAF ? " w " : " b ";
    // Odvozujeme pismena podle skutecne nehybanych kralu a vezi.
    std::string rosada;
    for (int b = 0; b < 2; b++) {
        int y = b == BILAF ? 7 : 0;
        Figurka* k = s.pozice[y][4];
        if (!k || k->barva != b || k->kdoJsi() % 6 != 5 || k->tah) continue;
        for (int x : {7, 0}) {
            Figurka* v = s.pozice[y][x];
            if (v && v->barva == b && v->kdoJsi() % 6 == 1 && !v->tah)
                rosada += b == BILAF ? (x == 7 ? 'K' : 'Q') : (x == 7 ? 'k' : 'q');
        }
    }
    fen += rosada.empty() ? "-" : rosada;
    fen += ' ';
    if (s.enPassantX < 0) fen += '-';
    else { fen += char('a' + s.enPassantX); fen += char('8' - s.enPassantY); }
    return fen + " " + std::to_string(s.polotahyBezBrani) + " " + std::to_string(celeTahy);
}
#endif
