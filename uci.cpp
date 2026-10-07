#include "uci.h"
#include "sachovnice.h"
#include "pesak.h"
#include "Vez.h"
#include "kun.h"
#include "strelec.h"
#include "kralovna.h"
#include "kral.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
std::string mala(std::string s)
{
    for (char& c : s) c = std::tolower(static_cast<unsigned char>(c));
    return s;
}

int cislo(const std::string& s, int minimum = 0, int maximum = INT_MAX)
{
    if (s.empty()) throw std::runtime_error("missing number");
    int n = 0;
    for (char c : s) {
        if (c < '0' || c > '9' || n > (maximum - (c - '0')) / 10)
            throw std::runtime_error("invalid number: " + s);
        n = n * 10 + (c - '0');
        if (n > maximum) throw std::runtime_error("number out of range: " + s);
    }
    if (n < minimum) throw std::runtime_error("number out of range: " + s);
    return n;
}

std::string zapisTahu(const Tah& t)
{
    if (t.fromX < 0) return "0000";
    std::string s;
    s += char('a' + t.fromX); s += char('8' - t.fromY);
    s += char('a' + t.toX); s += char('8' - t.toY);
    if (t.promoce) s += t.promoceTyp == 1 ? 'r' : t.promoceTyp == 2 ? 'n' : t.promoceTyp == 3 ? 'b' : 'q';
    return s;
}

Tah nactiTah(Sachovnice& s, const std::string& zapis)
{
    for (const Tah& t : s.generujTahy(s.barvicka))
        if (zapisTahu(t) == zapis) return t;
    throw std::runtime_error("illegal move: " + zapis);
}

void nactiFen(Sachovnice& s, const std::vector<std::string>& f)
{
    if (f.size() != 6) throw std::runtime_error("FEN needs six fields");
    if (f[1] != "w" && f[1] != "b") throw std::runtime_error("invalid FEN side");
    int polotahy = cislo(f[4], 0, 1000000);
    cislo(f[5], 1);
    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
        delete s.pozice[y][x]; s.pozice[y][x] = NULL;
    }
    int y = 0, x = 0, kralove[2] = {}, pesaci[2] = {}, kameny[2] = {};
    for (char c : f[0]) {
        if (c == '/') {
            if (x != 8 || ++y >= 8) throw std::runtime_error("invalid FEN rank");
            x = 0; continue;
        }
        if (c >= '1' && c <= '8') {
            x += c - '0';
            if (x > 8) throw std::runtime_error("invalid FEN width");
            continue;
        }
        if (x >= 8) throw std::runtime_error("invalid FEN width");
        int b = std::isupper(static_cast<unsigned char>(c)) ? BILAF : CERNAF;
        Figurka* figurka = NULL;
        switch (std::tolower(static_cast<unsigned char>(c))) {
            case 'p':
                if (y == 0 || y == 7) throw std::runtime_error("pawn on promotion rank");
                figurka = new Pesak(b, false); ++pesaci[b]; break;
            case 'r': figurka = new Vez(b, false); break;
            case 'n': figurka = new Kun(b, false); break;
            case 'b': figurka = new Strelec(b, false); break;
            case 'q': figurka = new Kralovna(b, false); break;
            case 'k': figurka = new Kral(b, false); ++kralove[b]; break;
            default: throw std::runtime_error("invalid FEN piece");
        }
        figurka->tah = 1;
        s.pozice[y][x++] = figurka;
        ++kameny[b];
    }
    if (y != 7 || x != 8 || kralove[0] != 1 || kralove[1] != 1 ||
        pesaci[0] > 8 || pesaci[1] > 8 || kameny[0] > 16 || kameny[1] > 16)
        throw std::runtime_error("invalid FEN board");
    unsigned prava = 0;
    if (f[2] != "-") for (char c : f[2]) {
        size_t index = std::string("KQkq").find(c);
        if (index == std::string::npos || (prava & (1u << index)))
            throw std::runtime_error("invalid castling rights");
        prava |= 1u << index;
        int b = index < 2 ? BILAF : CERNAF;
        int rada = b == BILAF ? 7 : 0, sloupec = index % 2 == 0 ? 7 : 0;
        Figurka* k = s.pozice[rada][4]; Figurka* v = s.pozice[rada][sloupec];
        if (!k || k->barva != b || k->kdoJsi() % 6 != 5 || !v || v->barva != b || v->kdoJsi() % 6 != 1)
            throw std::runtime_error("castling right without king/rook");
        k->tah = v->tah = 0;
    }
    s.barvicka = f[1] == "w" ? BILAF : CERNAF;
    s.enPassantX = s.enPassantY = -1;
    if (f[3] != "-") {
        if (f[3].size() != 2 || f[3][0] < 'a' || f[3][0] > 'h' ||
            f[3][1] != (s.barvicka == BILAF ? '6' : '3'))
            throw std::runtime_error("invalid en passant target");
        int ex = f[3][0] - 'a', ey = '8' - f[3][1];
        int smer = s.barvicka == BILAF ? 1 : -1;
        Figurka* p = s.pozice[ey + smer][ex];
        if (s.pozice[ey][ex] || s.pozice[ey - smer][ex] || !p ||
            p->barva == s.barvicka || p->kdoJsi() % 6 != 0)
            throw std::runtime_error("en passant without double pawn move");
        s.enPassantX = ex; s.enPassantY = ey;
    }
    s.polotahyBezBrani = polotahy;
    if (s.jeSach(1 - s.barvicka)) throw std::runtime_error("side that just moved is in check");
    s.genHashForWholeTable();
    s.historieHash.assign(1, s.hash);
}

class Uci {
    std::unique_ptr<Sachovnice> deska{new Sachovnice(false)};
    unsigned pracovnici;
    int hashMB = 16, rezervaMs = 30;
    bool kniha = true;
    std::thread hledani;
    std::shared_ptr<RizeniHledani> rizeni;
    std::mutex vystupMutex, stopMutex;
    std::condition_variable stopSignal;
    bool lzeOdeslat = false;

    void napis(const std::string& s) {
        std::lock_guard<std::mutex> zamek(vystupMutex);
        std::cout << s << std::endl;
    }

    void zastav() {
        if (rizeni) rizeni->stop.store(true, std::memory_order_relaxed);
        { std::lock_guard<std::mutex> zamek(stopMutex); lzeOdeslat = true; }
        stopSignal.notify_all();
        if (hledani.joinable()) hledani.join();
    }

    void nastavPozici(std::istringstream& vstup) {
        zastav();
        // Neplatny prikaz nesmi poskodit dosavadni pozici ani jeji historii.
        std::unique_ptr<Sachovnice> nova(new Sachovnice(false));
        nova->tabulka = deska->tabulka;
        nova->nastaveni = deska->nastaveni;
        nova->nastaveniHledani = deska->nastaveniHledani;
        std::memcpy(nova->table, deska->table, sizeof(nova->table));
        std::memcpy(nova->castleRights, deska->castleRights, sizeof(nova->castleRights));
        std::memcpy(nova->enPassantHash, deska->enPassantHash, sizeof(nova->enPassantHash));
        nova->blackToMove = deska->blackToMove;
        std::string slovo;
        vstup >> slovo;
        if (slovo == "fen") {
            std::vector<std::string> fen;
            for (int i = 0; i < 6; ++i) {
                if (!(vstup >> slovo)) throw std::runtime_error("incomplete FEN");
                fen.push_back(slovo);
            }
            nactiFen(*nova, fen);
        } else if (slovo == "startpos") {
            nova->genHashForWholeTable();
            nova->historieHash.assign(1, nova->hash);
        } else throw std::runtime_error("position expects startpos or fen");
        if (vstup >> slovo) {
            if (slovo != "moves") throw std::runtime_error("expected moves");
            while (vstup >> slovo) {
                if (nova->jeRemiza()) throw std::runtime_error("move after drawn game");
                Tah t = nactiTah(*nova, slovo);
                nova->pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
            }
        }
        deska = std::move(nova);
    }

    void nastavVolbu(std::istringstream& vstup) {
        std::string token, jmeno, hodnota;
        if (!(vstup >> token) || mala(token) != "name") throw std::runtime_error("setoption expects name");
        while (vstup >> token && mala(token) != "value") {
            if (!jmeno.empty()) jmeno += ' ';
            jmeno += mala(token);
        }
        if (vstup >> token) { hodnota = mala(token); if (vstup >> token) throw std::runtime_error("extra option value"); }
        if (jmeno == "threads") { unsigned n = cislo(hodnota, 1, 256); zastav(); pracovnici = n; }
        else if (jmeno == "hash") {
            int n = cislo(hodnota, 1, 1024); zastav();
            deska->tabulka.reset(new TranspozicniTabulka(n)); hashMB = n;
        } else if (jmeno == "clear hash") { zastav(); deska->tabulka->vymaz(); }
        else if (jmeno == "ownbook") {
            if (hodnota != "true" && hodnota != "false") throw std::runtime_error("OwnBook expects true/false");
            zastav(); kniha = hodnota == "true";
        } else if (jmeno == "move overhead") { int n = cislo(hodnota, 0, 5000); zastav(); rezervaMs = n; }
    }

    void spust(std::istringstream& vstup) {
        zastav();
        int hloubka = 96, cas = INT_MAX, pevnyCas = -1, zbyva[2] = {-1, -1}, pridavek[2] = {};
        int tahyDoKontroly = 30, limitUzlu = 0;
        bool nekonecno = false, omezeni = false;
        std::vector<Tah> povolene;
        std::vector<std::string> tokeny;
        std::string s;
        while (vstup >> s) tokeny.push_back(s);
        auto parametr = [](const std::string& t) {
            return t == "depth" || t == "movetime" || t == "wtime" || t == "btime" ||
                t == "winc" || t == "binc" || t == "movestogo" || t == "nodes" ||
                t == "mate" || t == "infinite" || t == "searchmoves" || t == "ponder";
        };
        for (size_t i = 0; i < tokeny.size(); ++i) {
            const std::string& t = tokeny[i];
            if (t == "infinite") { nekonecno = true; continue; }
            if (t == "ponder") throw std::runtime_error("pondering is not supported");
            if (t == "searchmoves") {
                omezeni = true;
                while (i + 1 < tokeny.size() && !parametr(tokeny[i + 1]))
                    povolene.push_back(nactiTah(*deska, tokeny[++i]));
                if (povolene.empty()) throw std::runtime_error("searchmoves needs legal moves");
                continue;
            }
            if (!parametr(t)) continue;
            if (i + 1 == tokeny.size()) throw std::runtime_error("missing go value");
            int n = cislo(tokeny[++i]);
            if (t == "depth") { if (!n || n > 96) throw std::runtime_error("depth must be 1..96"); hloubka = n; }
            else if (t == "mate") { if (!n || n > 48) throw std::runtime_error("mate must be 1..48"); hloubka = 2 * n; }
            else if (t == "movetime") pevnyCas = n;
            else if (t == "wtime") zbyva[BILAF] = n;
            else if (t == "btime") zbyva[CERNAF] = n;
            else if (t == "winc") pridavek[BILAF] = n;
            else if (t == "binc") pridavek[CERNAF] = n;
            else if (t == "nodes") { if (!n) throw std::runtime_error("nodes must be positive"); limitUzlu = n; }
            else if (t == "movestogo") { if (!n) throw std::runtime_error("movestogo must be positive"); tahyDoKontroly = n; }
        }
        if (!nekonecno) {
            if (pevnyCas >= 0) cas = pevnyCas;
            else if (zbyva[deska->barvicka] >= 0) {
                long long dostupne = std::max(0, zbyva[deska->barvicka] - rezervaMs);
                long long rozpocet = dostupne / tahyDoKontroly + 3LL * pridavek[deska->barvicka] / 4;
                cas = int(std::min(dostupne, std::max(1LL, rozpocet)));
            }
        }
        rizeni.reset(new RizeniHledani());
        rizeni->limitUzlu = limitUzlu;
        std::shared_ptr<Sachovnice> kopie(new Sachovnice(*deska, true));
        kopie->rizeniHledani = rizeni;
        { std::lock_guard<std::mutex> zamek(stopMutex); lzeOdeslat = false; }
        unsigned vlakna = pracovnici; bool pouzijKnihu = kniha;
        hledani = std::thread([this, kopie, cas, hloubka, vlakna, pouzijKnihu, nekonecno, omezeni, povolene]() {
            Tah t = {}; t.fromX = -1;
            try {
                t = kopie->najdiTahRobota(cas, hloubka, vlakna, pouzijKnihu, omezeni ? &povolene : NULL);
                if (nekonecno) {
                    std::unique_lock<std::mutex> zamek(stopMutex);
                    stopSignal.wait(zamek, [&]() { return lzeOdeslat; });
                }
                const StatistikyHledani& v = kopie->statistiky;
                std::ostringstream info;
                info << "info depth " << v.dokoncenaHloubka << " nodes " << v.pocetPozic
                     << " time " << static_cast<long long>(v.casMs) << " nps "
                     << static_cast<Uint64>(v.casMs > 0 ? v.pocetPozic * 1000.0 / v.casMs : 0);
                if (v.dokoncenaHloubka) {
                    if (std::abs(t.hodnota) >= 90000)
                        info << " score mate " << (t.hodnota < 0 ? -1 : 1) * ((99999 - std::abs(t.hodnota) + 1) / 2);
                    else info << " score cp " << t.hodnota;
                }
                if (t.fromX >= 0) info << " pv " << zapisTahu(t);
                napis(info.str());
                napis("info string workers " + std::to_string(v.pocetPracovniku) +
                      " book candidates " + std::to_string(v.kandidatiKnihy));
            } catch (const std::exception& e) { napis(std::string("info string search error: ") + e.what()); }
            napis("bestmove " + zapisTahu(t));
        });
    }

public:
    explicit Uci(unsigned n) : pracovnici(n) {
        if (!pracovnici) { unsigned hw = std::thread::hardware_concurrency(); pracovnici = hw > 1 ? hw - 1 : 1; }
        pracovnici = std::min(256u, pracovnici);
    }
    ~Uci() { zastav(); }
    void smycka() {
        std::string radek;
        while (std::getline(std::cin, radek)) {
            std::istringstream vstup(radek);
            std::string prikaz;
            if (!(vstup >> prikaz)) continue;
            try {
                if (prikaz == "uci") {
                    napis("id name Michal Chess");
                    napis("id author Michal");
                    napis("option name Threads type spin default " + std::to_string(pracovnici) + " min 1 max 256");
                    napis("option name Hash type spin default " + std::to_string(hashMB) + " min 1 max 1024");
                    napis("option name Clear Hash type button");
                    napis("option name OwnBook type check default true");
                    napis("option name Move Overhead type spin default 30 min 0 max 5000");
                    napis("uciok");
                } else if (prikaz == "isready") napis("readyok");
                else if (prikaz == "setoption") nastavVolbu(vstup);
                else if (prikaz == "position") nastavPozici(vstup);
                else if (prikaz == "go") spust(vstup);
                else if (prikaz == "stop") zastav();
                else if (prikaz == "ucinewgame") { zastav(); deska->reset(); }
                else if (prikaz == "quit") { zastav(); break; }
            } catch (const std::exception& e) { napis(std::string("info string error: ") + e.what()); }
        }
    }
};
}

int spustUci(unsigned pracovnici)
{
    try { Uci uci(pracovnici); uci.smycka(); return 0; }
    catch (const std::exception& e) { std::cerr << "UCI: " << e.what() << std::endl; return 1; }
}
