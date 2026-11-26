# Pilot razeni vymen

Srovnani reference (`razeniVymen=false`) a kandidata (`true`). Oba maji
zapnute PVS a rychlou quiescence, vychozi hodnoty figurek a vahy.

Vysledek kandidata: **17 vyher, 10 proher, 12 remiz, 1 nedohrano**.
Z 19 uplnych paru skore 57.89 %, konzervativni 95% interval 26.74–89.05 %.
Herni podminka nebyla splnena, SEE zustava vypnute ve vychozim nastaveni.
Taktika: 24/24 v obou nastavenich pri hloubce 4 i 250 ms, bez regrese
a bez rozdilu skore v pevne hloubce. Funkcni testy i sanitizery prosly.

- `konfigurace.json`: prikazy, prepinace, verze prekladace, zakladni revize
  a SHA-256 zdrojovych souboru, vstupnich sad a spustenych binarnich souboru.
  Revize sama nepopisuje necommitnute upravy; rozhodujici jsou otisky.
- `testy.log`, `sanitizery.log`: funkcni testy vcetne perft a ASan/UBSan/LSan.
- `taktika.csv`, `taktika.log`: 24 pozic, hloubka 4 a samostatny limit 250 ms.
- `benchmark-reference.csv`, `benchmark-vymeny.csv`: tri opakovani v hloubce 4.
- `souboj.csv`, `souboj.log`: 40 partii z 20 pevnych zahajeni, 50 ms/tah,
  limit 240 polotahu po zahajeni, jedno vlakno, bez knihy.
- `navratove-kody.json`: navratove kody jednotlivych programu.

Merene programy bezely postupne, az po dokonceni funkcnich testu a
sanitizeru. Radky zacinajici `#` v souboji obsahuji
konfiguraci a souhrn; pri cteni CSV se preskakuji. `zacatek` obsahuje
FEN a legalni zahajeni, `tah` jednotlive metriky, `konec` vysledek, konecny
FEN a uplny zapis tahu od zahajeni. Nedohrane partie nejsou remizy.

Pro opakovani nejprve sestavit programy:

```sh
make release build/release/test_sachy build/release/taktika \
  build/release/benchmark build/release/ladeni
```

Potom pouzit prikazy z konfigurace; nove mereni ulozit do vlastniho adresare. Casove
vysledky a partie mohou kolisat i se stejnym seedem. Metodika a podminky
zapnuti jsou v [HODNOCENI.md](../../../HODNOCENI.md).

<!-- README mascot -->
<p align="center">
  <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">
    <img src="https://upload.wikimedia.org/wikipedia/commons/thumb/a/a1/Cute-girl.svg/500px-Cute-girl.svg.png" alt="Anime girl with a tablet" width="220">
  </a>
  <br>
  <sub>Art by <a href="https://commons.wikimedia.org/wiki/File:Cute-girl.svg">bogdan</a> · <a href="https://creativecommons.org/publicdomain/zero/1.0/">CC0</a></sub>
</p>
