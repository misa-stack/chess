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

## Pozicni souhra a pohyblivost

`pozicni.cpp` pridava spolecne hodnoceni pozice k existujicim tabulkam figurek.
Vaha `NastaveniHodnoceni::pozicni` je standardne 1; nula presne vypne tuto
novou slozku. Vaha je soucasti klice transpozicni tabulky i kopii pro hledani.

- Kone a strelci dostavaji bonus za dostupna pole bez utoku souperova pesaka.
  Vlastni figurky se nepocitaji jako cil tahu, cizi figurka ukonci diagonalni
  paprsek. Jde o geometrickou mobilitu, nikoli seznam legalnich tahu: vazby
  a utoky ostatnich figurek zde nejsou filtrovany.
- Kontrola d4/e4/d5/e5 pesaky, koni a strelci ma bonus nejvyse za dva utoky
  na pole. Kryti vlastni figurky se take pocita. Bonus zeslabuje v koncovce.
- Strelec ma penaltu za vlastni pesaky na stejne barve poli, jejichz postup
  blokuje dalsi pesak. Pesaci na sloupcich c az f maji dvojnasobnou vahu.
- Veze na stejne rade nebo sloupci bez prekazky dostavaji bonus za spojeni,
  kazda viditelna dvojice pouze jednou. Bonus roste v koncovce.

Vsechny vahy plynule prechazeji mezi stredni hrou a koncovkou. Funkce nemeni
desku a nealokuje pamet. Koeficienty jsou heuristicke; regresni testy overuji
chovani a symetrii, nikoli zvyseni Elo. Posledni volitelny parametr `ladeni`
nastavuje tuto vahu, napr. `make ladeni LADENI_ARGS="1 50 80 3 1 1 1 1 1 1 0"`
porovna vypnutou slozku proti vychozimu nastaveni; `grid` ji zahrnuje take.

Overeni: `make test-release` proslo s 323875 kontrolami (149 novych), stejne
jako testy s AddressSanitizer a UndefinedBehaviorSanitizer vcetne kontroly
uniku pameti. Takticka sada vyresila 24/24 pozic v hloubce 4 i pri 250 ms,
se zapnutym i vypnutym SEE. Sestaveni `make all release` proslo. Kratky
benchmark hloubky 3 mel podobnou propustnost v zahajeni a stredni hre;
u pesakove koncovky klesla z priblizne 228 na 193 tisic pozic/s. Toto male
mereni ani takticka sada neprokazuji zmenu herni sily.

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
vychozi hodnoty 8000 ms, 32, automaticky pocet pracovniku a zapnutou knihu.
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

`kniha.cpp` zachovava 105 rucnich variant. `lichess.cpp` navic pouziva
cely Lichess dataset 3815 linii ve vestavenem indexu. V koreni se vsechny
knihovni kandidaty zkouseji drive, ale zadny legalni tah se nezahazuje
a o vysledku rozhoduje vlastni hledani. `zKnihy` znamena clenstvi
vybraneho tahu v knize, nikoliv preskoceni hledani. Rozsah, transpozice,
zdroje a reprodukovatelny import popisuje [OTEVRENI.md](OTEVRENI.md).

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
`s.nastaveni` umoznuje merit sedm nasobku: nove slabiny pesaku, aktivitu
vezi, oporne body konu, mobilitu damy, nove koncovkove cleny, zonu damy
a pozicni souhru a pohyblivost.
Vychozi nasobky jsou 1. Efektivni penalta zony je
`Kralovna::penaltaZonaDamy * nastaveni.zonaDamy`, tedy vychozich 0.35.
Material, puvodni tabulky a stare bonusy se timto hromadne nemení.

```sh
make test-release
make ladeni LADENI_ARGS="4 100 160 3 1 1 1 1 1 0.5"
make ladeni LADENI_ARGS="4 100 160 3 grid"
```

Argumenty: pocet paru, ms na tah, limit polotahu, maximalni hloubka,
pak az sedm nasobku (0 az 4, vynechane maji hodnotu 1). Kandidat hraje proti vychozimu nastaveni,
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

## Rychlejsi hledani 2026-09-20

`NastaveniHledani` zapina dve optimalizace, ktere nemeni vahy figurek:

- `hlavniVarianta`: principal-variation search (PVS). Prvni tah se hleda
  s celym oknem alpha/beta. Dalsi tahy nejprve s nulovym oknem zjisti,
  zda prekroci alpha. Pokud vysledek lezi mezi alpha a beta, tah se znovu
  prohleda s celym oknem. Beta odriznuti dalsi opakovani nepotrebuje.
  Timeout pri kteremkoli pruchodu vrati tah zpet a zahodi rozpracovanou
  hloubku stejne jako dosud. Hloubka ani pravidla prodlouzeni se nemeni.
- `rychlaQuiescence`: mimo sach se od druheho uzlu quiescence generuji
  primo jen brani, en passant a vsechny promoce. Pokud zadne nejsou,
  `maLegalniTah` overi existenci alespon jednoho legalniho tahu pred
  stand-pat. Prazdny seznam brani tedy neznamena pat. V sachu a v prvnim
  uzlu quiescence se nadale generuji vsechny legalni tahy.

Prepinace se kopiruji do pracovniku. Nesouvisi s hodnotami figurek a
nevstupuji do klice tabulky, protoze oba postupy hledaji stejne skore.
Pro srovnani benchmark vzdy vytvori novou pozici s prazdnou tabulkou.
CSV nove obsahuje `pvsPokusy`, `pvsOpakovani` a `qJenBrani`; druha hodnota
pocita opakovane prohledani po uspesnem nulovem okne, treti uzly s primym
generovanim brani. Statistiky zahrnuji i pripadnou nedokoncenou hloubku.

```sh
make benchmark BENCH_ARGS="4 10000 1 3 puvodni"
make benchmark BENCH_ARGS="4 10000 1 3 nove"
```

Posledni volitelny argument muze byt `puvodni` (obe zmeny vypnuty), `pvs`,
`quiescence` nebo `nove` (obe zapnuty, vychozi stav). Jde o srovnani v
jednom sestaveni se stejnou evaluaci. Testy porovnavaji cele skore i meze
nuloveho okna na deviti pozicich vcetne brani, promoce, en passant,
pesakovych koncovek a matu; samostatne overuji pat a pozici bez brani.
Puvodni perft, testy pracovniku a timeoutu zustavaji soucasti `make test-release`.

Mereni 2026-09-20, release `-O2`, jedno vlakno, hloubka 4, bez knihy:
median casu ze tri behu, ve vsech dosazena cela hloubka a shodne skore
i vybrany tah mezi obema rezimy:

| Pozice | Puvodni uzly | Nove uzly | Puvodni cas | Novy cas | Tah |
| --- | ---: | ---: | ---: | ---: | --- |
| Zahajeni | 2155 | 2150 | 49.799 ms | 49.115 ms | g1f3 |
| Stredni hra | 61591 | 36386 | 1617.008 ms | 748.408 ms | b1c3 |
| Koncovka | 684 | 673 | 2.917 ms | 2.672 ms | d5d6 |

Stredni hra byla v tomto testu priblizne 2.16x rychlejsi. Ostatni pozice
maji mensi zisk a kratke casy vice kolisaji. Jde o zrychleni konkretniho
hledani, ne o zmereny narust Elo.

Overeni teto upravy: prosly `make test-release`, AddressSanitizer,
UndefinedBehaviorSanitizer i kontrola uniku pameti. Sanitizery byly spusteny
mimo sandbox, protoze LeakSanitizer pod jeho ptrace omezenim nemuze dokoncit
kontrolu. `make release` sestavil aktualni `program-release`.

## Experimentalni razeni vymen a srovnavaci sady 2026-09-21

`NastaveniHledani::razeniVymen` je zatim **false**. Zapnuti pouzije
`Sachovnice::odhadVymeny()` z `vymeny.cpp` jen pro poradi tahu.
Material zustava v souborech figurek; odhad vola `hodnotaMaterialu(faze)`
se stejnou fazi po celou vymenu a vraci body jako evaluace (pesak MG = 100).
Hodnoty ani vahy hodnoceni se kvuli experimentu nemeni.

Odhad postupne hleda nejlevnejsiho legalniho utocnika na cilove pole.
Po kazdem brani znovu vidi odkryte rady, testuje vazby a legalitu brani
kralem. En passant odstrani pesaka z vedlejsiho pole. Prvni promoce
respektuje zvoleny typ, pozdejsi pesak bere s promoci na damu. Vratny
pruchod dovoli obema stranam dalsi vymenu odmitnout. Jde o materialni
heuristiku: nehleda mezitahy, vsechny stejne drahe utocniky ani matove
kombinace. Ani zaporny odhad proto nesmi zahodit legalni tah.
Docasne se meni jen pole ukazatelu na figurky, ktere se cele obnovi;
hash, historie, vlastnictvi figurek, rosady a pocitadla zustavaji stejne.

Skupiny tahu pri zapnuti: tah z TT, promoce, neztratova brani, ostatni
sachy, tiche tahy s killer/history prioritou, ztratova brani bez sachu.
Uvnitr skupiny zustava puvodni priorita. Alpha/beta, prodlouzeni,
quiescence i vyhodnoceni pozice pouzivaji stejna pravidla jako reference.
`odhadyVymen` a `zaporneVymeny` scitaji koren i pracovniky vcetne
nedokoncene iterace. Vypnuty prepinac zachova puvodni poradi.

`tests/taktika.txt` obsahuje 24 rucne popsanych pozic: 12 motivu a jejich
barevna zrcadla. Kazdy radek ma `id|FEN|pripustne tahy|oduvodneni`.
Promoce v zapisu tahu maji koncovku `q`, `r`, `b` nebo `n`. Runner pro
kazdou pozici a obe nastaveni vytvori prazdnou cache, hleda do hloubky 4
(pojistny limit 30 sekund) a potom samostatne 250 ms. Dokazany mat muze
iterace ukoncit drive. CSV uklada tah, skore, uzly, cas, dokoncenou
hloubku, uspesnost a pocitadla SEE. Jiny tah ve stejne hloubce se overi
samostatnym referencnim hledanim s plnym oknem; shoda pouhe vracene meze
nestaci. Neshoda skore, neoverena alternativa, nedokoncena pevna hloubka
nebo ztrata drive vyreseneho prikladu vraci kod 2. Zbyvajici neresene
pozice reference i kandidata zustavaji viditelne ve vysledcich.

```sh
make test-release
make taktika
make benchmark BENCH_ARGS="4 10000 1 3 nove"
make benchmark BENCH_ARGS="4 10000 1 3 vymeny"
make ladeni LADENI_ARGS="souboj 50 240"
```

`ladeni souboj [casMs=50] [polotahy=240] [soubor=tests/zahajeni.txt]`
zachovava puvodni rezim ladeni vah. Nova sada ma koncove pozice vsech
13 puvodnich variant knihy a prefixy prvnich sesti polotahu u prvnich sedmi variant.
Pred merenim overi vsech 20 ruznych pozic legalnim prehranim zahajeni
a porovnanim FEN. Kazde zahajeni se hraje s obema barvami kandidata.
Oba hraci maji PVS, rychlou quiescence, stejne vychozi vahy, hloubku
nejvyse 32, jednoho pracovnika, vypnutou knihu a vlastni 16MiB TT.
Cache zustava mezi tahy jedne partie; dalsi partie zacina s prazdnou.
Kazdy tah se legalne prehraje na obou deskach a overi se shoda FEN,
hashe a cele historie. CSV uklada nastaveni, zahajeni, vsechny tahy
s metrikami a konec partie; nedohrane partie se nezameni za remizy.

Statistika pouziva prumer skore celeho barevne prohozeneho paru.
Konzervativni 95% Hoeffdingovy meze jsou
`prumer +/- sqrt(log(40)/(2*pocetParu))`, omezene na [0,1].
Predpokladaji nezavisle pary; pevna, pribuzna zahajeni a jediny kratky
pilot omezuji zobecnitelnost na jine pozice a casove kontroly. Nejde
o zmerene Elo. Nedohrany par do odhadu nevstupuje a automaticky zabrani
schvaleni vychoziho zapnuti. Herni podminka vyzaduje vsech 20 uplnych
paru a dolni mez nad 0.5; soucasne museji projit pravidla, perft,
obnova stavu, sanitizery a taktika bez regrese. Runner sam prepinac
nikdy nemeni.

Overeni teto upravy: 321667 kontrol v release i s ASan/UBSan/LSan,
vcetne perft 197281 (start, hloubka 4) a 97862 (Kiwipete, hloubka 3).
Vsech 24 taktickych pozic vyresila reference i kandidat v obou rezimech;
v pevne hloubce se shodovala skore a nebyla zadna regrese.
Sanitizery dokoncily kontrolu mimo sandbox kvuli omezeni ptrace pro LSan.
Sestavil se take `program-release`.

Median ze tri release behu, hloubka 4, jeden pracovnik, bez knihy:

| Pozice | Reference uzly | SEE uzly | Reference cas | SEE cas | Tah |
| --- | ---: | ---: | ---: | ---: | --- |
| Zahajeni | 2150 | 2119 | 108.280 ms | 111.395 ms | g1f3 |
| Stredni hra | 36386 | 15657 | 1611.592 ms | 874.192 ms | b1c3 |
| Koncovka | 673 | 673 | 5.911 ms | 4.980 ms | d5d6 |

Tah i skore zustaly shodne. SEE ve stredni hre usetrilo asi 57 % uzlu
a 46 % casu, ale v zahajeni samotny vypocet odhadu prevazil uspory.
Kratke casy koncovky kolisaji; z techto tri pozic nelze odvozovat obecny
narust sily. Surova data, prikazy a otisky presnych zdroju jsou v
[`tests/vysledky/2026-09-21-see`](tests/vysledky/2026-09-21-see/README.md).

Pilot 40 partii skoncil z pohledu SEE kandidata: **17 vyher, 10 proher,
12 remiz a 1 nedohrana partie**. Vsech 3291 odehranych tahu proslo
kontrolou legality a shody obou desek. Devatenact uplnych paru dalo
skore 57.89 % a konzervativni 95% interval **26.74 % az 89.05 %**.
Interval zahrnuje 50 % a jeden par nebyl dohran. Podminka pro vychozi
zapnuti tedy splnena neni a `razeniVymen` zustava **false**.
Vyssi pocet vyher v tomto malem pilotu sam o sobe neprokazuje vyssi silu.

## Aktivnejsi hra 2026-09-22

`pozicni.cpp` zvysuje stredohrovou odmenu bezpecne pohyblivosti jezdce
z 0.35 na 0.45 a strelce z 0.30 na 0.40 za pole. Koncovkove vahy
zustavaji stejne. Novy bonus odmenuje nejmene dve tezke nebo lehke
figurky, ktere geometricky napadaji okoli souperova krale. Pocita kazdou
figurku jednou, nejvyse tri zasazena pole na figurku a respektuje
blokujici kameny. Utocnik napadeny nepratelskym pesakem se nepocita.
Samotna vysunuta dama tedy tento bonus nedostane.

Bonus je nejvyse 80 centipesaku pri plne stredohrove fazi a plynule
mizi v koncovce. Uplatnuje se symetricky pro obe barvy v existujici
pozicni slozce; jeji nulova vaha vypne i tento bonus. Material, legalita,
hodnoceni matu a takticky pruzkum zustavaji zachovane. Jde o vedomou
zmenu herniho stylu, nikoliv o zmereny narust Elo. Geometricky tlak neni
dukaz legalni kombinace a nerozlisuje vsechny vazby.

Regresni testy overuji souhru, blokady, utocnika napadeneho pesakem,
barevnou symetrii, koncovku a nemennost stavu. Rozsireni knihy podle
prvniho tahu a validovane zameny poradi popisuje `OTEVRENI.md`.

## Vlastni hledani podle studia Stockfish 2026-09-29

Referencni repozitar je uzivatelem zadany
[stockfish-nnue.wasm](https://github.com/lichess-org/stockfish-nnue.wasm/tree/5bfd5b7316ac889e04e7d5d60d5c182c2f4d9d27),
revize `5bfd5b7316ac889e04e7d5d60d5c182c2f4d9d27` z 2021-08-21.
Studovali jsme principy v `src/search.cpp`: aspiration windows,
postihy neuspesnych tichych tahu a mate distance pruning.
Implementace v `sachovnice.cpp` je vlastni, prizpusobena zdejsimu
negamaxu a pracovnikum. Program nepouziva Stockfish executable,
WebAssembly, jeho NNUE vahy ani zkopirovane implementacni bloky.
Hodnoceni figurek a agresivnejsi pozicni bonusy zustavaji vlastni.

- `aspirace`: od hloubky 4 hleda kazdy pracovnik kolem sveho maxima
  z minule dokoncene hloubky. Vychozi polomer `oknoAspirace` je 80 cp.
  Pri fail-low/high se polomer zvetsi ctyrikrat az na cele okno.
  Kazdy pokus zachovava plnou hloubku. Nedokoncene opakovani zahodi
  vysledky cele nove iterace; nesmi nahradit posledni dokonceny tah.
- `zapornaHistorie`: po beta odriznuti tichym tahem snizi poradi drive
  vyzkousenych neuspesnych tichych tahu. Historie zustava omezena na
  +/-16000. Brani, promoce a sachy nedostavaji tuto penaltu.
- `mezeMatu`: zuzi okno podle nejkratsi mozne vzdalenosti matu a
  zastavi vetev, ktera uz nemuze zlepsit znamou mez. Skore matu a
  jeho normalizace v transpozicni tabulce se nemeni.

Vsechny tri prepinace jsou standardne zapnute a lze je samostatne
vypnout pro srovnani. Nemeni hodnotici funkci ani zamyslene vysledne
skore pri plne dokoncene hloubce, proto nepotrebuji jiny klic TT.
Experiment SEE zustava vypnuty. Parametr `casNaTahMs` opet urcuje
skutecny limit; predchozi kod jej ignoroval a vzdy pouzil 8000 ms.
Normalni hra ma nadale vychozich 8000 ms, testy mohou zadat jiny limit.

```sh
make test-release test-openings test-engine
make taktika                          # nove hledani proti referenci
make taktika TAKTIKA_ARGS="tests/taktika.txt see"
make benchmark BENCH_ARGS="4 30000 1 3 reference"
make benchmark BENCH_ARGS="4 30000 1 3 nove"
```

`test-engine` porovnava uplna skore a nezavisle overuje vybrany tah
na sesti pozicich s jednim a tremi pracovniky, vcetne matu, en passant,
promoce a koncovky. Polomer 1 cp vynuti oba smery opakovani. Zkousi
timeout, nulovy rozpocet a bezpecne meze matu. Statistiky nove obsahuji
`aspiracniPokusy`, `aspiraceDolni`, `aspiraceHorni`, `odriznutiMatem`
a `postihyHistorie`; benchmark je uklada do CSV.

Data a vysledky teto revize jsou v
[tests/vysledky/2026-09-29-engine](tests/vysledky/2026-09-29-engine/README.md).

## Pracovnici a dalsi hledani 2026-10-01

Pocet pracovniku lze menit v `main.cpp` pres `AI_PRACOVNICI`, argumentem
`--threads` a v externim GUI pres UCI volbu `Threads`. Pouziti a protokol
popisuje [UCI.md](UCI.md). Sdilena transpozicni tabulka ma 64 oddelenych
zamku podle kosiku a atomickou generaci: nezavisle kosiky uz necekaji
na jeden globalni zamek. Cely zaznam zustava chraneny pred datovymi zavody.

Ze stejne referencni revize Stockfish byly studovany jeste protitahy
(`src/movepick.cpp`) a vynechani stand-pat evaluace v sachu
(`src/search.cpp`). Vlastni implementace:

- `protitahy`: tichou odpoved, ktera zpusobila beta odriznuti, uklada podle
  souperovy figurky a ciloveho pole. Pri dalsim razeni ji uprednostni
  za killer tahy. Prohledava stale pouze legalne vygenerovane tahy.
- `bezEvaluaceVSachu`: v quiescenci vynecha statickou evaluaci uzlu v sachu,
  kde se stand-pat stejne nesmi pouzit. Unikove tahy se normalne hledaji.

Oba prepinace jsou zapnute. Pocitadla `zasahyProtitahu` a `vynechaneEvaluace`
ukazuji jejich pouziti. Rezim benchmarku `predchozi` vypina jen tyto dve
novinky, ponechava aspirace/PVS/historii/meze matu; vsechny rezimy pouzivaji
soucasnou tabulku se 64 zamky. Toto srovnani tedy neizoluje zmenu zamykani.

Test enginu porovnava skore a vybrane tahy pro 1/2/3/7 pracovniku; dale
overuje automatiku, 4/256 a omezeni poctem legalnich tahu. Soubezny test
tabulky provadi 56000 operaci osmi pracovniky, vcetne kolizi a resetu.
UCI pridava sdileny atomicky stop signal a uzlovy limit do vsech kopii
pracovnich pozic. Kontrola se provadi i v quiescenci, aby `stop` reagoval
behem taktickych vymen.

Vysledky testu, sanitizeru a orientacniho srovnani jsou v
[tests/vysledky/2026-10-01-uci](tests/vysledky/2026-10-01-uci/README.md).
Kratky benchmark ukazuje smiseny vliv protitahu podle poctu pracovniku;
nejde o prokazany narust Elo ani univerzalni zrychleni.
