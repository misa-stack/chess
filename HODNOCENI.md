# Hodnoceni a remizy

Hodnoty a tabulky jednotlivych figurek jsou v jejich `.cpp` souborech.
`hodnotaFigurky(y, x, s, faze)` vraci hodnotu z pohledu barvy figurky.
`statickeHodnoceni()` hodnoty bilych scita a hodnoty cernych odecita.

`hodnota` je material v zahajeni a stredni hre, `hodnotaKoncovka` v koncovce.
`hodnotaMaterialu(faze)` mezi nimi plynule prepocita hodnotu. `fazeHry()`
pouziva zbyvajici vez, kone, strelce a damy: 1 je plny material, 0 pesakova
koncovka. Pocet odehranych tahu fazi neurcuje.

| Figurka | Soubor | hodnota | hodnotaKoncovka |
| --- | --- | ---: | ---: |
| Pesak | pesak.cpp | 10 | 13 |
| Kun | kun.cpp | 32 | 28 |
| Strelec | strelec.cpp | 33 | 35 |
| Vez | vez.cpp | 50 | 55 |
| Kralovna | kralovna.cpp | 90 | 95 |
| Kral | kral.cpp | 900 | 900 |

Puvodni centralni `HodnotyFigurek` byla odstranena, aby hodnoty nemely dve
ruzna mista pro upravy. Vysledne hodnoceni sachovnice se nasobi 10 a zaokrouhli;
pesak v zahajeni tedy odpovida 100 bodum. Bonus 0.35 odpovida 3.5 bodu pred
zaokrouhlenim cele pozice.

## Pesaci

V `Pesak::hodnotaPesaku` jsou `bonusVedle`, `bonusKryty`, `bonusPred`,
`bonusVolnyPesak` a `penaltaIzolovanyPesak`.

- Vedle znamena vlastniho pesaka na sousednim sloupci ve stejne rade.
- Kryty znamena vlastniho pesaka o radu vzadu a sloupec vedle. Pesaci ve
  stejne rade se primo nekryji; pesakovy retez dostava bonus za kryte pesaky.
- Pred znamena vlastniho pesaka kdekoliv pred nim na stejnem nebo sousednim
  sloupci. Tento maly bonus zachovava pozadovane chovani i pro zdvojene pesaky.
- Volny pesak nema pred sebou souperova pesaka na stejnem ani sousednim
  sloupci ani vlastniho pesaka na stejnem sloupci. Jeho bonus roste
  s postupem a s prichodem koncovky.
- Izolovany pesak nema vlastniho pesaka na zadnem sousednim sloupci.

## Kral a strelec

`Kral::hodnotaFigurky` kombinuje tabulky `hodnotaKralMG` a `hodnotaKralEG`.
Stred je vyhodny v koncovce; v zahajeni je vyhodne bezpeci u kraje.
`bezpecnostKrale` hodnoti pesakovy stit, otevrene a polootevrene sloupce,
kryti okolnich poli a skutecne utoky na tato pole. Utoky respektuji blokujici
figurky. Dama a vez maji vetsi vahu nez lehke figurky. Bezpecnost plynule
zeslabuje podle faze; v ciste pesakove koncovce rozhoduje aktivita krale.

`Strelec::bonusDvojice` prida jeden bonus za dvojici strelcu na ruznych
barvach poli. Vyssi materialni hodnota strelce v koncovce neni zárukou,
ze je strelec lepsi v kazde konkretni pozici.

## Zona damy

`Kralovna::jeVZone` definuje presne 4x4 pole: posun -2 az +1 v obou osach.
U kraje se zona orizne. Sudy rozmer nelze symetricky vycentrovat na jednom
poli; toto zachovava puvodni orientaci zony pro obe barvy.

`Kralovna::penaltaZonaDamy = 0.35` je misto pro zmenu hodnoty x.
Souperova figurka uvnitr dostava tuto penaltu, kral dvojnasobek.
V kodu je vyjadrena bonusem dame, coz ma stejny vliv na celkove skore.
Plati i pres blokujici figurky: jde o pozadovanou vzdalenostni zonu,
samotne utoky se vyhodnocuji oddelene.

Tichy tah do zony ma take nizsi prioritu pri hledani. Priorita urcuje poradi
prohledavani, zatimco bonus v hodnoceni ovlivnuje vysledek. Legalni tahy
do zony zustavaji povolene. Pri vice damach se jejich hodnotici bonusy scitaji.

## Remizy

Hra automaticky uplatnuje narok na remizu po tretim vyskytu pozice nebo po
100 polotazich bez brani a bez tahu pesakem. Podle [pravidel FIDE, clanku 9.2,
9.3 a 9.6](https://handbook.fide.com/chapter/e012023) jsou tri opakovani a
50 tahu kazdeho hrace jinak remizy na zadost; automaticke limity jsou pet
opakovani a 75 tahu. Zde je zamerne pouzito automaticke uplatneni naroku
podle zadani, bez dalsiho tlacitka. Mat ma prednost.

Stejna pozice znamena stejne figurky, hrace na tahu, prava rosady a moznost
legalniho brani en passant. Neproveditelny en passant, vcetne vazaneho pesaka,
hash nemeni. Pro transpozicni tabulku se navic pouziva historie od posledniho
nevratneho tahu a pocitadlo polotahu, aby se neprebiraly vysledky z jine
remizove situace.

UI rozlisuje `Remiza opakovani`, `Remiza 50 tahu` a `Remiza pat`. Po konci hry
se dalsi tahy nespousteji. Reset a vraceni tahu zustavaji dostupne.

`Remiza material` ukonci K proti K, K+B proti K, K+N proti K a pozice
s pouhymi krali a strelci na jedne barve poli. Dva kone proti krali,
protibarevni strelci a kombinace B+N se automaticky neremizuji. Testuje se
nemoznost matu, ne pouze nemoznost vynutit mat. Jde o konzervativni podmnozinu
mrtvych pozic podle [FIDE 5.2.2](https://handbook.fide.com/chapter/E012023);
uzamcene pesakove pozice se timto jednoduchym testem nerozpoznavaji.

## Overeni

`make test` sestavi a spusti testy bez okna a bez nacitani obrazku. Docasna
binarni verze je v `/tmp` a po behu se odstrani. Testy overuji jednotlive
bonusy, kopie pro hledani, remizy, en passant, rosadu, promoci a obnovu stavu.
Z vychozi pozice musi pocet legalnich posloupnosti tahu do hloubky 1, 2, 3, 4
odpovidat 20, 400, 8902, 197281. Pozice Kiwipete overuje 48, 2039, 97862.
Prime generatory se navic porovnavaji s puvodnim zkousenim vsech 64 cilu,
vcetne rosady, vazeb, en passant a vsech promoci. Testy hledani overuji
vzdalenost matu, prevod hodnot v tabulce, shodu jednoho a vice pracovniku,
opakovane hledani a ukonceni pri vyprseni casu.

## Release a mereni

`make release` vytvori `./program-release` s optimalizaci `-O2`.
Objekty jsou v `build/release`, oddelene od ladiciho sestaveni. Puvodni
`make` a `./program` zustavaji ladici variantou s `-O0`. Obe varianty
obsahuji ladici symboly. `make test-release` spusti testy s release objekty.

Po tahu robota se v terminalu vypise dokoncena hloubka, pocet prohledanych
pozic, cas v milisekundach, pozice za sekundu, zasahy tabulky a pocet
pracovniku. `statistiky` obsahuje posledni vysledek; `prubehHledani` obsahuje
kumulativni zaznam za kazdou uplne dokoncenu hloubku.

- `pocetPozic` pocita navstivene uzly hlavniho hledani i quiescence.
  Prechod z hloubky nula do quiescence se pocita jen jednou.
- `zasahyTabulky` pocita shody klice, vcetne zaznamu pouzitych jen pro
  razeni tahu kvuli nedostatecne hloubce.
- Celkovy pocet pozic a cas zahrnuji i rozpracovanou hloubku pri timeoutu,
  ale hodnota a vybrany tah zustavaji z posledni dokoncene hloubky.
- Hloubka nula znamena, ze nebyla dokoncena ani prvni hloubka. Hodnota
  pak neni vysledkem hledani. Tah z knihy je oznacen zvlast.

Opakovatelne porovnani stejneho hledani:

```sh
make benchmark-debug BENCH_ARGS="3 10000 1 3"
make benchmark BENCH_ARGS="3 10000 1 3"
```

Parametry jsou maximalni hloubka, casovy limit v ms, pocet pracovniku a
pocet opakovani. Benchmark vypisuje CSV pro tri pevne pozice (zahajeni,
stredni hra a koncovka), vypina knihu a kazdy beh zacina s prazdnymi
tabulkami a stejnym seedem. Porovnavej pouze stejne dokoncene hloubky.
Jedno vlakno omezuje vliv planovani vlaken; kratke casy mohou presto kolisat.

Kontrola rychlosti generatoru dne 2026-09-17: tri pruchody vychozi pozici
do hloubky 4, celkem 591843 listu v kazdem mereni, median ze tri mereni:

| Verze generatoru | Ladici sestaveni -O0 | Release -O2 |
| --- | ---: | ---: |
| Puvodni zkouseni vsech cilu | 1413.4 ms | 879.1 ms |
| Prime generatory | 739.8 ms | 403.5 ms |

Pri stejne optimalizaci -O2 byl tento konkretni test priblizne 2.2x
rychlejsi. Jde o test generovani a provadeni tahu, nikoliv o mereni Elo
nebo zaruku stejneho zrychleni celeho hledani.

## Prime generatory a hledani matu

Kazda figurka ma `generujTahy` ve svem `.cpp`. Kun zkousi osm skoku,
strelec, vez a dama postupuji po smerech do prvni prekazky. Pesak generuje
postup, dvojkrok a diagonalni brani; kral sousedni pole a rosadu.
Spolecne `pridejTah` zachovava kontrolu sachu, brani en passant a ctyri
moznosti promoce. `generujSmer` je spolecna smycka pro klouzave figurky.

Hodnota matu je 99999 minus pocet polotahu od korene. Kratsi vyhra ma
vyssi hodnotu a pozdejsi vynucena prohra mene zapornou hodnotu. Vzdalenost
se predava i do quiescence. Transpozicni tabulka uklada vzdalenost od
ulozene pozice; pri cteni ji prepocita pro aktualni hloubku od korene.

## Pracovnici

`najdiTahRobota(casNaTahMs, maxHloubka, maxPracovniku, pouzijKnihu)` ma
vychozi hodnoty 4000 ms, 32, automaticky pocet pracovniku a zapnutou knihu.
Pracovnici a jejich kopie sachovnice vzniknou jednou pro cely tah. Mezi
hloubkami cekaji na podminkove promenne a zachovavaji transpozicni tabulku.
Stejny korenovy tah zustava stejnemu pracovnikovi, aby vyuzil naucene poradi tahu.
Kazdy pracovnik ma soukromou pozici; vysledky hloubky se prebiraji
az po dokonceni vsech pracovniku. Pri vyprseni casu se tahy vrati zpet,
vlákna se ukonci a pouzije se posledni uplne dokonceny vysledek.

Tabulka se od 2026-09-18 sdili i mezi pracovniky a preziva mezi tahy.
Rozdeleni korenovych tahu je pevne, proto nektery pracovnik muze pri
narocnejsi vetvi pracovat dele nez ostatni.

## Dalsi hledani a oteviraci kniha

`kniha.cpp` obsahuje 13 legalne overovanych variant: italskou, sicilskou,
spanelskou, videnskou, francouzskou, Caro-Kann, ruskou, damin gambit,
londyn, Nimcovice, kralovskou indickou, anglickou a transpozici z Nf3.
Pri prvnim pouziti se kazdy tah overi stejnym legalnim generatorem jako hra.
Klic obsahuje figurky, barvu na tahu, prava rosady a en passant; nezavisi
na `tahZpet`, ktery kopie pro AI nema. Pri vice pokracovanich rozhoduje
poradi variant. Je to mala rucni kniha vyvojovych tahu, ne statisticky
overena databaze zahajeni.

`seradTahy` prednostne zkousi tah z tabulky, promoce, brani podle hodnoty
obetovane a brane figurky a sachy. Tiche tahy pouzivaji dva killer tahy
na kazde vzdalenosti a omezene skore historie z predchozich beta odriznuti.
Sach se overuje i pro en passant, rosadu a podpromoce bez zmeny historie.
Vysledky predchozi uplne hloubky nadale urcuji poradi v koreni.
Pracovnik pouziva nejlepsi dosud nalezenou hodnotu jako alpha i pro dalsi
korenove tahy. Tah, ktery ji neprekona, muze mit jen horni mez; vybrany
nejlepsi tah ma presnou hodnotu. Kazdy pracovnik ma vlastni alpha,
vysledne maximum se prebere az po dokonceni vsech pracovniku.

Quiescence hleda vsechna brani a vsechny ctyri promoce. V prvnim uzlu navic
zkousi tiche sachy. V sachu hleda vsechny legalni obrany a nepouziva stand-pat.
Mat, pat a remiza se kontroluji pred orezanim. Limit je 24 quiescence polotahu
nebo celkem 96 polotahu od korene; pri limitu v sachu se ohodnoti legalni
uniky. Limit chrani pred velmi dlouhymi retezci a je stale aproximaci.

Na posledni bezne hloubce lze vetvi pridat jeden polotah: po sachu,
jedine obrane, vynucenem brani nebo dobrani na poslednim poli, promoci,
ci postupu volneho pesaka na predposledni radu. Cela vetev smi dostat
nejvyse jedno takove prodlouzeni. `statistiky.prodlouzeni`, `ticheSachy`
a `odriznuti` jsou vypsane take v CSV benchmarku.

## Tabulka mezi tahy

`TranspozicniTabulka` v `tabulka.cpp` ma vychozi limit 16 MiB pro zaznamy
za celou hru, nikoliv za kazde vlakno. Velikost se zaokrouhluje dolu na
mocninu dvou. Jiny limit lze nastavit vytvorenim tabulky s poctem MiB
(1 az 1024). Dva zaznamy v kosiku se nahrazuji podle hloubky, presnosti
a stari generace. Melka mez neprepise hlubsi presny vysledek stejneho klice.

`shared_ptr` zachova tabulku v hlavni sachovnici, v AI kopii i po zruseni
pracovniku. Cteni a zapis zaznamu chrani mutex; vlakna nedrzi odkazy do
tabulky behem rekurze. Reset ji vymaze. Klic rozlisuje remizovou historii,
vahy hodnoceni, zbyvajici prodlouzeni a kontext dobrani. Normalizace
vzdalenosti matu funguje i pri pouziti vysledku v dalsim tahu.

## Nova aktivita a koncovky

- `pesak.cpp`: penalta za kazdeho zadniho zdvojeneho pesaka, zaostaleho
  pesaka s napadenym postupem, jeden poplatek za ostrov a blokadu volneho
  pesaka. Puvodni bonusy vedle, pred a za kryti zustavaji oddelene.
- `vez.cpp`: otevreny/polootevreny sloupec, dodatecny bonus sedme rady,
  vez za vlastnim volnym pesakem bez prekazky a pohyblivost v koncovce.
- `kun.cpp`: pesakem kryty centralni oporny bod, pokud jej nemuze napadnout
  souperuv pesak ze sousedniho sloupce pred konem.
- `strelec.cpp`: zachovan dosavadni bonus dvojice strelcu ruznych barev poli.
- `kralovna.cpp`: pocet dostupnych poli po paprscich s vyloucenim vlastnich
  figurek a utoku nepratelskych pesaku. Bonus se vypina pri slabem bezpeci
  vlastniho krale nebo pri sachu. Nejde o pocet plne legalnich tahu ani test vsech vazeb.
- `kral.cpp`: v ciste pesakove koncovce blizkost pesaku a mala odmena za
  opozici pred vlastnim pesakem, kdy je na tahu souper.
- `pesak.cpp`: pravidlo ctverce pro volnou cestu k promoci, vcetne strany
  na tahu a pocatecniho dvojkroku. Je to omezeny bonus pro pesakovou
  koncovku, ne dukaz vitezstvi v zavode dvou pesaku.

## Ladeni vah a self-play

Zakladni cesky pojmenovane hodnoty zustavaji u kazde figurky. Nastaveni
`s.nastaveni` umoznuje merit sest nasobku: nove slabiny pesaku, aktivitu
vezi, oporne body konu, mobilitu damy, nove koncovkove cleny a zonu damy.
Vychozi nasobky jsou 1. Efektivni penalta zony je
`Kralovna::penaltaZonaDamy * nastaveni.zonaDamy`, tedy vychozich 0.35.
Material, puvodni tabulky a stare bonusy se timto hromadne nemení.

```sh
make test-release
make ladeni LADENI_ARGS="4 100 160 3 1 1 1 1 1 0.5"
make ladeni LADENI_ARGS="4 100 160 3 grid"
```

Argumenty: pocet paru, ms na tah, limit polotahu, maximalni hloubka,
pak sest nasobku (0 az 4). Kandidat hraje proti vychozimu nastaveni,
kazdou pozici jednou bilymi a jednou cernymi, s jednim pracovnikem,
pevnym seedem, vypnutou knihou a prazdnou tabulkou na zacatku partie.
Pozice stridaji dve zahajeni, pesakovou a vezovou koncovku. `grid` po jednom
porovna kazdy nasobek 0.5 a 1.5 s vychozi hodnotou 1; automaticky kod
neprepisuje. CSV obsahuje tahy, vysledek a pocet nedokoncenych hloubek.

Partie prerusena limitem je `nedohrano`, ne remiza podle statickeho skore.
Pri kratkych limitech ovlivnuje vysledky planovani systemu. Pozicni testy
overuji smer bonusu a taktiku, ale samy nezmeri silu hry. Ke zmene vychozich
vah je treba opakovatelny vysledek na vetsim souboru partii a oddelenych
testovacich pozicich; maly self-play vzorek neni mereni Elo.

## Overeni zmen 2026-09-18

Prosly release testy, AddressSanitizer + UndefinedBehaviorSanitizer,
ThreadSanitizer a SDL test s tahem e2-e4 a skutecnou odpovedi AI z knihy.
Testy navic porovnavaji korenove orezavani s uplnym hledanim, overuji
podpromoci na vez misto patu, odklad matu, nove hodnoceni pro obe barvy,
materialni remizy a sdileni i nahrazovani zaznamu tabulky.

Pocet navstivenych uzlu pri stejnych trech benchmark pozicich a hloubce 3
(jedno vlakno, bez knihy, prazdna tabulka pred kazdym behem):

| Pozice | Pred zmenami | Po zmenach | Tah po zmenach |
| --- | ---: | ---: | --- |
| Zahajeni | 2294 | 631 | g1f3 |
| Stredni hra | 25453 | 6294 | b1c3 |
| Koncovka | 373 | 297 | d5d6 |

Zahajeni a stredni hra zachovaly tah i skore; koncovka po zmene hodnoceni
zvolila d5d6 misto e4e5. Pocty po zmene souhlasily ve trech opakovanich.
To meri praci hledani na techto pozicich, nikoliv Elo nebo obecne zrychleni.

Posledni 96partiovy pilot (`ladeni 4 20 120 2 grid`) skoncil takto.
Kazdy radek porovnava osm partii kandidata proti vychozim vaham;
vitezstvi se zapocita pouze po matu.

| Nasobek kandidata | Vyhry | Prohry | Remizy | Nedohrano |
| --- | ---: | ---: | ---: | ---: |
| pesaci 0.5 | 2 | 3 | 3 | 0 |
| pesaci 1.5 | 2 | 4 | 2 | 0 |
| veze 0.5 | 2 | 2 | 3 | 1 |
| veze 1.5 | 1 | 2 | 4 | 1 |
| kone 0.5 | 2 | 2 | 4 | 0 |
| kone 1.5 | 2 | 2 | 4 | 0 |
| mobilita 0.5 | 3 | 1 | 4 | 0 |
| mobilita 1.5 | 2 | 2 | 4 | 0 |
| koncovky 0.5 | 3 | 3 | 2 | 0 |
| koncovky 1.5 | 2 | 3 | 3 | 0 |
| zona 0.5 | 1 | 3 | 4 | 0 |
| zona 1.5 | 1 | 3 | 4 | 0 |

Kvuli limitu 20 ms nebyla cast tahu prohledana do hloubky 2.
Osm partii na kandidata nestaci k rozliseni male zmeny vah od nahody
a vlivu casovani. Vychozi nasobky proto zustaly 1; ani vysledek mobility
3:1 neni dostatecny duvod zmenit vychozi hodnotu. Jde o provedene prvni
ladeni a kontrolu funkcnosti, nikoliv o dokoncene statisticke naladeni
vsech jednotlivych konstant a tabulek.
