#ifndef TABULKA_H
#define TABULKA_H
#include <SDL/SDL.h>
#include <vector>
#include <mutex>
#include <array>
#include <atomic>

struct Hashtable {
    int hloubka = 0;
    Uint64 tahHash = 0;
    int hodnota = 0;
    int typ = 0; // 0 presne, 1 dolni mez, 2 horni mez
    int fromX = -1, fromY = 0, toX = 0, toY = 0, promoceTyp = 4;
    unsigned generace = 0;
    bool platny = false;
};

// Jedna omezena tabulka pro celou hru, sdilena kopiemi pro hledani.
class TranspozicniTabulka {
public:
    explicit TranspozicniTabulka(size_t megabajty = 16);
    bool najdi(Uint64 klic, Hashtable& zaznam);
    void uloz(Hashtable zaznam);
    void novaGenerace();
    void vymaz();
    size_t velikostBajtu() const { return pole.size() * sizeof(Hashtable); }
private:
    std::vector<Hashtable> pole;
    // Nezavisle kosiky mohou obsluhovat ruzni pracovnici soucasne.
    std::array<std::mutex, 64> zamky;
    std::atomic<unsigned> generace{1};
};
#endif
