#ifndef SACHOVNICE_H
#define SACHOVNICE_H
#include <SDL/SDL.h>
#include "grafika.h"
//#include"figurka.h"
#include <list>
#include <vector>
#include <chrono>
#include <thread>
#include <memory>
#include "tabulka.h"

class Figurka;
struct Tah {
    int fromX;
    int fromY;
    int toX;
    int toY;
    int hodnota;
    int priorita;
    bool rosada;
    bool promoce;
    int promoceTyp;
    Figurka* promoce2;
    Figurka* vyhozena;
    bool enPassant;
    int zajataX;
    int zajataY;
    int predchoziEnPassantX;
    int predchoziEnPassantY;
    int predchoziPocetTahu;
    int predchoziPolotahy; // fifty-move halfmove clock before this move
    bool davaSach;
};

struct NastaveniHodnoceni {
    double pesaci = 1.0;
    double veze = 1.0;
    double kone = 1.0;
    double pohyblivostDamy = 1.0;
    double koncovky = 1.0;
    double zonaDamy = 1.0;
};

struct StatistikyHledani {
    Uint64 pocetPozic = 0;
    Uint64 zasahyTabulky = 0;
    int dokoncenaHloubka = 0;
    double casMs = 0.0;
    unsigned pocetPracovniku = 0;
    int hodnota = 0;
    bool zKnihy = false;
    Uint64 prodlouzeni = 0;
    Uint64 ticheSachy = 0;
    Uint64 odriznuti = 0;
};

class Sachovnice
{
public:

    int hodnota;
    bool hraju;
    explicit Sachovnice(bool nactiGrafiku = true);
    Sachovnice(const Sachovnice& zdroj, bool jenHledani);
    ~Sachovnice();
    Figurka* pozice[8][8];
    bool grafikaFigurek;
    int rozmery_sachovnice;
    int ctverecky;
    int strana_ctverecku;
    void kresli();
    void reset();
    void klik(int kx, int ky);
    int barvicka;
    int vybrana[2];
    bool vybrano;
    bool sudex;
    bool validniTahVez(int fromY, int fromX, int toY, int toX);
    bool jeNepritel(int x,int y, int barva);
    bool jeFigurka(int x, int y);
    int cerneBody();
    int bileBody();
    Obrazek ramecek;
    Obrazek Sach_Alert;
    Obrazek Sach_Mat_Alert;
    int ramecekx;
    int rameceky;
    bool mozneTah[8][8];
    std::list<Tah> tahZpet;
    void tahniZpet();
    bool jePolickoOhrozeno(int x , int y, int barvaUtocnika );
    bool jeSach(int barvaKrale);
    void robot();

    Tah najdiTahRobota(int casNaTahMs = 4000, int maxHloubka = 32, unsigned maxPracovniku = 0, bool pouzijKnihu = true);
    StatistikyHledani statistiky;
    std::vector<StatistikyHledani> prubehHledani;
    NastaveniHodnoceni nastaveni;
    void pohni(int fromY, int fromX, int toY, int toX, int promoceTyp = 4);
    void nastavPromoci(int typ);
    int hodnotaTahu;
    int hodnotaSachovnice();
    int statickeHodnoceni();
    int negaMax(int hloubka, int alpha, int beta, int barva, int vzdalenost = 0, int zbyvaProdlouzeni = 1);
    int quiescence(int alpha, int beta, int barva, int ply, int qHloubka = 0);
    void seradTahy(std::vector<Tah>& tahy, int vzdalenost, const Hashtable* zaznam = NULL);
    std::vector<Tah> generujTahy(int barva, bool jenBrani = false);
    bool tahZOteviraciKnihy(Tah& tah) const;
    bool doselCas() const;
    void tahniZpetuser();
    bool jeMat(int barvaKrale);
    bool jeRemizaOpakovanim() const;
    bool jeRemizaFifty() const;
    bool jeRemizaMaterialem() const;
    bool jeRemiza() const;
    bool jeKonecHry();
    const char* textKonceHry();
    int indexEnPassant();
    Uint64 hashHledani() const;
    void prank();
    void initZorbistTable();
    Uint64 table[8][8][12];
    Uint64 castleRights[16];
    Uint64 enPassantHash[65];
    void genHashForWholeTable();
    Uint64 cislogenerator();
    Uint64 hash = 0;
    std::shared_ptr<TranspozicniTabulka> tabulka;
    Uint64 blackToMove;
    int enPassantX;
    int enPassantY;
    int polotahyBezBrani; // halfmoves since pawn move or capture (fifty-move)
    std::vector<Uint64> historieHash; // positions after each committed move
    int vybranaPromoce;
    std::chrono::steady_clock::time_point konecHledani;
    bool vyprselCas;
    int pravaRosady() const;

private:

    int killer[128][2] = {};
    int historieTahu[2][64][64] = {};
    void ulozDobryTah(const Tah& tah, int hloubka, int vzdalenost);
    bool davaTahSach(const Tah& tah);

    Figurka* kopieFigurky(const Figurka* figurka, bool nactiGrafiku) const;
    double fazeHry() const; // 1 = opening/middlegame, 0 = endgame

};

#endif // SACHOVNICE_H
