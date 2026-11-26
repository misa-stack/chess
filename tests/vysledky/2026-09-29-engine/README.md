# Plny Lichess import a vlastni hledani, 2026-09-29

Referencni data: [lichess-org/chess-openings](https://github.com/lichess-org/chess-openings/tree/c67912be581f0793dbaa776be5ccf111e01f88d9),
3815 linii, 500 ECO kodu, CC0. Kontrolni soucty zdroju a presne pocty
indexu jsou v `data/lichess-openings/manifest.json`.

Studovany engine: [stockfish-nnue.wasm search.cpp](https://github.com/lichess-org/stockfish-nnue.wasm/blob/5bfd5b7316ac889e04e7d5d60d5c182c2f4d9d27/src/search.cpp).
Vlastni C++ implementace pridava aspiration windows, zapornou historii
a meze vzdalenosti matu. Nevola Stockfish a nepouziva jeho NNUE.
Vlastni hodnotici funkce je mezi referenci a kandidatem totozna.

## Kontroly

- `make test-release`: 324328 kontrol, vcetne perft start 197281 a Kiwipete 97862.
- `make test-openings`: vsech 3815 linii / 36997 polotahu legalne prehranych
  vlastnim enginem; FEN odpovidaji nezavislemu python-chess. Overene
  kandidaty v 5485 primych pozicich, zameny poradi, prava a odmitnuti
  knihovniho `g4??` ve Fool's Mate.
- `make test-engine`: stejna plna skore i nezavisle overene vybrane tahy
  na sesti pozicich, jeden a tri pracovnici; polomer 1 cp vynuti
  fail-low i fail-high. Timeout nepouzije nedokonceny pokus.
- `make openings-check PYTHON=/tmp/chess-data-venv/bin/python`: generovane
  indexy a manifest presne odpovidaji zdrojum; `chess==1.11.2`.
- `tactics.csv` / `tactics-summary.txt`: kandidat i reference resi 24/24
  pozic pri pevne hloubce 4 a pri limitu 250 ms; zadny rozdil pevneho
  skore, zadna regrese nebo nedokoncena pevna hloubka.

## Benchmark

Release `-O2`, jeden pracovnik, hloubka 4, limit 30000 ms, prazdna TT,
pevny seed, vypnuta kniha. Reference ma PVS a rychlou quiescence,
ale vypnutou aspiraci, zapornou historii a meze matu. Kandidat tyto
tri zmeny zapina; SEE zustava u obou vypnute. Vsechny behy dokoncily
hloubku 4 se shodnym skore a tahem. Tri opakovani se stridala mezi
referenci a kandidatem (poradi R/N, N/R, R/N); tabulka uvadi median ms.

| Pozice | Reference uzly | Nove uzly | Reference ms | Nove ms | Tah |
| --- | ---: | ---: | ---: | ---: | --- |
| Zahajeni | 2163 | 2092 | 71.924 | 54.383 | g1f3 |
| Stredni hra | 46825 | 36318 | 1524.469 | 954.305 | b1c3 |
| Koncovka | 672 | 655 | 4.151 | 3.749 | d5d6 |

Stredni hra potrebovala o 22.4 % mene uzlu. Casy zaviseji na zatizeni
stroje a kratke behy kolisaji; nejde o zmerene Elo ani zaruku obecneho
zrychleni ve vsech pozicich. Ladeni polomeru vynechava nestabilni
melke hloubky: vychozi aspirace zacina az ve hloubce 4 s 80 cp.

Reprodukce jednotlivych sad:

```sh
make -j4 build/release/benchmark build/release/taktika
./build/release/benchmark 4 30000 1 3 reference
./build/release/benchmark 4 30000 1 3 nove
./build/release/taktika tests/taktika.txt engine
make test-release test-openings test-engine
```

## Pamet a sestaveni

Proslo `make test` s `-O1 -fsanitize=address,undefined
-fno-omit-frame-pointer`, vcetne kontroly uniku pameti a vsech 324328
regresnich kontrol. Prvni beh v sandboxu zastavil LeakSanitizer kvuli
ptrace; stejny prikaz mimo sandbox dokoncil kontrolu s kodem 0.
Vystup je v `sanitizers.txt`. Prikaz:

```sh
make test CFLAGS="-g -O1 -std=c++11 -pthread -fsanitize=address,undefined -fno-omit-frame-pointer"
```

`make all release` sestavil `program` i `program-release`.
`source-sha256.json` zachycuje presne zdroje implementace a testu.

<!-- README mascot -->
<p align="center">
  <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">
    <img src="https://upload.wikimedia.org/wikipedia/commons/thumb/a/a1/Cute-girl.svg/500px-Cute-girl.svg.png" alt="Anime girl with a tablet" width="220">
  </a>
  <br>
  <sub>Art by <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">bogdan</a> · <a href="https://creativecommons.org/publicdomain/zero/1.0/">CC0</a></sub>
</p>
