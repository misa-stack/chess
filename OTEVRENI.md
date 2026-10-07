# Oteviraci kniha: cely Lichess dataset

Engine obsahuje vsech **3815 pojmenovanych linii**, vsech **500 ECO kodu
A00-E99**, z repozitare [lichess-org/chess-openings](https://github.com/lichess-org/chess-openings/tree/c67912be581f0793dbaa776be5ccf111e01f88d9).
Zadny zdrojovy radek se nevynechava. Data jsou pod licenci CC0; puvodni
soubory `a.tsv` az `e.tsv`, licence a manifest s revizi a SHA-256 jsou
v `data/lichess-openings/`. Zustava take 105 rucnich delších variant
v `kniha.cpp`, vcetne pokryti vsech 20 prvnich tahu bileho.

## Jak engine vybira

`Sachovnice::tahyZOteviraciKnihy()` spojuje vsechny ruzne tahy z celeho
Lichess indexu s preferovanou odpovedi puvodni rucni knihy. Varianty
se hledaji podle skutecne pozice; stejne prvni tahy samy o sobe nestaci.
Uvodni rucni linie slouzi jako prvni kandidat, nevynucuje celou partii.

Lichess je slovnik zahajeni, nikoli tabulka kvality tahu. Obsahuje i
prohravajici gambity a Fool's Mate. Proto `najdiTahRobota()` normalne
prohleda **vsechny legalni tahy**, s knihovnimi kandidaty na zacatku.
Hodnoty figurek a vysledne skore urcuje vlastni engine. Zadny pojmenovany
tah se nesmi automaticky prosadit proti lepsimu vypoctenemu tahu.
Pri nulovem casu nebo hloubce se vrati legalni zalozni tah; neni prohledany.

`statistiky.kandidatiKnihy` pocita legalni knihovni kandidaty v koreni.
`statistiky.zKnihy` znamena, ze vybrany tah patri mezi ne; uz neznamena,
ze nebylo provedeno hledani. Dokoncena hloubka a skore ukazuji skutecny
pruzkum. Prepinac `pouzijKnihu=false` vypne i vliv na poradi tahu.

## Transpozice a beh bez internetu

Klic obsahuje vsechny figurky, stranu na tahu, prava rosady a relevantni
en passant. Cil po dvojkroku se ignoruje, pokud nema sousedniho souperova
pesaka; pri sousednim pesaku se konzervativne zachova i ve vazbe.
Neni to nahodny hash, takze se ruzne desky nespoji kvuli kolizi.
Kopie AI nepotrebuje `tahZpet` a lookup nijak nemeni stav desky.

Import vytvari take zameny sousednich tahu stejne barvy od druheho tahu.
Ctyri dotcene polotahy musi byt legalni, bez brani, promoci a sachu,
a vratit se do stejne knihovni pozice vcetne prav. Tim se ulozi i
mezilehle pozice, kdy hrac zahral treti tah jako druhy. Import overil
8196 takovych zamen (vcetne prekryvu mezi liniemi).

Predpocitany index ma **8470 pozic a 13041 ruznych dvojic pozice/tah**;
5485 pozic je primo ze zdrojovych posloupnosti. `lichess.cpp` nad nim
provadi binarni vyhledavani. Data se kompiluji do programu: pri hre
neni potreba internet, Python ani externi soubor knihy. Rucni kniha
navic zachovava vlastni legalne validovane prechody.

## Obnova dat

Bez upravy dat staci bezne `make` nebo `make release`.
Regenerace potrebuje pouze Python balicek `chess==1.11.2`:

```sh
python3 -m venv /tmp/chess-data-venv
/tmp/chess-data-venv/bin/pip install chess==1.11.2
/tmp/chess-data-venv/bin/python tools/import_openings.py
make openings-check PYTHON=/tmp/chess-data-venv/bin/python
```

Importer overuje PGN a legalitu kazdeho polotahu, vytvari UCI linie,
nezavisle koncove FEN, index a manifest. `--check` je deterministicka
kontrola, ze ulozene artefakty odpovidaji zdrojum. Pri aktualizaci je
nutne soucasne aktualizovat zdrojove TSV a revizi v importeru.

## Testy

- `make test-openings`: vlastnim C++ enginem prehraje vsech 3815 linii,
  celkem 36997 polotahu, overi vsechny kandidaty v primych pozicich
  a porovna koncove FEN s python-chess. Zkousi zameny poradi, AI kopie,
  prava rosady a en passant. Prokazuje, ze engine odmitne knihovni
  `1.f3 e5 2.g4??` a po teto chybe najde `2...Qh4#`.
- `make test-release`: zachovava testy puvodnich 105 linii, pravidel,
  hashovani, obnovy stavu a perft. Stara deterministicka priorita knihy
  se overuje jako zalozni poradi pri nulovem hledani.

`tests/zahajeni.txt` zustava historickou sadou pro porovnani vyhledavani
s vypnutou knihou, aby zustaly porovnatelne drive ulozene vysledky.
