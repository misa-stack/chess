# UCI a nastaveni pracovniku

```sh
make -j4 release
./program-release --threads 4       # SDL hra
./program-uci                       # UCI pres standardni vstup/vystup
./program-release --uci --threads 4 # stejny protokol, pocatecni limit 4
```

V externim sachovem GUI zvolte protokol **UCI** a spustitelny soubor
`/home/michal/chess/program-uci` (bez argumentu). Rezim UCI neotevira SDL
okno a nepotrebuje PNG soubory ani spusteni z korene projektu. Binarni
soubor zatim stale linkuje knihovny SDL/SDL_image. Protokol byl overen
automatickym klientem; integrace v konkretnim externim GUI nebyla rucne testovana.

Vychozi pocet pracovniku SDL hry nastavuje `AI_PRACOVNICI` v `main.cpp`.
`0` znamena automaticky pocet logickych jader minus jedno, nejmene jeden.
CLI prijima `--threads auto`, `--threads 0` a hodnoty `1..256`.
`AI_CAS_MS` urcuje cas na tah, `AI_MAX_HLOUBKA` maximalni hloubku SDL hry.
Samostatny UCI program zacina automatickym poctem (nejvyse 256); v GUI
ho lze zmenit volbou `Threads`. UCI cas a hloubku urcuje prikaz `go`.

Pocet pracovniku je horni mez: engine prideli nejvyse jednoho pracovnika
na legalni korenovy tah. Napriklad `Threads=4` a jediny legalni tah
znamenaji jednoho vyhledavaciho pracovnika. Ridici/protokolove vlakno
se do tohoto cisla nepocita. Vice pracovniku nemusi byt vzdy rychlejsi.

## Volby UCI

| Volba | Rozsah / vychozi hodnota | Vyznam |
|---|---|---|
| Threads | 1..256 / automaticky vypocteny pocet | Maximum vyhledavacich pracovniku |
| Hash | 1..1024 / 16 MB | Horni rozpocet sdilene transpozicni tabulky; kapacita se zaokrouhluje dolu |
| Clear Hash | tlacitko | Vymaze transpozicni tabulku |
| OwnBook | true | Seradi kandidaty ze zabudovane knihy Lichess; tahy stale prohledava |
| Move Overhead | 0..5000 / 30 ms | Rezerva odebrana ze zbyvajiciho casu pri hre na hodiny |

Kniha a pracovnici mohou byt aktivni zaroven: kniha navrhne poradi
tahu a pracovnici overi jejich kvalitu. `OwnBook=false` vypne pouze
knihovni poradi. `info string workers ... book candidates ...` ukazuje
skutecny pocet pracovniku a pocet knihovnich kandidatu v danem hledani.

## Priklad konverzace

Kazdy prikaz poslete na samostatnem radku. Po `go` vyckejte na `bestmove`;
`quit` behem hledani jej okamzite ukonci.

```text
uci
setoption name Threads value 4
setoption name Hash value 64
isready
ucinewgame
position startpos moves e2e4 e7e5 g1f3
go movetime 1000
```

Podporovane prikazy: `uci`, `isready`, `setoption`, `ucinewgame`,
`position startpos [moves ...]`, `position fen <sest poli> [moves ...]`,
`go`, `stop`, `quit`. Tahy maji format `e2e4`, rosada `e1g1`/`e1c1`,
promoce napriklad `a7a8n`. Historie tahu z `moves` se pouziva pro opakovani.
Samotny FEN nemuze dodat historii predchozich pozic.

`go` umi `depth` (1..96), `movetime`, `nodes`, `mate` (1..48), `searchmoves`,
`wtime`, `btime`, `winc`, `binc`, `movestogo` a `infinite`. Cas je v ms,
ciselne limity nejvyse 2147483647. `mate N` omezi hloubku na `2*N`;
neni to specializovany dukazovy resic matu. Kombinovane limity zastavi
hledani pri prvnim dosazenem omezeni. `movetime` ma prednost pred hodinami.
U `infinite` se `bestmove` odesle az po `stop`, i kdyz engine najde mat.
Uzlovy limit je sdileny mezi pracovniky; vykazane uzly mohou kvuli
soubeznemu zastavovani prekrocit limit o nekolik uzlu.

`isready` odpovida i behem hledani. `stop` vraci tah z posledni dokoncene
hloubky; pokud se nedokoncila ani prvni, vraci legalni nahradni tah.
Pri matu, patu nebo rozpoznane remize vraci `bestmove 0000`.
Vystup `info` obsahuje hloubku, uzly, cas, NPS a pri dokoncene hloubce
skore v centipesacich nebo vzdalenost matu z pohledu hrace na tahu.
PV zatim obsahuje pouze vybrany tah a statistiky se posilaji na konci hledani.
Neplatny vstup dostane `info string error: ...`; neplatna pozice zachova
predchozi platnou pozici. Neznamy prikaz se ignoruje.

Pondering, Chess960, MultiPV a tablebases nejsou implementovane ani
inzerovane. Implementace vychazi z [popisu protokolu UCI](https://backscattering.de/chess/uci/).
Vlastni hledani a hodnoceni zustavaji soucasti tohoto enginu.

## Overeni

```sh
make test-uci test-cli test-engine test-threads test-release test-openings
make taktika
```

`test-uci` spousti oba optimalizovane vstupni body ze slozky bez obrazku
s neplatnym SDL video driverem. Overuje protokol, volby, legalitu FEN/tahu,
rosady, en passant, vsechny promoce, opakovani, mat/pat, omezeni hledani,
asynchronni `isready`/`stop`, `infinite`, `quit` a konec vstupu.
