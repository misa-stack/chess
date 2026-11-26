# Overeni pracovniku a UCI, 2026-10-01

Overena aktualni sestaveni `program`, `program-release` a `program-uci`:

- `make test-release`: 324328 kontrol; perft start 197281, Kiwipete 97862.
- `make test-openings`: 3815 linii, 500 ECO, 36997 polotahu, 5485 primych pozic.
- `make test-engine`: shodna uplna skore a nezavisle overene vybrane tahy,
  1/2/3/7 pracovnici, automatika a omezeni, aspirace, protitahy, timeout.
- `make test-threads`: 56000 operaci, osm pracovniku, kolize a soubezny reset.
- `make test-cli`: 60 kontrol debug/release argumentu.
- `make test-uci`: oba optimalizovane vstupni body, bez displeje a obrazku;
  handshake, volby, FEN, tahy, rosady, EP, promoce, remizy, mat/pat,
  cas/uzly, maximalni ciselne limity, searchmoves, isready/stop za behu,
  opakovany go, infinite, quit a EOF.
- `./build/release/taktika`: 24/24 referencni i nove hledani pri pevne hloubce
  i 250 ms; zadne rozdily skore, regrese ani chybne alternativy. Viz CSV.
- ThreadSanitizer (`-fsanitize=thread -O1 -g`) na testu sdilene tabulky: prosel.
- AddressSanitizer, UndefinedBehaviorSanitizer a LeakSanitizer
  (`-fsanitize=address,undefined -O1 -g -fno-omit-frame-pointer`) na celem UCI
  programu a `tests/test_uci.py`: prosly. LeakSanitizer vyzadoval spusteni
  mimo ptrace sandbox; uvnitr sandboxu hlasil chybu prostredi.
- `git diff --check`: bez chyb.

## Orientacni srovnani hledani

Prikaz pro kazdou kombinaci: `./build/release/benchmark 4 30000 N 1 REZIM`.
Tri pozice, hloubka 4, jeden vzorek, prazdna TT pro kazdou pozici.
Rezim `predchozi` ma dosavadni PVS/aspirace/historii/meze matu; `nove`
navic zapina protitahy a vynechani nepouzite evaluace v sachu.
Oba pouzivaji soucasnych 64 zamku TT. Hodnoceni na vsech pozicich souhlasilo.

| Pracovnici | Predchozi, soucet ms | Nove, soucet ms |
|---|---:|---:|
| 1 | 2684 | 2475 |
| 2 | 1777 | 1658 |
| 4 | 1793 | 2001 |
| 7 | 2154 | 2226 |

Jednotliva data jsou v `benchmark-*.csv`. Jde o kratky orientacni vzorek,
nikoli statisticky prukazne mereni vykonu nebo Elo. Zmena poradi tahu muze
zvysit i snizit pocet uzlu; v tomto vzorku jsou 1/2 pracovnici rychlejsi,
4/7 pomalejsi. Pocet vlaken nezarucuje linearni zrychleni. SDL ovladani
a pripojeni do konkretniho externiho GUI nebyly v teto kontrole rucne zkouseny.

<!-- README mascot -->
<p align="center">
  <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">
    <img src="https://upload.wikimedia.org/wikipedia/commons/thumb/a/a1/Cute-girl.svg/500px-Cute-girl.svg.png" alt="Anime girl with a tablet" width="220">
  </a>
  <br>
  <sub>Art by <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">bogdan</a> · <a href="https://creativecommons.org/publicdomain/zero/1.0/">CC0</a></sub>
</p>
