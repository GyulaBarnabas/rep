# A program függvényei

Ez a dokumentum a [hazi.c](./hazi.c) függvényeit foglalja össze. A függvények
az alábbi sorrendben segítik a program működését: adatkezelés, fájlbeolvasás,
útvonalkeresés, eredménykiírás és főprogram.

## Szöveg és bemenet kezelése

### `trim(char *text)`

Eltávolítja a szöveg elejéről és végéről a szóközöket és más whitespace
karaktereket. Az eredeti szöveget módosítja, és az első nem whitespace karakter
címét adja vissza.

### `makeUppercase(char *text)`

A megadott szöveget helyben nagybetűssé alakítja. A program ezt a városnevek
egységes összehasonlítására használja.

### `copyText(char *to, int size, const char *from)`

Biztonságosan átmásolja a szöveget a célpufferbe, ha az elfér a megadott méretben
a lezáró `'\0'` karakterrel együtt.

- Visszatérési érték: `1`, ha sikerült; `0`, ha a szöveg túl hosszú.

### `readTime(const char *text, char separator, int *hour, int *minute)`

Ellenőrzi az öt karakteres időformátumot, például `07:30` vagy `07 30`.
Az elválasztó karaktert a `separator` paraméter adja meg. Siker esetén az órát
és a percet a két kimeneti paraméterbe írja.

- Visszatérési érték: `1`, ha az idő helyes és 00:00–23:59 közé esik; egyébként
  `0`.
- A járatfájl feldolgozásakor `':'`, a felhasználói kezdési időnél `' '` az
  elválasztó.

### `readNumber(const char *text, long long *number)`

Szöveget egész számmá alakít. Akkor sikeres, ha a teljes szöveg egy számot
tartalmaz, és a számot beírja a `number` változóba.

- Visszatérési érték: `1` siker esetén, `0` hibás formátumnál.

### `readLine(const char *question, char *text, int size)`

Kiírja a kérdést, beolvas egy sort, majd eltávolítja a sorvégi whitespace
karaktereket.

- Visszatérési érték: `1`, ha sikerült beolvasni; `0`, ha a bemenet véget ért,
  vagy a sor nem fért el a pufferben.

## Városok és járatok kezelése

### `findCity(const char *name)`

Végigkeresi a városok láncolt listáját a megadott név alapján.

- Visszatérési érték: a megtalált `City` elem címe, vagy `NULL`, ha nincs ilyen
  város.

### `getCity(const char *name)`

Megkeresi a várost. Ha még nem létezik, lefoglal egy új `City` elemet, sorszámot
ad neki, és a városlista végére fűzi.

- Visszatérési érték: a város címe; `NULL`, ha nem sikerült létrehozni.

### `addFlight(City *from, City *to, ...)`

Létrehoz egy járatelemet a megadott adatokkal, majd az indulási város járatlistája
végére fűzi. A járat a célvárosra mutat, így az útvonal egyirányú.

- Visszatérési érték: `1`, ha sikerült hozzáadni; `0`, ha nem sikerült
  memóriát foglalni vagy valamelyik szöveges adat túl hosszú.

### `freeCities(void)`

Felszabadítja az összes várost és a hozzájuk tartozó járatokat. A globális
listaadatokat is alaphelyzetbe állítja.

### `loadFlights(const char *fileName)`

Megnyitja és soronként feldolgozza a járatfájlt. A pontosvesszőknél nyolc
mezőre bontja a sort, ellenőrzi a kötelező adatokat, létrehozza vagy megkeresi
a városokat, majd hozzáadja a járatot. Az üres és megjegyzésként használt
(`#` karakterrel kezdődő) sorokat átugorja; a hibás adatsorokat jelzi és
kihagyja.

- Visszatérési érték: `1`, ha a fájl sikeresen feldolgozható; `0`, ha nem lehet
  megnyitni, vagy memóriahiba történik.

## Útvonalkeresés

### `nextDeparture(Flight *flight, long long earliestTime)`

Kiszámítja a járat következő napi indulását, amely nem korábbi a
`earliestTime` időpontnál. Az időpontok percekben vannak megadva a kezdőnaphoz
képest; ha a mai indulás már elmúlt, a függvény a következő napra lép.

- Visszatérési érték: a kiválasztott indulási idő percben.

### `newState(...)`

Létrehoz egy BFS-állapotot, eltárolja benne a várost, az előzményállapotot, a
járatot és az időpontokat. Az új elemet az összes lefoglalt állapotot nyilvántartó
lista elejére fűzi.

- Visszatérési érték: az új `State` címe; `NULL`, ha nem sikerült memóriát
  foglalni.

### `freeStates(State *state)`

Felszabadítja a `newState()` által nyilvántartott összes keresési állapotot.

### `findRoute(City *start, City *goal, long long startTime, PathPart **path)`

BFS-sel keresi meg az útvonalat. A BFS egy szintje egy felhasznált járatot jelent,
ezért a keresés először a legkevesebb járatot használó útvonalakat vizsgálja.
Azonos szinten városonként csak a legkorábbi érkezésű állapotot tartja meg.
Átszálláskor hozzáadja a kötelező 60 percet, majd a `nextDeparture()` segítségével
számolja ki a következő járat indulását.

Siker esetén a `State` előzményhivatkozásaiból indulási sorrendbe rendezi az
útvonalat, és a `path` kimeneti paraméterben adja vissza.

- Visszatérési érték: `1`, ha van útvonal; `0`, ha nincs; `-1`, ha memóriahiba
  történt.
- A visszaadott útvonalat a hívó a `freePath()` függvénnyel szabadítja fel.

### `freePath(PathPart *path)`

Felszabadítja a `findRoute()` által visszaadott útvonallista elemeit.

## Eredmény megjelenítése

### `printTime(long long minutes)`

Az abszolút, percben tárolt időt `óra:perc (nap +N)` alakban írja ki.

### `printDuration(long long minutes)`

Az időtartamot órában jeleníti meg. A félórás részt tizedes alakban írja ki
(például `150` perc esetén `2.5 ora`), más percmaradéknál az órát és a percet
külön jeleníti meg.

### `printRoute(City *start, City *goal, PathPart *path, long long startTime)`

Kiírja az útvonalat és a hozzá tartozó járatadatokat. Összesíti az átszállásokat,
a várakozásokat, a repülési időt, a teljes utazási időt és a jegyárakat.

## Főprogram

### `main(int argc, char *argv[])`

Alapértelmezésben a `jaratok.txt` fájlból tölti be az adatokat; parancssori
argumentummal másik fájlnév is megadható. Ezután megjeleníti a menüt, bekéri az
útvonalkeresés adatait, meghívja a `findRoute()` függvényt, kiírja az eredményt,
majd felszabadítja az ideiglenes adatokat. Kilépéskor a `freeCities()` függvényt
hívja meg.
