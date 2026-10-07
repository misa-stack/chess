#include <SDL/SDL.h>
#include "grafika.h"
#include "sachovnice.h"
#include "pesak.h"
#include "Vez.h"
#include "kun.h"
#include "strelec.h"
#include "kralovna.h"
#include "kral.h"
#include <vector>
#include <algorithm>
#include <chrono>
#include <atomic>
#include <thread>
#include <cmath>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <numeric>

static const int HODNOTA_MATU = 99999;
static const int HRANICE_MATU = 90000;

static int hodnotaDoTabulky(int hodnota, int vzdalenost)
{
    if (hodnota >= HRANICE_MATU) return hodnota + vzdalenost;
    if (hodnota <= -HRANICE_MATU) return hodnota - vzdalenost;
    return hodnota;
}

static int hodnotaZTabulky(int hodnota, int vzdalenost)
{
    if (hodnota >= HRANICE_MATU) return hodnota - vzdalenost;
    if (hodnota <= -HRANICE_MATU) return hodnota + vzdalenost;
    return hodnota;
}

static Figurka* vytvorPromoci(int typ, int barva, bool nactiGrafiku)
{
    switch (typ) {
        case 1: return new Vez(barva, nactiGrafiku);
        case 2: return new Kun(barva, nactiGrafiku);
        case 3: return new Strelec(barva, nactiGrafiku);
        default: return new Kralovna(barva, nactiGrafiku);
    }
}

Sachovnice::Sachovnice(bool nactiGrafiku)
{
    tabulka.reset(new TranspozicniTabulka());
    grafikaFigurek = nactiGrafiku;
    hodnota = 0;
    hraju = true;
    rozmery_sachovnice = 800;
    ctverecky = 8;
    strana_ctverecku = rozmery_sachovnice / ctverecky;
    vybrano = false;
    barvicka = BILAF;
    enPassantX = -1;
    enPassantY = -1;
    polotahyBezBrani = 0;
    vybranaPromoce = 4;
    konecHledani = std::chrono::steady_clock::time_point::max();
    vyprselCas = false;

    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            pozice[r][c] = NULL;

    initZorbistTable();
    reset();


    if (grafikaFigurek) {
        ramecek.nacti("ramecek.png");
        Sach_Alert.nacti("sach.png");
        Sach_Mat_Alert.nacti("sachmat.png");
    }
    ramecekx = -1;
    rameceky = -1;

    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            mozneTah[r][c] = false;
}

Sachovnice::~Sachovnice()
{
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            delete pozice[r][c];
    while (!tahZpet.empty()) {
        Tah t = tahZpet.back();
        tahZpet.pop_back();
        delete t.vyhozena;
        if (t.promoce) delete t.promoce2;
    }
}

Figurka* Sachovnice::kopieFigurky(const Figurka* f, bool nactiGrafiku) const
{
    if (!f) return NULL;
    Figurka* kopie = NULL;
    switch (f->kdoJsi() % 6) {
        case 0: kopie = new Pesak(f->barva, nactiGrafiku); break;
        case 1: kopie = new Vez(f->barva, nactiGrafiku); break;
        case 2: kopie = new Kun(f->barva, nactiGrafiku); break;
        case 3: kopie = new Strelec(f->barva, nactiGrafiku); break;
        case 4: kopie = new Kralovna(f->barva, nactiGrafiku); break;
        case 5: kopie = new Kral(f->barva, nactiGrafiku); break;
    }
    if (kopie) {
        kopie->tah = f->tah;
        kopie->hodnota = f->hodnota;
        kopie->hodnotaKoncovka = f->hodnotaKoncovka;
    }
    return kopie;
}

Sachovnice::Sachovnice(const Sachovnice& zdroj, bool jenHledani)
{
    tabulka = zdroj.tabulka;
    nastaveni = zdroj.nastaveni;
    nastaveniHledani = zdroj.nastaveniHledani;
    rizeniHledani = zdroj.rizeniHledani;
    grafikaFigurek = !jenHledani && zdroj.grafikaFigurek;
    rozmery_sachovnice = zdroj.rozmery_sachovnice;
    ctverecky = zdroj.ctverecky;
    strana_ctverecku = zdroj.strana_ctverecku;
    hodnota = zdroj.hodnota;
    hraju = zdroj.hraju;
    barvicka = zdroj.barvicka;
    vybrano = false;
    vybranaPromoce = zdroj.vybranaPromoce;
    enPassantX = zdroj.enPassantX;
    enPassantY = zdroj.enPassantY;
    polotahyBezBrani = zdroj.polotahyBezBrani;
    historieHash = zdroj.historieHash;
    konecHledani = std::chrono::steady_clock::time_point::max();
    vyprselCas = false;
    memcpy(table, zdroj.table, sizeof(table));
    memcpy(castleRights, zdroj.castleRights, sizeof(castleRights));
    memcpy(enPassantHash, zdroj.enPassantHash, sizeof(enPassantHash));
    blackToMove = zdroj.blackToMove;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            pozice[r][c] = kopieFigurky(zdroj.pozice[r][c], false);
            mozneTah[r][c] = false;
        }
    genHashForWholeTable();
}

Uint64 Sachovnice::cislogenerator()
{
    return ((Uint64)rand())^((Uint64)rand()<<10)^((Uint64)rand()<<33);
}

void Sachovnice::initZorbistTable()
{
    for(int r = 0; r < 8; r++)
        for(int c = 0; c < 8; c++)
            for(int p = 0; p < 12; p++)
                table[r][c][p] = cislogenerator();

    blackToMove = cislogenerator();
    for (int i = 0; i < 16; ++i)
        castleRights[i] = cislogenerator();
    for (int i = 0; i < 65; ++i)
        enPassantHash[i] = cislogenerator();
}

bool Sachovnice::jeMat(int barvaKrale)
{
    return jeSach(barvaKrale) && generujTahy(barvaKrale).empty();
}

bool Sachovnice::jeFigurka(int y, int x)
{
    return pozice[y][x] != NULL;
}

bool Sachovnice::jeNepritel(int y, int x, int barva)
{
    return pozice[y][x] != NULL && pozice[y][x]->barva != barva;
}

void Sachovnice::prank()
{
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 2; c++)
        {
            if (pozice[r][c] != NULL)
            {
                delete pozice[r][c];
                pozice[r][c] = NULL;
            }
            if(r == 0)
            {
                if(c == 4)
                    new Kral(CERNAF);
            }
            else
            {
                new Kralovna(CERNAF);
            }
        }
    }
}

void Sachovnice::reset()
{
    tabulka->vymaz();
    memset(killer, 0, sizeof(killer));
    memset(historieTahu, 0, sizeof(historieTahu));
    memset(protitahy, 0, sizeof(protitahy));
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            if (pozice[r][c] != NULL)
            {
                delete pozice[r][c];
                pozice[r][c] = NULL;
            }

            int barvafigurky = (r < 2) ? CERNAF : BILAF;

            if (r == 1 || r == 6)
                pozice[r][c] = new Pesak(barvafigurky, grafikaFigurek);
            else if (r == 0 || r == 7)
            {
                if (c == 0 || c == 7) pozice[r][c] = new Vez(barvafigurky, grafikaFigurek);
                else if (c == 1 || c == 6) pozice[r][c] = new Kun(barvafigurky, grafikaFigurek);
                else if (c == 2 || c == 5) pozice[r][c] = new Strelec(barvafigurky, grafikaFigurek);
                else if (c == 3) pozice[r][c] = new Kralovna(barvafigurky, grafikaFigurek);
                else if (c == 4) pozice[r][c] = new Kral(barvafigurky, grafikaFigurek);
            }
        }
    }
    while (!tahZpet.empty())
    {
	    Tah t = tahZpet.back();
	    if(t.vyhozena) delete t.vyhozena;
        if (t.promoce) delete t.promoce2;
	    tahZpet.pop_back();
    }

    vybrano = false;
    barvicka = BILAF;
    enPassantX = -1;
    enPassantY = -1;
    polotahyBezBrani = 0;
    historieHash.clear();
    hash = 0;
    genHashForWholeTable();
    historieHash.push_back(hash);

    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            mozneTah[r][c] = false;
}

void Sachovnice::genHashForWholeTable()
{
    hash = 0;
    for(int r = 0; r < 8; r++)
    {
        for(int c = 0; c < 8; c++)
        {
            if(pozice[r][c] != NULL)
            {
                int whoami = pozice[r][c]->kdoJsi();
                hash = hash ^ table[r][c][whoami];
            }
        }
    }
    if(barvicka == CERNAF) hash ^= blackToMove;
    hash ^= castleRights[pravaRosady()];
    int enPassantIndex = indexEnPassant();
    hash ^= enPassantHash[enPassantIndex];
}

int Sachovnice::pravaRosady() const
{
    int prava = 0;
    for (int barva = BILAF; barva <= CERNAF; ++barva) {
        int rada = (barva == BILAF) ? 7 : 0;
        Kral* kral = dynamic_cast<Kral*>(pozice[rada][4]);
        if (!kral || kral->barva != barva || kral->tah != 0) continue;
        Figurka* leva = pozice[rada][0];
        Figurka* pravaVez = pozice[rada][7];
        if (leva && leva->barva == barva && dynamic_cast<Vez*>(leva) && leva->tah == 0)
            prava |= (barva == BILAF) ? 1 : 4;
        if (pravaVez && pravaVez->barva == barva && dynamic_cast<Vez*>(pravaVez) && pravaVez->tah == 0)
            prava |= (barva == BILAF) ? 2 : 8;
    }
    return prava;
}

void Sachovnice::kresli()
{
    hodnota = hodnotaSachovnice();
    if(jeMat(barvicka))
    {
        Sach_Mat_Alert.umisti(300,1);
        Sach_Mat_Alert.kresli();
    }
    else if(jeSach(barvicka))
    {
        Sach_Alert.umisti(400,1);
        Sach_Alert.kresli();
    }

    barva(101, 67, 33);
    obdelnik(80, 80, 920, 920);

    for (int r = 0; r < ctverecky; r++)
    {
        for (int c = 0; c < ctverecky; c++)
        {
            if ((r + c) % 2 == 1) barva(139, 69, 19);
            else barva(245, 245, 220);

            int x1 = strana_ctverecku + c * strana_ctverecku;
            int y1 = strana_ctverecku + r * strana_ctverecku;
            int x2 = x1 + strana_ctverecku - 1;
            int y2 = y1 + strana_ctverecku - 1;

            obdelnik(x1, y1, x2, y2);

            if (pozice[r][c])
                pozice[r][c]->kresli(x1 + 25, y1);
            if (mozneTah[r][c])
            {
                barva(180, 180, 180);
                kruh(x1 + strana_ctverecku / 2, y1 + strana_ctverecku / 2, 12);
            }
        }
    }

    if (vybrano)
    {
        int x1 = strana_ctverecku + ramecekx * strana_ctverecku;
        int y1 = strana_ctverecku + rameceky * strana_ctverecku;
        ramecek.umisti(x1, y1);
        ramecek.kresli();
    }
}

int Sachovnice::hodnotaSachovnice()
{
    if (jeMat(barvicka)) return barvicka == BILAF ? -99999 : 99999;
    if (jeRemiza() || generujTahy(barvicka).empty()) return 0;
    return statickeHodnoceni();
}

bool Sachovnice::jeRemizaFifty() const
{
    // 50 tahu kazdeho hrace = 100 polotahu bez brani a bez tahu pesakem.
    return polotahyBezBrani >= 100;
}

bool Sachovnice::jeRemizaOpakovanim() const
{
    int pocet = 0;
    for (Uint64 h : historieHash)
        if (h == hash) ++pocet;
    return pocet >= 3;
}

bool Sachovnice::jeRemiza() const
{
    // Hra automaticky uplatnuje narok na remizu.
    return jeRemizaFifty() || jeRemizaOpakovanim() || jeRemizaMaterialem();
}

bool Sachovnice::jeRemizaMaterialem() const
{
    int lehke = 0, kone = 0, barvaPole = -1;
    bool stejneBarvy = true;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        Figurka* f = pozice[y][x];
        if (!f || f->kdoJsi() % 6 == 5) continue;
        int typ = f->kdoJsi() % 6;
        if (typ != 2 && typ != 3) return false;
        ++lehke;
        if (typ == 2) ++kone;
        else {
            int b = (y + x) % 2;
            if (barvaPole >= 0 && barvaPole != b) stejneBarvy = false;
            barvaPole = b;
        }
    }
    // K, K+B nebo K+N proti K; pripadne pouze strelci jedne barvy poli.
    // Dva kone ani protibarevni strelci nejsou automaticky mrtva pozice.
    return lehke <= 1 || (kone == 0 && stejneBarvy);
}

bool Sachovnice::jeKonecHry()
{
    return jeRemiza() || generujTahy(barvicka).empty();
}

const char* Sachovnice::textKonceHry()
{
    if (generujTahy(barvicka).empty())
        return jeSach(barvicka) ? "Mat" : "Remiza pat";
    if (jeRemizaOpakovanim()) return "Remiza opakovani";
    if (jeRemizaFifty()) return "Remiza 50 tahu";
    if (jeRemizaMaterialem()) return "Remiza material";
    return "";
}

int Sachovnice::indexEnPassant()
{
    if (enPassantX < 0 || enPassantX > 7 || enPassantY < 0 || enPassantY > 7 ||
        pozice[enPassantY][enPassantX]) return 64;
    int smer = (barvicka == BILAF) ? -1 : 1;
    int rada = enPassantY - smer;
    if (rada < 0 || rada > 7) return 64;
    for (int x = enPassantX - 1; x <= enPassantX + 1; x += 2)
    {
        if (x < 0 || x > 7) continue;
        Figurka* f = pozice[rada][x];
        if (f && f->barva == barvicka && f->kdoJsi() % 6 == 0 &&
            f->validniTah(rada, x, enPassantY, enPassantX, this) &&
            f->validniTahSach(rada, x, enPassantY, enPassantX, this))
            return enPassantY * 8 + enPassantX;
    }
    return 64;
}

Uint64 Sachovnice::hashHledani() const
{
    // Stejna pozice muze mit jiny vysledek podle historie a pravidla 50 tahu.
    // Tento klic je pouze pro hledani; opakovani pouziva puvodni hash pozice.
    Uint64 klic = hash ^ (Uint64(polotahyBezBrani) * 0x9e3779b97f4a7c15ULL);
    size_t pocet = std::min(historieHash.size(), size_t(polotahyBezBrani) + 1);
    for (size_t i = historieHash.size() - pocet; i < historieHash.size(); i++)
        klic ^= historieHash[i] + 0x9e3779b97f4a7c15ULL + (klic << 6) + (klic >> 2);
    const double vahy[] = {nastaveni.pesaci, nastaveni.veze, nastaveni.kone,
        nastaveni.pohyblivostDamy, nastaveni.koncovky, nastaveni.zonaDamy, nastaveni.pozicni};
    for (double vaha : vahy) {
        Uint64 bity;
        static_assert(sizeof(bity) == sizeof(vaha), "64bit double");
        memcpy(&bity, &vaha, sizeof(bity));
        klic ^= bity + 0x9e3779b97f4a7c15ULL + (klic << 6) + (klic >> 2);
    }
    return klic;
}

double Sachovnice::fazeHry() const
{
    int material = 0;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            Figurka* f = pozice[r][c];
            if (!f) continue;
            switch (f->kdoJsi() % 6) {
                case 1: material += 2; break; // rook
                case 2: material += 1; break; // knight
                case 3: material += 1; break; // bishop
                case 4: material += 4; break; // queen
                default: break;
            }
        }
    const double maxMaterial = 24.0;
    double faze = material / maxMaterial;
    if (faze > 1.0) faze = 1.0;
    return faze;
}

int Sachovnice::statickeHodnoceni()
{

    const double faze = fazeHry();
    double skore = 0.0;
    for(int r = 0; r < 8; r++)
    {
        for(int c = 0; c < 8; c++)
        {
            if(pozice[r][c])
            {
                Figurka* f = pozice[r][c];
                if(f->barva == BILAF)
                    skore += f->hodnotaFigurky(r,c,this,faze);
                if(f->barva == CERNAF)
                    skore -= f->hodnotaFigurky(r,c,this,faze);
            }
        }
    }
    if (nastaveni.pozicni != 0.0)
        skore += nastaveni.pozicni * pozicniHodnoceni(faze);
    return static_cast<int>(std::lround(skore * 10.0));
}

bool Sachovnice::doselCas() const
{
    return (rizeniHledani && rizeniHledani->stop.load(std::memory_order_relaxed)) ||
        std::chrono::steady_clock::now() >= konecHledani;
}

bool Sachovnice::konecNaUzlu()
{
    if (doselCas()) return true;
    if (rizeniHledani && rizeniHledani->limitUzlu &&
        rizeniHledani->uzly.fetch_add(1, std::memory_order_relaxed) >= rizeniHledani->limitUzlu) {
        rizeniHledani->stop.store(true, std::memory_order_relaxed);
        return true;
    }
    return false;
}


std::vector<Tah> Sachovnice::generujTahy(int barva, bool jenBrani)
{
    bool zonaDamy[8][8] = {};
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c) {
            Figurka* d = pozice[r][c];
            if (!d || d->barva == barva || d->kdoJsi() % 6 != 4) continue;
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x)
                    if (Kralovna::jeVZone(r, c, y, x))
                        zonaDamy[y][x] = true;
        }

    std::vector<Tah> tahy;
    tahy.reserve(64);
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
        {
            Figurka* f = pozice[r][c];
            if (f && f->barva == barva) f->generujTahy(r, c, this, tahy, jenBrani);
        }
    for (Tah& t : tahy)
        if (!pozice[t.toY][t.toX] && zonaDamy[t.toY][t.toX])
            t.priorita -= static_cast<int>(std::lround(nastaveni.zonaDamy * Kralovna::penaltaZonaDamy * 100.0));
    std::sort(tahy.begin(), tahy.end(), [](const Tah& a, const Tah& b) { return a.priorita > b.priorita; });
    return tahy;
}


static int cisloTahu(const Tah& t)
{
    return 1 + (((t.fromY * 8 + t.fromX) * 64 + t.toY * 8 + t.toX) * 5 + t.promoceTyp);
}

bool Sachovnice::maLegalniTah(int barva)
{
    // Pro pat staci prvni figurka s legalnim tahem, bez razeni a zony damy.
    std::vector<Tah> tahy;
    tahy.reserve(32);
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        Figurka* f = pozice[y][x];
        if (!f || f->barva != barva) continue;
        f->generujTahy(y, x, this, tahy, false);
        if (!tahy.empty()) return true;
    }
    return false;
}

bool Sachovnice::davaTahSach(const Tah& t)
{
    // Legalita uz byla overena. Docasne zmenime jen figurky, ne historii a hash.
    Figurka* puvodni = pozice[t.fromY][t.fromX];
    Figurka* zajata = pozice[t.toY][t.toX];
    Figurka* enPassant = t.enPassant ? pozice[t.fromY][t.toX] : NULL;
    std::unique_ptr<Figurka> povysena(t.promoce ? vytvorPromoci(t.promoceTyp, puvodni->barva, false) : NULL);
    bool rosada = puvodni->kdoJsi() % 6 == 5 && abs(t.toX - t.fromX) == 2;
    int vezOd = t.toX == 6 ? 7 : 0, vezNa = t.toX == 6 ? 5 : 3;
    pozice[t.toY][t.toX] = povysena ? povysena.get() : puvodni;
    pozice[t.fromY][t.fromX] = NULL;
    if (t.enPassant) pozice[t.fromY][t.toX] = NULL;
    if (rosada) { pozice[t.fromY][vezNa] = pozice[t.fromY][vezOd]; pozice[t.fromY][vezOd] = NULL; }
    bool sach = jeSach(1 - puvodni->barva);
    if (rosada) { pozice[t.fromY][vezOd] = pozice[t.fromY][vezNa]; pozice[t.fromY][vezNa] = NULL; }
    if (t.enPassant) pozice[t.fromY][t.toX] = enPassant;
    pozice[t.fromY][t.fromX] = puvodni;
    pozice[t.toY][t.toX] = zajata;
    return sach;
}

void Sachovnice::seradTahy(std::vector<Tah>& tahy, int vzdalenost, const Hashtable* zaznam)
{
    int odpoved = 0;
    if (nastaveniHledani.protitahy && !tahZpet.empty()) {
        const Tah& pred = tahZpet.back();
        const Figurka* f = pozice[pred.toY][pred.toX];
        if (f && f->barva != barvicka) odpoved = protitahy[f->kdoJsi()][pred.toY * 8 + pred.toX];
    }
    for (Tah& t : tahy) {
        bool brani = pozice[t.toY][t.toX] || t.enPassant;
        t.skupinaRazeni = 0;
        int puvodniPriorita = t.priorita;
        t.davaSach = davaTahSach(t);
        if (brani) t.priorita = 100000 + puvodniPriorita;
        else t.priorita = puvodniPriorita;
        if (t.promoce) t.priorita += 200000;
        if (t.davaSach) t.priorita += 60000;
        if (!brani && !t.promoce) {
            int cislo = cisloTahu(t);
            if (vzdalenost < 128 && cislo == killer[vzdalenost][0]) t.priorita += 50000;
            else if (vzdalenost < 128 && cislo == killer[vzdalenost][1]) t.priorita += 40000;
            else if (odpoved && cislo == odpoved) {
                t.priorita += 30000;
                ++statistiky.zasahyProtitahu;
            }
            t.priorita += historieTahu[barvicka][t.fromY * 8 + t.fromX][t.toY * 8 + t.toX];
        }
        if (nastaveniHledani.razeniVymen) {
            int vymena = 0;
            if (brani || t.promoce) {
                ++statistiky.odhadyVymen;
                vymena = odhadVymeny(t);
                if (vymena < 0) ++statistiky.zaporneVymeny;
            }
            t.skupinaRazeni = t.promoce ? 5 : (brani && vymena >= 0 ? 4 :
                (t.davaSach ? 3 : (!brani ? 2 : 1)));
        }
        if (zaznam && t.fromX == zaznam->fromX && t.fromY == zaznam->fromY &&
            t.toX == zaznam->toX && t.toY == zaznam->toY && t.promoceTyp == zaznam->promoceTyp) {
            t.priorita = 1000000;
            if (nastaveniHledani.razeniVymen) t.skupinaRazeni = 6;
        }
    }
    std::stable_sort(tahy.begin(), tahy.end(), [](const Tah& a, const Tah& b) {
        return a.skupinaRazeni != b.skupinaRazeni ? a.skupinaRazeni > b.skupinaRazeni : a.priorita > b.priorita;
    });
}

void Sachovnice::ulozDobryTah(const Tah& t, int hloubka, int vzdalenost)
{
    if (t.promoce || t.enPassant || pozice[t.toY][t.toX]) return;
    int cislo = cisloTahu(t);
    if (nastaveniHledani.protitahy && !tahZpet.empty()) {
        const Tah& pred = tahZpet.back();
        const Figurka* f = pozice[pred.toY][pred.toX];
        if (f && f->barva != barvicka) protitahy[f->kdoJsi()][pred.toY * 8 + pred.toX] = cislo;
    }
    if (vzdalenost < 128 && killer[vzdalenost][0] != cislo) {
        killer[vzdalenost][1] = killer[vzdalenost][0];
        killer[vzdalenost][0] = cislo;
    }
    int& skore = historieTahu[barvicka][t.fromY * 8 + t.fromX][t.toY * 8 + t.toX];
    int bonus = std::min(1000, hloubka * hloubka * 16);
    skore += bonus - skore * bonus / 16000;
}

int Sachovnice::quiescence(int alpha, int beta, int barva, int ply, int qHloubka)
{
    ++statistiky.pocetPozic;
    if (konecNaUzlu()) { vyprselCas = true; return 0; }
    bool vSachu = jeSach(barva);
    bool jenBrani = nastaveniHledani.rychlaQuiescence && !vSachu && qHloubka > 0;
    std::vector<Tah> tahy = generujTahy(barva, jenBrani);
    if (jenBrani) ++statistiky.qJenBrani;
    if (tahy.empty() && (!jenBrani || !maLegalniTah(barva)))
        return vSachu ? -HODNOTA_MATU + ply : 0;
    if (jeRemiza()) return 0;
    int hodnota = 0;
    if (vSachu && nastaveniHledani.bezEvaluaceVSachu) ++statistiky.vynechaneEvaluace;
    else hodnota = (barva == BILAF) ? statickeHodnoceni() : -statickeHodnoceni();
    // V sachu se nesmi pouzit stand-pat. Na bezpecnostnim limitu hodnotime unik.
    if (ply >= 96 || qHloubka >= 24) {
        if (!vSachu) return hodnota;
        int nejlepsi = -100000;
        for (const Tah& t : tahy) {
            pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
            int skore;
            if (jeMat(barvicka)) skore = HODNOTA_MATU - ply - 1;
            else if (jeRemiza() || generujTahy(barvicka).empty()) skore = 0;
            else skore = (barva == BILAF ? 1 : -1) * statickeHodnoceni();
            tahniZpet();
            nejlepsi = std::max(nejlepsi, skore);
        }
        return nejlepsi;
    }
    if (!vSachu) {
        if (hodnota >= beta) return hodnota;
        if (hodnota > alpha) alpha = hodnota;
    }
    // Tiche sachy jen na zacatku quiescence; obrany proti sachu vzdy vsechny.
    if (!jenBrani && !vSachu && qHloubka >= 1)
        tahy.erase(std::remove_if(tahy.begin(), tahy.end(), [&](const Tah& t) {
            return !pozice[t.toY][t.toX] && !t.enPassant && !t.promoce;
        }), tahy.end());
    seradTahy(tahy, ply);
    for (const Tah& t : tahy) {
        bool tichy = !pozice[t.toY][t.toX] && !t.enPassant && !t.promoce;
        if (!vSachu && tichy && !(qHloubka == 0 && t.davaSach)) continue;
        if (!vSachu && tichy) ++statistiky.ticheSachy;
        pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
        int hodnotaTahu = -quiescence(-beta, -alpha, barvicka, ply + 1, qHloubka + 1);
        tahniZpet();
        if (vyprselCas) return 0;
        if (hodnotaTahu >= beta) return hodnotaTahu;
        if (hodnotaTahu > alpha) alpha = hodnotaTahu;
    }
    return alpha;
}

int Sachovnice::negaMax(int hloubka, int alpha, int beta, int barva, int vzdalenost, int zbyvaProdlouzeni)
{
    if (hloubka <= 0 || vzdalenost >= 96) return quiescence(alpha, beta, barva, vzdalenost);
    ++statistiky.pocetPozic;
    if (konecNaUzlu()) { vyprselCas = true; return 0; }
    if (jeRemiza()) return jeMat(barva) ? -HODNOTA_MATU + vzdalenost : 0;
    if (nastaveniHledani.mezeMatu) {
        alpha = std::max(alpha, -HODNOTA_MATU + vzdalenost);
        beta = std::min(beta, HODNOTA_MATU - vzdalenost - 1);
        if (alpha >= beta) { ++statistiky.odriznutiMatem; return alpha; }
    }
    Uint64 klic = hashHledani() ^ (Uint64(zbyvaProdlouzeni) * 0xd6e8feb86659fd93ULL);
    if (!tahZpet.empty() && tahZpet.back().vyhozena)
        klic ^= Uint64(1 + tahZpet.back().toY * 8 + tahZpet.back().toX) * 0xa0761d6478bd642fULL;
    const int puvodniAlpha = alpha, puvodniBeta = beta;
    Hashtable zaznam;
    bool nalezen = tabulka->najdi(klic, zaznam);
    if (nalezen) ++statistiky.zasahyTabulky;
    if (nalezen && zaznam.hloubka >= hloubka) {
        int hodnota = hodnotaZTabulky(zaznam.hodnota, vzdalenost);
        if (zaznam.typ == 0) return hodnota;
        // Nemeni se okno; ukladani meze pak odpovida skutecne prohledanemu oknu.
        if (zaznam.typ == 1 && hodnota >= beta) return hodnota;
        if (zaznam.typ == 2 && hodnota <= alpha) return hodnota;
    }
    std::vector<Tah> tahy = generujTahy(barva);
    bool vSachu = jeSach(barva);
    if (tahy.empty()) return vSachu ? -HODNOTA_MATU + vzdalenost : 0;
    seradTahy(tahy, vzdalenost, nalezen ? &zaznam : NULL);
    Tah nejlepsi = tahy[0];
    int maxEval = -100000;
    bool prvni = true;
    for (const Tah& t : tahy) {
        bool brani = pozice[t.toY][t.toX] || t.enPassant;
        bool vynuceneBrani = brani && tahy.size() == 1;
        if (brani && !tahZpet.empty()) {
            const Tah& predchozi = tahZpet.back();
            vynuceneBrani |= predchozi.vyhozena && predchozi.toX == t.toX && predchozi.toY == t.toY;
        }
        Figurka* f = pozice[t.fromY][t.fromX];
        bool volnyPredPromoci = f->kdoJsi() % 6 == 0 &&
            (barva == BILAF ? t.toY <= 1 : t.toY >= 6) &&
            static_cast<Pesak*>(f)->jeVolny(t.fromY, t.fromX, this);
        int navic = zbyvaProdlouzeni > 0 && hloubka == 1 &&
            (t.davaSach || (vSachu && tahy.size() == 1) || vynuceneBrani || t.promoce || volnyPredPromoci) ? 1 : 0;
        statistiky.prodlouzeni += navic;
        pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
        int eval;
        if (nastaveniHledani.hlavniVarianta && !prvni && beta - alpha > 1) {
            // Nejprve overime, zda tah vubec prekonava dosavadni alpha.
            ++statistiky.pvsPokusy;
            eval = -negaMax(hloubka - 1 + navic, -alpha - 1, -alpha, barvicka,
                vzdalenost + 1, zbyvaProdlouzeni - navic);
            if (!vyprselCas && eval > alpha && eval < beta) {
                ++statistiky.pvsOpakovani;
                eval = -negaMax(hloubka - 1 + navic, -beta, -alpha, barvicka,
                    vzdalenost + 1, zbyvaProdlouzeni - navic);
            }
        } else {
            eval = -negaMax(hloubka - 1 + navic, -beta, -alpha, barvicka,
                vzdalenost + 1, zbyvaProdlouzeni - navic);
        }
        tahniZpet();
        if (vyprselCas) return 0;
        prvni = false;
        if (eval > maxEval) { maxEval = eval; nejlepsi = t; }
        alpha = std::max(alpha, eval);
        if (alpha >= beta) {
            ++statistiky.odriznuti;
            ulozDobryTah(t, hloubka, vzdalenost);
            if (nastaveniHledani.zapornaHistorie && !brani && !t.promoce) {
                int postih = std::min(1000, hloubka * hloubka * 16);
                for (const Tah& drive : tahy) {
                    if (&drive == &t) break;
                    if (drive.promoce || drive.enPassant || drive.davaSach || pozice[drive.toY][drive.toX]) continue;
                    int& h = historieTahu[barva][drive.fromY * 8 + drive.fromX][drive.toY * 8 + drive.toX];
                    h -= postih + h * postih / 16000;
                    ++statistiky.postihyHistorie;
                }
            }
            break;
        }
    }
    zaznam.tahHash = klic; zaznam.hloubka = hloubka;
    zaznam.hodnota = hodnotaDoTabulky(maxEval, vzdalenost);
    zaznam.typ = maxEval <= puvodniAlpha ? 2 : (maxEval >= puvodniBeta ? 1 : 0);
    zaznam.fromX = nejlepsi.fromX; zaznam.fromY = nejlepsi.fromY;
    zaznam.toX = nejlepsi.toX; zaznam.toY = nejlepsi.toY; zaznam.promoceTyp = nejlepsi.promoceTyp;
    tabulka->uloz(zaznam);
    return maxEval;
}
Tah Sachovnice::najdiTahRobota(int casNaTahMs, int maxHloubka, unsigned maxPracovniku, bool pouzijKnihu,
                             const std::vector<Tah>* povoleneTahy)
{
    auto zacatek = std::chrono::steady_clock::now();
    statistiky = StatistikyHledani();
    prubehHledani.clear();
    vyprselCas = false;
    konecHledani = zacatek + std::chrono::milliseconds(std::max(0, casNaTahMs));
    auto ulozCas = [&]() {
        statistiky.casMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - zacatek).count();
    };

    if (jeRemiza()) {
        Tah zadny = {}; zadny.fromX = -1;
        ulozCas();
        return zadny;
    }
    std::vector<Tah> tahy = generujTahy(barvicka);
    if (povoleneTahy) tahy.erase(std::remove_if(tahy.begin(), tahy.end(), [&](const Tah& t) {
        for (const Tah& p : *povoleneTahy)
            if (t.fromX == p.fromX && t.fromY == p.fromY && t.toX == p.toX &&
                t.toY == p.toY && t.promoceTyp == p.promoceTyp) return false;
        return true;
    }), tahy.end());
    if (tahy.empty()) {
        Tah zadny = {}; zadny.fromX = -1;
        ulozCas();
        return zadny;
    }

    const std::vector<Tah> knihovni = pouzijKnihu ? tahyZOteviraciKnihy() : std::vector<Tah>();
    auto poradiKnihy = [&](const Tah& t) {
        for (size_t i = 0; i < knihovni.size(); ++i) {
            const Tah& k = knihovni[i];
            if (t.fromX == k.fromX && t.fromY == k.fromY && t.toX == k.toX &&
                t.toY == k.toY && t.promoceTyp == k.promoceTyp) return i;
        }
        return knihovni.size();
    };
    for (const Tah& t : tahy)
        if (poradiKnihy(t) < knihovni.size()) ++statistiky.kandidatiKnihy;
    // Cela legalni mnozina zustava v hledani: pojmenovany gambit neni dukaz
    // dobreho tahu. Kniha urcuje pocatecni poradi, nikoli vysledne skore.
    std::stable_sort(tahy.begin(), tahy.end(), [&](const Tah& a, const Tah& b) {
        return poradiKnihy(a) < poradiKnihy(b);
    });

    Tah vybrany = tahy[0];
    statistiky.zKnihy = poradiKnihy(vybrany) < knihovni.size();
    if (doselCas() || maxHloubka <= 0) {
        vyprselCas = doselCas();
        ulozCas();
        return vybrany;
    }
    seradTahy(tahy, 0);
    std::stable_sort(tahy.begin(), tahy.end(), [&](const Tah& a, const Tah& b) {
        return poradiKnihy(a) < poradiKnihy(b);
    });
    const Uint64 korenOdhady = statistiky.odhadyVymen, korenZaporne = statistiky.zaporneVymeny;
    const unsigned jadra = std::thread::hardware_concurrency();
    const unsigned pocetPracovniku = std::min<unsigned>(tahy.size(),
        maxPracovniku ? maxPracovniku : (jadra > 1 ? jadra - 1 : 1));
    statistiky.pocetPracovniku = pocetPracovniku;
    tabulka->novaGenerace();
    std::vector<std::unique_ptr<Sachovnice>> pozicePracovniku;
    for (unsigned i = 0; i < pocetPracovniku; i++) {
        pozicePracovniku.emplace_back(new Sachovnice(*this, true));
        pozicePracovniku.back()->konecHledani = konecHledani;
    }

    struct Vysledek { int hodnota; bool hotovy; };
    std::vector<Vysledek> vysledky(tahy.size(), Vysledek{0, false});
    std::vector<size_t> poradi(tahy.size());
    std::iota(poradi.begin(), poradi.end(), 0);
    std::mutex zamyk;
    std::condition_variable novaHloubka, hloubkaHotova;
    int zadanaHloubka = 0;
    unsigned hotovi = 0;
    bool konec = false;
    std::vector<std::thread> pracovnici;
    auto ukonciPracovniky = [&]() {
        {
            std::lock_guard<std::mutex> zamek(zamyk);
            konec = true;
        }
        novaHloubka.notify_all();
        for (std::thread& pracovnik : pracovnici)
            if (pracovnik.joinable()) pracovnik.join();
    };

    try {
        for (unsigned i = 0; i < pocetPracovniku; i++) {
            pracovnici.emplace_back([&, i]() {
                Sachovnice& lokalni = *pozicePracovniku[i];
                int posledniHloubka = 0;
                int minuleSkore = 0;
                for (;;) {
                    int hloubka;
                    {
                        std::unique_lock<std::mutex> zamek(zamyk);
                        novaHloubka.wait(zamek, [&]() { return konec || zadanaHloubka > posledniHloubka; });
                        if (konec) return;
                        hloubka = zadanaHloubka;
                    }
                    // Kazdy pracovnik zuzuje okno kolem sveho vlastniho maxima
                    // z dokoncene hloubky. Selhani se vzdy overi ve stejne hloubce.
                    int polomer = lokalni.nastaveniHledani.aspirace && hloubka >= 4 &&
                        std::abs(minuleSkore) < HRANICE_MATU ?
                        std::max(1, std::min(100000, lokalni.nastaveniHledani.oknoAspirace)) : 100000;
                    for (;;) {
                        int dolni = polomer == 100000 ? -100000 : std::max(-100000, minuleSkore - polomer);
                        int horni = polomer == 100000 ? 100000 : std::min(100000, minuleSkore + polomer);
                        if (polomer < 100000) ++lokalni.statistiky.aspiracniPokusy;
                        for (size_t index : poradi)
                            if (index % pocetPracovniku == i) vysledky[index] = Vysledek{0, false};
                        int nejlepsiHodnota = -100000;
                        int alpha = dolni;
                        for (size_t index : poradi) {
                            if (index % pocetPracovniku != i) continue;
                            if (lokalni.doselCas()) { lokalni.vyprselCas = true; break; }
                            const Tah& t = tahy[index];
                            lokalni.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
                            int hodnota = -lokalni.negaMax(hloubka - 1, -horni, -alpha, lokalni.barvicka, 1);
                            lokalni.tahniZpet();
                            vysledky[index] = Vysledek{hodnota, !lokalni.vyprselCas};
                            if (lokalni.vyprselCas) break;
                            nejlepsiHodnota = std::max(nejlepsiHodnota, hodnota);
                            alpha = std::max(alpha, hodnota);
                            if (alpha >= horni) break;
                        }
                        if (lokalni.vyprselCas) {
                            // Ani uplny fail-low pruchod neni dokoncena iterace.
                            for (size_t index : poradi)
                                if (index % pocetPracovniku == i) vysledky[index].hotovy = false;
                            break;
                        }
                        if (nejlepsiHodnota > dolni && nejlepsiHodnota < horni) {
                            minuleSkore = nejlepsiHodnota;
                            break;
                        }
                        if (nejlepsiHodnota <= dolni) ++lokalni.statistiky.aspiraceDolni;
                        else ++lokalni.statistiky.aspiraceHorni;
                        polomer = std::min(100000, polomer * 4);
                    }
                    {
                        std::lock_guard<std::mutex> zamek(zamyk);
                        posledniHloubka = hloubka;
                        ++hotovi;
                    }
                    hloubkaHotova.notify_one();
                }
            });
        }

        for (int hloubka = 1; hloubka <= maxHloubka && !doselCas(); hloubka++) {
            {
                std::lock_guard<std::mutex> zamek(zamyk);
                std::fill(vysledky.begin(), vysledky.end(), Vysledek{0, false});
                hotovi = 0;
                zadanaHloubka = hloubka;
            }
            novaHloubka.notify_all();
            {
                std::unique_lock<std::mutex> zamek(zamyk);
                hloubkaHotova.wait(zamek, [&]() { return hotovi == pocetPracovniku; });
            }
            bool uplnaHloubka = true;
            size_t nejlepsi = poradi[0];
            for (size_t index : poradi) {
                if (!vysledky[index].hotovy) { uplnaHloubka = false; break; }
                if (vysledky[index].hodnota > vysledky[nejlepsi].hodnota) nejlepsi = index;
            }
            if (!uplnaHloubka) break;
            vybrany = tahy[nejlepsi];
            vybrany.hodnota = vysledky[nejlepsi].hodnota;
            statistiky.hodnota = vybrany.hodnota;
            statistiky.zKnihy = poradiKnihy(vybrany) < knihovni.size();
            statistiky.dokoncenaHloubka = hloubka;
            statistiky.pocetPozic = statistiky.zasahyTabulky = 0;
            statistiky.prodlouzeni = statistiky.ticheSachy = statistiky.odriznuti = 0;
            statistiky.pvsPokusy = statistiky.pvsOpakovani = statistiky.qJenBrani = 0;
            statistiky.odhadyVymen = korenOdhady;
            statistiky.zaporneVymeny = korenZaporne;
            statistiky.aspiracniPokusy = statistiky.aspiraceDolni = statistiky.aspiraceHorni = statistiky.odriznutiMatem = statistiky.postihyHistorie = 0;
            statistiky.zasahyProtitahu = statistiky.vynechaneEvaluace = 0;
            for (const auto& lokalni : pozicePracovniku) {
                statistiky.pocetPozic += lokalni->statistiky.pocetPozic;
                statistiky.zasahyTabulky += lokalni->statistiky.zasahyTabulky;
                statistiky.prodlouzeni += lokalni->statistiky.prodlouzeni;
                statistiky.ticheSachy += lokalni->statistiky.ticheSachy;
                statistiky.odriznuti += lokalni->statistiky.odriznuti;
                statistiky.pvsPokusy += lokalni->statistiky.pvsPokusy;
                statistiky.pvsOpakovani += lokalni->statistiky.pvsOpakovani;
                statistiky.qJenBrani += lokalni->statistiky.qJenBrani;
                statistiky.odhadyVymen += lokalni->statistiky.odhadyVymen;
                statistiky.zaporneVymeny += lokalni->statistiky.zaporneVymeny;
                statistiky.aspiracniPokusy += lokalni->statistiky.aspiracniPokusy;
                statistiky.aspiraceDolni += lokalni->statistiky.aspiraceDolni;
                statistiky.aspiraceHorni += lokalni->statistiky.aspiraceHorni;
                statistiky.odriznutiMatem += lokalni->statistiky.odriznutiMatem;
                statistiky.postihyHistorie += lokalni->statistiky.postihyHistorie;
                statistiky.zasahyProtitahu += lokalni->statistiky.zasahyProtitahu;
                statistiky.vynechaneEvaluace += lokalni->statistiky.vynechaneEvaluace;
            }
            ulozCas();
            prubehHledani.push_back(statistiky);
            std::stable_sort(poradi.begin(), poradi.end(), [&](size_t a, size_t b) {
                return vysledky[a].hodnota > vysledky[b].hodnota;
            });
            if (statistiky.hodnota >= HRANICE_MATU && HODNOTA_MATU - statistiky.hodnota <= hloubka)
                break;
        }
    } catch (...) {
        ukonciPracovniky();
        throw;
    }
    ukonciPracovniky();
    statistiky.pocetPozic = statistiky.zasahyTabulky = 0;
    statistiky.prodlouzeni = statistiky.ticheSachy = statistiky.odriznuti = 0;
    statistiky.pvsPokusy = statistiky.pvsOpakovani = statistiky.qJenBrani = 0;
    statistiky.odhadyVymen = korenOdhady;
    statistiky.zaporneVymeny = korenZaporne;
    statistiky.aspiracniPokusy = statistiky.aspiraceDolni = statistiky.aspiraceHorni = statistiky.odriznutiMatem = statistiky.postihyHistorie = 0;
    statistiky.zasahyProtitahu = statistiky.vynechaneEvaluace = 0;
    for (const auto& lokalni : pozicePracovniku) {
        statistiky.pocetPozic += lokalni->statistiky.pocetPozic;
        statistiky.zasahyTabulky += lokalni->statistiky.zasahyTabulky;
        statistiky.prodlouzeni += lokalni->statistiky.prodlouzeni;
        statistiky.ticheSachy += lokalni->statistiky.ticheSachy;
        statistiky.odriznuti += lokalni->statistiky.odriznuti;
        statistiky.pvsPokusy += lokalni->statistiky.pvsPokusy;
        statistiky.pvsOpakovani += lokalni->statistiky.pvsOpakovani;
        statistiky.qJenBrani += lokalni->statistiky.qJenBrani;
        statistiky.odhadyVymen += lokalni->statistiky.odhadyVymen;
        statistiky.zaporneVymeny += lokalni->statistiky.zaporneVymeny;
        statistiky.aspiracniPokusy += lokalni->statistiky.aspiracniPokusy;
        statistiky.aspiraceDolni += lokalni->statistiky.aspiraceDolni;
        statistiky.aspiraceHorni += lokalni->statistiky.aspiraceHorni;
        statistiky.odriznutiMatem += lokalni->statistiky.odriznutiMatem;
        statistiky.postihyHistorie += lokalni->statistiky.postihyHistorie;
        statistiky.zasahyProtitahu += lokalni->statistiky.zasahyProtitahu;
        statistiky.vynechaneEvaluace += lokalni->statistiky.vynechaneEvaluace;
    }
    vyprselCas = doselCas();
    ulozCas();
    return vybrany;
}

void Sachovnice::robot()
{
    Tah vybrany = najdiTahRobota();
    if (vybrany.fromX >= 0 && vybrany.fromX < 8)
        pohni(vybrany.fromY, vybrany.fromX, vybrany.toY, vybrany.toX, vybrany.promoceTyp);
}
void Sachovnice::pohni(int fromY, int fromX, int toY, int toX, int promoceTyp) {
    if (jeRemiza()) return;
    Figurka* f = pozice[fromY][fromX];
    if (!f) return;

    Tah aktualniTah = {};
    aktualniTah.fromX = fromX;
    aktualniTah.fromY = fromY;
    aktualniTah.toX = toX;
    aktualniTah.toY = toY;
    aktualniTah.vyhozena = pozice[toY][toX];
    aktualniTah.promoce = false;
    aktualniTah.promoceTyp = promoceTyp;
    aktualniTah.rosada = false;
    aktualniTah.enPassant = false;
    aktualniTah.zajataX = toX;
    aktualniTah.zajataY = toY;
    aktualniTah.predchoziEnPassantX = enPassantX;
    aktualniTah.predchoziEnPassantY = enPassantY;
    aktualniTah.predchoziPocetTahu = f->tah;
    aktualniTah.predchoziPolotahy = polotahyBezBrani;

    Pesak* pesak = dynamic_cast<Pesak*>(f);
    if (pesak && toX == enPassantX && toY == enPassantY &&
        pozice[toY][toX] == NULL && abs(toX - fromX) == 1) {
        aktualniTah.enPassant = true;
        aktualniTah.zajataX = toX;
        aktualniTah.zajataY = fromY;
        aktualniTah.vyhozena = pozice[fromY][toX];
    }

    // Castling rights are position state, not derivable from piece placement.
    hash ^= castleRights[pravaRosady()];
    int staryEnPassant = indexEnPassant();
    hash ^= enPassantHash[staryEnPassant];

    hash ^= table[fromY][fromX][f->kdoJsi()];
    if (aktualniTah.vyhozena) {
        hash ^= table[aktualniTah.zajataY][aktualniTah.zajataX][aktualniTah.vyhozena->kdoJsi()];
    }

    if (pesak != NULL) {
        if ((pesak->barva == BILAF && toY == 0) || (pesak->barva == CERNAF && toY == 7)) {
            aktualniTah.promoce = true;
            aktualniTah.promoce2 = f;
        }
    }

    Kral* kral = dynamic_cast<Kral*>(f);
    if (kral != NULL) {
        int dy = abs(fromY - toY);
        int dx = abs(fromX - toX);
        if (dy == 0 && dx == 2) {
            aktualniTah.rosada = true;
        }
    }

    if (aktualniTah.promoce) {
        tahZpet.push_back(aktualniTah);
        pozice[toY][toX] = vytvorPromoci(promoceTyp, f->barva, grafikaFigurek);
        pozice[fromY][fromX] = NULL;
        f->pohlase(fromY, fromX, toY, toX, this);
    } else {
        if (aktualniTah.rosada) {
            int rookFrom = (toX == 6) ? 7 : 0;
            if (pozice[toY][rookFrom]) hash ^= table[toY][rookFrom][pozice[toY][rookFrom]->kdoJsi()];
        }
        tahZpet.push_back(aktualniTah);
        pozice[toY][toX] = f;
        pozice[fromY][fromX] = NULL;
        f->pohlase(fromY, fromX, toY, toX, this);
        if (aktualniTah.rosada) {
            int rookTo = (toX == 6) ? 5 : 3;
            if (pozice[toY][rookTo]) hash ^= table[toY][rookTo][pozice[toY][rookTo]->kdoJsi()];
        }
    }

    if (aktualniTah.enPassant)
        pozice[aktualniTah.zajataY][aktualniTah.zajataX] = NULL;

    enPassantX = -1;
    enPassantY = -1;
    if (pesak && abs(toY - fromY) == 2) {
        enPassantX = fromX;
        enPassantY = (fromY + toY) / 2;
    }

    if (pesak || aktualniTah.vyhozena)
        polotahyBezBrani = 0;
    else
        ++polotahyBezBrani;

    hash ^= table[toY][toX][pozice[toY][toX]->kdoJsi()];

    hash ^= blackToMove;
    barvicka = (barvicka == BILAF) ? CERNAF : BILAF;
    hash ^= castleRights[pravaRosady()];
    int novyEnPassant = indexEnPassant();
    hash ^= enPassantHash[novyEnPassant];
    historieHash.push_back(hash);
}

void Sachovnice::nastavPromoci(int typ)
{
    if (typ >= 1 && typ <= 4) vybranaPromoce = typ;
}

void Sachovnice::tahniZpet() {
    if (tahZpet.empty()) return;

    Tah posledni = tahZpet.back();
    tahZpet.pop_back();

    Figurka* f = pozice[posledni.toY][posledni.toX];
    if (!f) return;

    if (!historieHash.empty()) historieHash.pop_back();
    polotahyBezBrani = posledni.predchoziPolotahy;

    hash ^= castleRights[pravaRosady()];
    int aktualniEnPassant = indexEnPassant();
    hash ^= enPassantHash[aktualniEnPassant];

    hash ^= table[posledni.toY][posledni.toX][f->kdoJsi()];

    if (posledni.promoce) {
        delete pozice[posledni.toY][posledni.toX];
        pozice[posledni.fromY][posledni.fromX] = posledni.promoce2;
    }
    else {
        pozice[posledni.fromY][posledni.fromX] = f;
    }

    if (pozice[posledni.fromY][posledni.fromX]) {
        pozice[posledni.fromY][posledni.fromX]->tah = posledni.predchoziPocetTahu;
    }

    pozice[posledni.toY][posledni.toX] = NULL;
    if (posledni.enPassant)
        pozice[posledni.zajataY][posledni.zajataX] = posledni.vyhozena;
    else
        pozice[posledni.toY][posledni.toX] = posledni.vyhozena;

    if (posledni.rosada) {
        if (posledni.toX == 6) {
            Figurka* vez = pozice[posledni.toY][5];
            if (vez) hash ^= table[posledni.toY][5][vez->kdoJsi()];
            pozice[posledni.toY][7] = vez;
            if (vez) vez->tah -= 1;
            pozice[posledni.toY][5] = NULL;
            if (vez) hash ^= table[posledni.toY][7][vez->kdoJsi()];
        }
        if (posledni.toX == 2) {
            Figurka* vez = pozice[posledni.toY][3];
            if (vez) hash ^= table[posledni.toY][3][vez->kdoJsi()];
            pozice[posledni.toY][0] = vez;
            if (vez) vez->tah -= 1;
            pozice[posledni.toY][3] = NULL;
            if (vez) hash ^= table[posledni.toY][0][vez->kdoJsi()];
        }
    }

    hash ^= table[posledni.fromY][posledni.fromX][pozice[posledni.fromY][posledni.fromX]->kdoJsi()];

    if (posledni.vyhozena) {
        hash ^= table[posledni.zajataY][posledni.zajataX][posledni.vyhozena->kdoJsi()];
    }

    hash ^= blackToMove;
    barvicka = (barvicka == BILAF) ? CERNAF : BILAF;
    enPassantX = posledni.predchoziEnPassantX;
    enPassantY = posledni.predchoziEnPassantY;
    hash ^= castleRights[pravaRosady()];
    int obnovenyEnPassant = indexEnPassant();
    hash ^= enPassantHash[obnovenyEnPassant];
}

void Sachovnice::klik(int kx, int ky)
{
    if (jeKonecHry()) return;
    int x = (kx - strana_ctverecku) / strana_ctverecku;
    int y = (ky - strana_ctverecku) / strana_ctverecku;

    if (x < 0 || x >= 8 || y < 0 || y >= 8) return;

    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            mozneTah[r][c] = false;

    if (!vybrano)
    {
        if (pozice[y][x] && pozice[y][x]->barva == barvicka)
        {
            vybrana[0] = y;
            vybrana[1] = x;
            vybrano = true;

            ramecekx = x;
            rameceky = y;

            Figurka* f = pozice[y][x];
            for (int r = 0; r < 8; r++)
                for (int c = 0; c < 8; c++)
                    if (f->validniTah(y, x, r, c, this))
                    {
                        if(f->validniTahSach(y,x,r,c,this))
                            mozneTah[r][c]=true;
                    }
        }
        return;
    }

    if (vybrana[0] == y && vybrana[1] == x)
    {
        vybrano = false;
        return;
    }

    Figurka* f = pozice[vybrana[0]][vybrana[1]];
    bool tahJeValidni = f->validniTah(vybrana[0], vybrana[1], y, x, this);
    bool noSach = tahJeValidni && f->validniTahSach(vybrana[0], vybrana[1],y,x,this);

    if (tahJeValidni)
    {
        if(noSach)
        {
            pohni(vybrana[0],vybrana[1],y,x,vybranaPromoce);
        }
    }

    vybrano = false;

    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            mozneTah[r][c] = false;
}

bool Sachovnice::jeSach(int barvaKrale){
    int kx = 0, ky = 0;
    bool kralNalezen = false;
    for(int r = 0; r < 8; r++){
        for(int c = 0; c < 8; c++){
            if(pozice[r][c] != NULL)
            {
                Kral* kral = dynamic_cast<Kral*>(pozice[r][c]);
                if(kral && kral->barva == barvaKrale){
			kx = c;
			ky = r;
			kralNalezen = true;
			goto ven;
                }
            }
        }
    }
ven:
    if (!kralNalezen) return true;
    int barvaUtocnika = (barvaKrale == BILAF) ? CERNAF : BILAF;
    if(jePolickoOhrozeno(kx,ky,barvaUtocnika)) return true;

    return false;
}

bool Sachovnice::jePolickoOhrozeno(int x, int y, int barvaUtocnika)
{
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
        {
            Figurka* f = pozice[r][c];
            if (f && f->barva == barvaUtocnika && f->ohrozujePolicko(r, c, y, x, this))
                return true;
        }
    return false;
}

void Sachovnice::tahniZpetuser() {
    if (tahZpet.empty()) return;
    if (tahZpet.size() < 2) return;

    for(int i = 0; i < 2; ++i){
        tahniZpet();
    }
}
