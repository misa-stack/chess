#include "sachovnice.h"
#include "figurka.h"
#include "kniha.h"
#include <map>
#include <string>
#include <sstream>
#include <stdexcept>
#include <algorithm>

const std::vector<VariantaKnihy>& variantyKnihy()
{
    // Hlavni repertoar cerneho: e4 e5 a d4 d5. Nejdrive bezpecne hlavni linie,
    // potom odbocky bileho a dalsi obrany. Zdroje a rozsah viz OTEVRENI.md.
    static const std::vector<VariantaKnihy> varianty = {
        {"Italska - klidna hlavni",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3 h7h6 b1d2 f8e8 d2f1 c8e6 f1g3 d8d7"},
        {"Italska - d3 pred c3",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 g8f6 e1g1 d7d6 c2c3 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3 h7h6 b1d2 f8e8 d2f1 c8e6 f1g3 d8d7"},
        {"Italska - rychla rosada",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3 h7h6 b1d2 f8e8 d2f1 c8e6 f1g3 d8d7"},
        {"Italska - a4",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8 a2a4 a7a5 b1d2 h7h6 f1e1 c8e6 c4e6 f7e6 d2f1 d8e8"},
        {"Italska - ctyri jezdci",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b1c3 g8f6 d2d3 d7d6 e1g1 e8g8 c1g5 h7h6 g5f6 d8f6 c3d5 f6d8 c2c3 c8e6"},
        {"Italska - centralni d4",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 c1d2 b4d2 b1d2 d7d5 e4d5 f6d5 e1g1 e8g8 f1e1 c8e6"},
        {"Italska - d4 a Nc3",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3 d4d5 c3f6 f1e1 c6e7 e1e4 d7d6"},
        {"Evansuv gambit - Laskerova obrana",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 d7d6 e1g1 a5b6 d4e5 d6e5 d1d8 c6d8 f3e5 c8e6"},
        {"Spanelska - zavrena",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 a5c6"},
        {"Spanelska - vymenna",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 f7f6 d2d4 e5d4 f3d4 c6c5 d4b3 d8d1 f1d1 c8e6 b1c3 f8d6 c1e3 g8e7"},
        {"Spanelska - d3",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d2d3 d7d6 c2c3 g7g6 e1g1 f8g7 f1e1 e8g8 b1d2 f8e8 d2f1 b7b5 a4b3 c8e6"},
        {"Spanelska - odlozene d3",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d2d3 d7d6 c2c3 e8g8 f1e1 b7b5 a4b3 c6a5 b3c2 c7c5 b1d2 a5c6"},
        {"Spanelska - Bc4 po a6",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c4 g8f6 d2d3 f8c5 e1g1 d7d6 c2c3 e8g8 f1e1 c5a7 c4b3 h7h6 b1d2 f8e8"},
        {"Skotska - klasicka",
         "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 f1c4 e8g8 e1g1 c5b6 d4c2 d7d6 b1d2 c8e6"},
        {"Skotska - vymena jezdcu",
         "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 d4c6 d8f6 d1f3 b7c6 b1c3 g8e7 f1c4 e8g8 e1g1 d7d6 c1e3 f6f3 g2f3 c5e3"},
        {"Skotsky gambit",
         "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f6e4 f1e1 d7d5 c4d5 d8d5 b1c3 d5a5 c3e4 c8e6 c1d2 a5d5 d2g5 f8e7"},
        {"Ctyri jezdci - spanelska",
         "e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 b4c3 b2c3 d8e7 f1e1 c6d8 d3d4 c8g4"},
        {"Ctyri jezdci - skotska",
         "e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4 f3d4 f8b4 d4c6 b7c6 f1d3 d7d5 e4d5 c6d5 e1g1 e8g8 c1g5 c7c6"},
        {"Tri jezdci - Bc4",
         "e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1c4 f8c5 d2d3 d7d6 e1g1 e8g8 c1g5 h7h6 g5f6 d8f6 c3d5 f6d8 c2c3 c8e6"},
        {"Videnska - klidna",
         "e2e4 e7e5 b1c3 g8f6 f1c4 f8c5 d2d3 d7d6 g1f3 b8c6 e1g1 e8g8 c1g5 h7h6 g5f6 d8f6 c3d5 f6d8 c2c3 c8e6"},
        {"Videnska - gambit",
         "e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 g1f3 f8e7 d2d4 e8g8 f1d3 f7f5 e5f6 e4f6 e1g1 b8c6 c3e2 c8g4"},
        {"Videnska - g3",
         "e2e4 e7e5 b1c3 g8f6 g2g3 d7d5 e4d5 f6d5 f1g2 d5c3 b2c3 f8d6 g1f3 e8g8 e1g1 b8c6 d2d3 f8e8 f1e1 h7h6"},
        {"Strelcova hra",
         "e2e4 e7e5 f1c4 g8f6 d2d3 b8c6 g1f3 f8c5 e1g1 d7d6 c2c3 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3 h7h6 b1d2 f8e8"},
        {"Strelcova hra - Nc3",
         "e2e4 e7e5 f1c4 g8f6 b1c3 b8c6 d2d3 f8c5 g1f3 d7d6 e1g1 e8g8 c1g5 h7h6 g5f6 d8f6 c3d5 f6d8"},
        {"Kralovsky gambit - odmitnuty",
         "e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 b1c3 g8f6 f1c4 b8c6 d2d3 e8g8 c3a4 c5b6 a4b6 a7b6 e1g1 c8e6"},
        {"Kralovsky gambit - c3",
         "e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 c2c3 g8f6 d2d4 e5d4 c3d4 c5b6 b1c3 e8g8 f1d3 b8c6 c1e3 c8g4 e1g1 f8e8"},
        {"Centralni hra",
         "e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3 g8f6 b1c3 f8b4 c1d2 e8g8 e1c1 f8e8 f1c4 d7d6 g1f3 c8e6"},
        {"Dansky gambit - navraceni materialu",
         "e2e4 e7e5 d2d4 e5d4 c2c3 d7d5 e4d5 d8d5 c3d4 b8c6 g1f3 c8g4 f1e2 e8c8 b1c3 f8b4 c1e3 g8f6"},
        {"Predcasna dama - obrana matu",
         "e2e4 e7e5 d1h5 b8c6 f1c4 g7g6 h5f3 g8f6 g1e2 f8g7 d2d3 e8g8 b1c3 d7d6 c1g5 h7h6 g5f6 d8f6"},
        {"Predcasna dama - Qf3",
         "e2e4 e7e5 d1f3 b8c6 f1c4 g8f6 g1e2 f8c5 d2d3 d7d6 e1g1 e8g8 b1c3 c8e6 c1e3 c5e3 f2e3 d8e7"},
        {"Damin gambit - ortodoxni",
         "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5 d4e5 d7e5 f3e5 e7e5"},
        {"Damin gambit - Nf3 drive",
         "d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5"},
        {"Damin gambit - vymenna",
         "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c4d5 e6d5 c1g5 f8e7 e2e3 e8g8 f1d3 b8d7 d1c2 f8e8 g1e2 d7f8 e1g1 c7c6 f2f3 c8e6"},
        {"Damin gambit - Bf4",
         "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1f4 f8e7 e2e3 e8g8 g1f3 c7c5 d4c5 e7c5 a2a3 b8c6 d1c2 f8e8 a1d1 e6e5"},
        {"Damin gambit - e3",
         "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 e2e3 f8e7 g1f3 e8g8 f1d3 c7c5 e1g1 b8c6 a2a3 d5c4 d3c4 c5d4 e3d4 b7b6"},
        {"Londyn - Bf4 drive",
         "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 g1f3 b8c6 c2c3 e7e6 b1d2 f8d6 f4d6 d8d6 f1d3 e8g8 e1g1 b7b6 d1e2 c8b7"},
        {"Londyn - Nf3 drive",
         "d2d4 d7d5 g1f3 g8f6 c1f4 c7c5 e2e3 b8c6 c2c3 e7e6 b1d2 f8d6 f4d6 d8d6 f1d3 e8g8 e1g1 b7b6 d1e2 c8b7"},
        {"Londyn - h3",
         "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 c2c3 b8c6 g1f3 e7e6 h2h3 f8d6 f4d6 d8d6 b1d2 e8g8 f1d3 b7b6 e1g1 c8b7"},
        {"Londyn - Jobava",
         "d2d4 d7d5 b1c3 g8f6 c1f4 a7a6 e2e3 e7e6 g1f3 c7c5 f1e2 b8c6 e1g1 f8e7 d4c5 e7c5 f3e5 e8g8"},
        {"Colle - c3",
         "d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 f1d3 c7c5 c2c3 b8c6 b1d2 f8d6 e1g1 e8g8 d4c5 d6c5 e3e4 d8c7 d1e2 c5d6"},
        {"Colle - Zukertort",
         "d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 b2b3 c7c5 c1b2 b8c6 f1d3 f8d6 e1g1 e8g8 b1d2 b7b6 f3e5 c8b7 f2f4 c6e7"},
        {"Torreho utok",
         "d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 b1d2 b8c6 c2c3 f8e7 f1d3 e8g8 e1g1 b7b6 d1e2 c8b7 a1d1 a8c8"},
        {"Veresov",
         "d2d4 d7d5 b1c3 g8f6 c1g5 b8d7 g1f3 e7e6 e2e4 d5e4 c3e4 f8e7 e4f6 d7f6 f1d3 e8g8 e1g1 b7b6"},
        {"Blackmar-Diemer - odmitnuty",
         "d2d4 d7d5 e2e4 e7e6 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 g1f3 b8c6 c1e3 f8e7 d1d2 e8g8 e1c1 a7a6"},
        {"Anglicka - ctyri jezdci",
         "c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 d7d5 c4d5 f6d5 f1g2 d5b6 e1g1 f8e7 d2d3 e8g8 c1e3 c8e6 a1c1 f7f5"},
        {"Anglicka - Botvinnik",
         "c2c4 e7e5 b1c3 g8f6 g2g3 d7d5 c4d5 f6d5 f1g2 d5b6 g1f3 b8c6 e1g1 f8e7 d2d3 e8g8 c1e3 c8e6 a1c1 f7f5"},
        {"Anglicka - g3 drive",
         "c2c4 e7e5 g2g3 g8f6 f1g2 d7d5 c4d5 f6d5 b1c3 d5b6 g1f3 b8c6 e1g1 f8e7 d2d3 e8g8 c1e3 c8e6"},
        {"Reti - damin gambit",
         "g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 e1g1 d5c3 c1c3"},
        {"Reti - g3",
         "g1f3 d7d5 g2g3 g8f6 f1g2 e7e6 e1g1 f8e7 d2d3 e8g8 b1d2 c7c5 e2e4 b8c6 f1e1 b7b5 e4e5 f6d7"},
        {"Reti - c4",
         "g1f3 d7d5 c2c4 e7e6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 d2d4 d5c4 d1c2 a7a6 c2c4 b7b5 c4c2 c8b7"},
        {"Larsen - b3",
         "b2b3 e7e5 c1b2 b8c6 e2e3 g8f6 f1b5 f8d6 g1f3 d8e7 d2d4 e5d4 f3d4 c6d4 d1d4 e8g8 e1g1 c7c6"},
        {"Bird - f4",
         "f2f4 d7d5 g1f3 g8f6 e2e3 g7g6 b2b3 f8g7 c1b2 e8g8 f1e2 c7c5 e1g1 b8c6 f3e5 d8c7 e5c6 c7c6"},
        {"Fianchetto - g3",
         "g2g3 d7d5 f1g2 g8f6 g1f3 e7e6 e1g1 f8e7 d2d3 e8g8 b1d2 c7c5 e2e4 b8c6 f1e1 b7b5 e4e5 f6d7"},
        {"Sokolskeho - b4",
         "b2b4 e7e5 c1b2 f8b4 b2e5 g8f6 g1f3 e8g8 e2e3 d7d5 f1e2 b4d6 e5d6 d8d6 e1g1 c7c5 d2d4 b8c6"},
        {"Sicilska - Najdorf Be2",
         "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e5 d4b3 f8e7 e1g1 e8g8 c1e3 c8e6 f2f4 e5f4 e3f4 b8c6 g1h1 c6e5"},
        {"Sicilska - anglicky utok",
         "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 c8e6 f2f3 f8e7 d1d2 e8g8 e1c1 b8d7 g2g4 b7b5 g4g5 b5b4"},
        {"Sicilska - Bg5",
         "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7 d1f3 d8c7 e1c1 b8d7 g2g4 b7b5 g5f6 d7f6 g4g5 f6d7"},
        {"Sicilska - Alapin",
         "e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 g8f6 g1f3 e7e6 f1e2 b8c6 e1g1 f8e7 c1e3 c5d4 c3d4 e8g8 b1c3 d5d6"},
        {"Sicilska - zavrena",
         "e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 c1e3 e7e5 d1d2 g8e7 g1e2 e8g8 e1g1 c8e6 f2f4 d8d7"},
        {"Sicilska - moskevska",
         "e2e4 c7c5 g1f3 d7d6 f1b5 c8d7 b5d7 d8d7 e1g1 g8f6 f1e1 b8c6 c2c3 g7g6 d2d4 c5d4 c3d4 f8g7 b1c3 e8g8"},
        {"Francouzska - klasicka",
         "e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 f2f4 e8g8 g1f3 c7c5 d1d2 b8c6 e1c1 a7a6"},
        {"Francouzska - postupova",
         "e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 a2a3 c5c4 b1d2 c6a5 f1e2 c8d7 e1g1 g8e7 f1e1 e7g6"},
        {"Francouzska - vymenna",
         "e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 g1f3 g8f6 f1d3 f8d6 e1g1 e8g8 c1g5 c7c6 b1d2 c8g4 c2c3 b8d7 d1c2 d8c7"},
        {"Francouzska - Tarrasch",
         "e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 e6d5 g1f3 b8c6 f1b5 f8d6 d4c5 d6c5 e1g1 g8e7 d2b3 c5d6 f1e1 e8g8"},
        {"Caro-Kann - klasicka",
         "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7 h4h5 g6h7 f1d3 h7d3 d1d3 e7e6 c1d2 g8f6 e1c1 f8e7"},
        {"Caro-Kann - postupova",
         "e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g1f3 e7e6 f1e2 c6c5 e1g1 b8c6 c1e3 c5d4 f3d4 c6d4 e3d4 g8e7 c2c3 e7c6"},
        {"Caro-Kann - Panov",
         "e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 e7e6 g1f3 f8b4 c4d5 f6d5 c1d2 b8c6 f1d3 e8g8 e1g1 b4e7"},
        {"Caro-Kann - vymenna",
         "e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 f1d3 b8c6 c2c3 g8f6 c1f4 c8g4 d1b3 d8d7 b1d2 e7e6 g1f3 f8d6 f4d6 d7d6"},
        {"Ruska - klasicka",
         "e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6 e1g1 e8g8 c2c4 c7c6 b1c3 e4c3 b2c3 d5c4 d3c4 b8d7"},
        {"Ruska - moderni",
         "e2e4 e7e5 g1f3 g8f6 d2d4 f6e4 f1d3 d7d5 f3e5 f8d6 e1g1 e8g8 c2c4 d6e5 d4e5 e4c5 c4d5 c5d3 d1d3 b8c6"},
        {"Nimcovicka - Rubinstein",
         "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5 f1d3 c7c5 e1g1 b8c6 a2a3 b4c3 b2c3 d5c4 d3c4 d8c7 c1b2 e6e5"},
        {"Nimcovicka - Qc2",
         "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 e8g8 a2a3 b4c3 c2c3 d7d5 g1f3 d5c4 c3c4 b7b6 c1g5 c8a6 c4c2 b8d7"},
        {"Kralovska indicka - klasicka",
         "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1 f6d7 f2f3 f7f5 c1e3 f5f4 e3f2 g6g5 e1d3 e7g6"},
        {"Kralovska indicka - Saemisch",
         "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 c7c5 g1e2 b8c6 d1d2 d8a5 d4d5 c6e5 e2g3 e7e6"},
        {"Slovanska - hlavni",
         "d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6 f1c4 f8b4 e1g1 e8g8 d1e2 b8d7 e3e4 f5g6"},
        {"Slovanska - vymenna",
         "d2d4 d7d5 c2c4 c7c6 c4d5 c6d5 b1c3 g8f6 g1f3 b8c6 c1f4 c8f5 e2e3 e7e6 f1d3 f5d3 d1d3 f8d6 f4d6 d8d6"},
        {"Prijaty damin gambit",
         "d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5 c4b3 c8b7 f1d1 b8d7 b1c3 f8d6"},
        {"Italska - h3 drive",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 g8f6 h2h3 d7d6 e1g1 e8g8 c2c3 a7a6 c4b3 c5a7 f1e1 h7h6 b1d2 f8e8"},
        {"Italska - c3 a rosada",
         "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 e1g1 d7d6 d2d3 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3 h7h6 b1d2 f8e8"},
        {"Londyn - Bd3 drive",
         "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 f1d3 b8c6 c2c3 e7e6 g1f3 f8d6 f4d6 d8d6 b1d2 e8g8 e1g1 b7b6 d1e2 c8b7"},
        {"Klidne d3 proti e5",
         "e2e4 e7e5 g1f3 b8c6 d2d3 g8f6 g2g3 d7d5 e4d5 f6d5 f1g2 f8e7 e1g1 e8g8 f1e1 f7f6 b1d2 c8e6"},
        {"Van Geet - Nc3",
         "b1c3 d7d5 e2e4 d5d4 c3e2 e7e5 e2g3 g8f6 g1f3 b8c6 f1c4 f8d6 d2d3 e8g8 e1g1 h7h6 c1d2 f8e8"},
        {"Van Kruijs - e3",
         "e2e3 d7d5 d2d4 g8f6 g1f3 e7e6 f1d3 c7c5 c2c3 b8c6 b1d2 f8d6 e1g1 e8g8 d4c5 d6c5 e3e4 d8c7"},
        {"Mieses - d3",
         "d2d3 d7d5 g1f3 g8f6 g2g3 e7e6 f1g2 f8e7 e1g1 e8g8 b1d2 c7c5 e2e4 b8c6 f1e1 b7b5 e4e5 f6d7"},
        {"Spanelska - Marshall Spassky (Lichess C89)",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6 d2d4 e7d6 e5e1 d8h4 g2g3 h4h3 c1e3 c8g4 d1d3 a8e8 b1d2 e8e6 a2a4 h3h5"},
        {"Spanelska - Chigorin jugoslavska (Lichess C97)",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 c8d7 d2f1 f8e8 f1e3 g7g6"},
        {"Spanelska - Breyer (Lichess C95)",
         "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d4 b8d7 b1d2 c8b7 b3c2 c7c5"},
        {"Damin gambit - Lasker (Lichess D56)",
         "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 h7h6 g5h4 f6e4 h4e7 d8e7 d1c2 e4f6 f1d3 d5c4 d3c4 c7c5 e1g1 b8c6 f1d1 c8d7"},
        {"Dva jezdci - Polerio (Lichess C59)",
         "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2 h7h6 g5f3 e5e4 f3e5 d8c7"},
        // Rozsireni podle prvniho tahu bileho; repertoar 1.e4 zustava stejny.
        {"d4 - katalanska vystavba",
         "d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 g2g3 f8e7 f1g2 e8g8 e1g1 d5c4 d1c2 a7a6 c2c4 b7b5 c4c2 c8b7"},
        {"d4 - Stonewall",
         "d2d4 d7d5 e2e3 g8f6 f1d3 c7c5 f2f4 b8c6 g1f3 c8g4 c2c3 e7e6 e1g1 f8d6 b1d2 e8g8 d1e1 a8c8"},
        {"c4 - Nf3 pred Nc3",
         "c2c4 e7e5 g1f3 b8c6 b1c3 g8f6 g2g3 d7d5 c4d5 f6d5 f1g2 d5b6 e1g1 f8e7 d2d3 e8g8 c1e3 c8e6"},
        {"c4 - e3",
         "c2c4 e7e5 e2e3 g8f6 b1c3 d7d5 c4d5 f6d5 g1f3 b8c6 f1b5 d5c3 b2c3 f8d6 d2d4 e5d4 c3d4 e8g8 e1g1 c8g4"},
        {"Nf3 - b3",
         "g1f3 d7d5 b2b3 g8f6 c1b2 e7e6 e2e3 f8d6 d2d4 e8g8 f1d3 c7c5 e1g1 b8c6 b1d2 b7b6 f3e5 c8b7"},
        {"b3 - Nf3 drive",
         "b2b3 e7e5 c1b2 b8c6 g1f3 e5e4 f3d4 g8f6 d4c6 d7c6 e2e3 c8f5 f1e2 f8d6 e1g1 e8g8 d2d3 d8e7"},
        {"f4 - Nc3",
         "f2f4 d7d5 b1c3 g8f6 g1f3 g7g6 e2e3 f8g7 f1e2 e8g8 e1g1 c7c5 d2d3 b8c6 e3e4 d5d4 c3b1 d8c7"},
        {"c3 - prechod do damina pesaka",
         "c2c3 d7d5 d2d4 g8f6 g1f3 c7c5 e2e3 b8c6 f1d3 e7e6 e1g1 f8d6 b1d2 e8g8 d4c5 d6c5 e3e4 d8c7"},
        {"a3 - centralni protihra",
         "a2a3 d7d5 d2d4 g8f6 g1f3 c7c5 e2e3 b8c6 f1d3 e7e6 e1g1 f8d6 b1d2 e8g8 c2c3 b7b6 d4c5 b6c5"},
        {"a4 - centralni protihra",
         "a2a4 d7d5 d2d4 g8f6 g1f3 c7c5 e2e3 b8c6 f1e2 c8f5 e1g1 e7e6 c2c4 d5c4 e2c4 f8d6 b1c3 e8g8"},
        {"h3 - centralni protihra",
         "h2h3 d7d5 d2d4 g8f6 g1f3 c7c5 e2e3 b8c6 f1d3 e7e6 e1g1 f8d6 b1d2 e8g8 c2c3 b7b6 d4c5 b6c5"},
        {"h4 - centralni protihra",
         "h2h4 d7d5 d2d4 g8f6 g1f3 c7c5 e2e3 b8c6 f1e2 c8f5 e1g1 e7e6 c2c4 d5c4 e2c4 f8d6 b1c3 e8g8"},
        {"g4 - tlak na kridlo",
         "g2g4 d7d5 f1g2 c8g4 c2c4 c7c6 c4d5 c6d5 d1b3 g8f6 b1c3 e7e6 d2d3 b8c6 g1f3 f8d6 e1g1 e8g8"},
        {"f3 - obsazeni stredu",
         "f2f3 d7d5 e2e4 e7e5 e4d5 g8f6 b1c3 f6d5 f1c4 d5b6 c4b3 b8c6 d2d3 f8e7 g1e2 e8g8 e1g1 c8f5"},
        {"Na3 - obsazeni stredu",
         "b1a3 d7d5 g1f3 g8f6 e2e3 c7c5 d2d4 b8c6 f1e2 c8f5 e1g1 e7e6 c2c4 d5c4 a3c4 f8e7 b2b3 e8g8"},
        {"Nh3 - obsazeni stredu",
         "g1h3 d7d5 g2g3 e7e5 f1g2 g8f6 e1g1 b8c6 d2d3 f8e7 b1c3 e8g8 e2e4 d5d4 c3e2 c8e6 f2f4 d8d7"},
    };
    return varianty;
}

std::string klicOteviraciKnihy(const Sachovnice& s)
{
    std::string klic;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++)
        klic += s.pozice[y][x] ? char('a' + s.pozice[y][x]->kdoJsi()) : '.';
    klic += char('a' + s.barvicka);
    klic += char('a' + s.pravaRosady());
    // Prazdny EP cil po dvojkroku nerozlisuje tahova poradi, pokud jej
    // zadny pesak nemuze brat. Pri sousednim pesaku pravo zachovame
    // konzervativne i ve vazbe, bez docasne mutace desky v const lookupu.
    bool moznyEP = false;
    if (s.enPassantX >= 0 && s.enPassantX < 8 && s.enPassantY >= 0 && s.enPassantY < 8) {
        int rada = s.enPassantY + (s.barvicka == BILAF ? 1 : -1);
        if (rada >= 0 && rada < 8)
            for (int x : {s.enPassantX - 1, s.enPassantX + 1}) {
                if (x < 0 || x >= 8) continue;
                const Figurka* f = s.pozice[rada][x];
                if (f && f->barva == s.barvicka && f->kdoJsi() % 6 == 0) moznyEP = true;
            }
    }
    klic += char('a' + (moznyEP ? s.enPassantX + 1 : 0));
    klic += char('a' + (moznyEP ? s.enPassantY + 1 : 0));
    return klic;
}

namespace {
// V knize nesmeji zustat ukazatele na figurky pomocne sachovnice.
Tah souradnice(const Tah& t)
{
    Tah vysledek = {};
    vysledek.fromX = t.fromX; vysledek.fromY = t.fromY;
    vysledek.toX = t.toX; vysledek.toY = t.toY;
    vysledek.promoce = t.promoce; vysledek.promoceTyp = t.promoceTyp;
    return vysledek;
}

bool najdiTah(Sachovnice& s, const std::string& zapis, Tah& tah)
{
    if (zapis.size() != 4 && zapis.size() != 5) return false;
    for (const Tah& t : s.generujTahy(s.barvicka)) {
        if (t.fromX != zapis[0] - 'a' || t.fromY != '8' - zapis[1] ||
            t.toX != zapis[2] - 'a' || t.toY != '8' - zapis[3]) continue;
        if (t.promoce) {
            char typ = t.promoceTyp == 1 ? 'r' : t.promoceTyp == 2 ? 'n' : t.promoceTyp == 3 ? 'b' : 'q';
            if (zapis.size() != 5 || zapis[4] != typ) continue;
        } else if (zapis.size() != 4) continue;
        tah = t;
        return true;
    }
    return false;
}

void proved(Sachovnice& s, const Tah& t)
{
    s.pohni(t.fromY, t.fromX, t.toY, t.toX, t.promoceTyp);
}
}

bool Sachovnice::tahZOteviraciKnihy(Tah& tah) const
{
    static const std::map<std::string, Tah> kniha = []() {
        std::map<std::string, Tah> vysledek;
        Sachovnice s(false);
        s.tabulka.reset(new TranspozicniTabulka(1));
        struct Linie {
            std::vector<std::string> zapisy, klice;
            std::vector<Tah> tahy;
        };
        std::vector<Linie> linie;
        // Vsechny rucni varianty maji prednost pred generovanymi prechody.
        for (const VariantaKnihy& varianta : variantyKnihy()) {
            s.reset();
            Linie radek;
            std::istringstream vstup(varianta.tahy);
            std::string zapis;
            while (vstup >> zapis) {
                Tah t;
                if (!najdiTah(s, zapis, t))
                    throw std::logic_error(std::string("Nelegalni tah v knize: ") + varianta.jmeno + " " + zapis);
                radek.zapisy.push_back(zapis);
                radek.klice.push_back(klicOteviraciKnihy(s));
                radek.tahy.push_back(souradnice(t));
                vysledek.emplace(radek.klice.back(), souradnice(t));
                proved(s, t);
            }
            radek.klice.push_back(klicOteviraciKnihy(s));
            linie.push_back(radek);
        }
        for (const Linie& radek : linie) {
            s.reset();
            for (size_t i = 0; i < radek.tahy.size(); ++i) {
                // Dva sousedni tahy stejne strany lze prohodit jen pokud
                // cely usek zustane legalni, klidny a vrati se do teze pozice.
                // Prvni tah obou stran vymezuje repertoar a neprohazuje se.
                if (i >= 2 && i + 3 < radek.tahy.size()) {
                    std::vector<std::pair<std::string, Tah>> prechod;
                    bool platny = true;
                    for (size_t index : {i + 2, i + 1, i, i + 3}) {
                        Tah t;
                        if (s.jeSach(s.barvicka) || !najdiTah(s, radek.zapisy[index], t) ||
                            t.vyhozena || t.enPassant || t.promoce || t.davaSach) {
                            platny = false;
                            break;
                        }
                        prechod.emplace_back(klicOteviraciKnihy(s), souradnice(t));
                        proved(s, t);
                        if (s.jeSach(s.barvicka)) { platny = false; break; }
                    }
                    if (platny && klicOteviraciKnihy(s) == radek.klice[i + 4])
                        for (const auto& zaznam : prechod) vysledek.emplace(zaznam);
                    for (size_t n = 0; n < prechod.size(); ++n) s.tahniZpet();
                }
                proved(s, radek.tahy[i]);
            }
        }
        return vysledek;
    }();
    auto nalezen = kniha.find(klicOteviraciKnihy(*this));
    if (nalezen == kniha.end()) return false;
    tah = nalezen->second;
    return true;
}

std::vector<Tah> Sachovnice::tahyZOteviraciKnihy() const
{
    std::vector<Tah> vysledek = tahyLichess(*this);
    Tah hlavni;
    if (tahZOteviraciKnihy(hlavni)) {
        vysledek.erase(std::remove_if(vysledek.begin(), vysledek.end(), [&](const Tah& t) {
            return t.fromX == hlavni.fromX && t.fromY == hlavni.fromY &&
                t.toX == hlavni.toX && t.toY == hlavni.toY && t.promoceTyp == hlavni.promoceTyp;
        }), vysledek.end());
        vysledek.insert(vysledek.begin(), hlavni);
    }
    return vysledek;
}
