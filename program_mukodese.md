# A repülőjárat-tervező program működése

Ez a dokumentum a program teljes működését mutatja be a bemeneti fájl
beolvasásától az útvonal kiírásáig. A C-forráskód a [hazi.c](./hazi.c), az
adatszerkezetek leírása a [structok.md](./structok.md), a függvények rövid
ismertetése pedig a [fuggvenyek.md](./fuggvenyek.md) fájlban található.

## A program célja

A program egy szöveges fájlból beolvassa a repülőjáratokat, majd a felhasználó
által megadott indulási város, célváros és kezdési idő alapján útvonalat keres.
Elsőként a legkevesebb járatból álló útvonalat választja. Ha ugyanannyi
járattal több lehetőség is van, a legkorábbi célba érkezést választja.

A járatok irányítottak: egy A városból B városba tartó járat nem jelenti azt,
hogy B-ből A-ba is van járat.

## Bemenetek

### Járatokat tartalmazó fájl

Alapértelmezésben a program a `jaratok.txt` fájlt olvassa. Másik fájlnév
parancssori argumentumként adható meg. Minden járat külön sorban, pontosvesszővel
elválasztott nyolc mezővel szerepel:

```text
indulási város; érkezési város; indulási idő; járatszám; menetidő percben; jegyár; légitársaság; repülőgép típusa
```

Például:

```text
BUDAPEST; LONDON; 07:30; BA867; 150; 40000; British Airways; Airbus A320
```

A fájlban az idő formátuma `HH:MM`. A városneveket a program nagybetűssé alakítja,
így például a `Budapest` és a `BUDAPEST` azonos városnak számít. Az üres és
`#` karakterrel kezdődő sorokat átugorja. A hibás sorokat jelzi, majd kihagyja.

### Felhasználói adatok

Menüből az útvonalkeresés kiválasztása után a program bekéri az indulási és
célvárost, majd az utazás kezdési idejét. A bekért idő formátuma szóközzel
elválasztott óra és perc:

```text
HH MM
```

Például `06 00`. Az időnek 00:00 és 23:59 közé kell esnie. Mindkét városnak
szerepelnie kell a járatfájlban.

## A program futásának menete

1. A `main()` kiválasztja a bemeneti fájl nevét, és meghívja a `loadFlights()`
   függvényt.
2. A `loadFlights()` beolvassa és ellenőrzi a sorokat. A hiányzó városokat
   létrehozza, a járatokat az indulási város járatlistájához fűzi.
3. A program megjeleníti a menüt. A felhasználó útvonalat kereshet vagy kiléphet.
4. Kereséskor a program ellenőrzi a városneveket és az időt. Ismeretlen város,
   azonos indulási és célváros, illetve hibás idő esetén üzenetet ír ki.
5. A `findRoute()` megkeresi az útvonalat.
6. Siker esetén a `printRoute()` kiírja a járatokat és az összesítéseket. A
   keresés végén a program felszabadítja az ideiglenes útvonalat.
7. Kilépéskor a `freeCities()` felszabadítja a városokat és az összes járatot.

## Hogyan működik az útvonalkeresés?

A `findRoute()` BFS-t, vagyis szélességi keresést végez. A keresés szintjei azt
jelentik, hány járatot használ az útvonal:

- az első szint az egy járatból álló útvonalakat vizsgálja;
- a második szint a két járatból állókat;
- a következő szintek eggyel több járatot tartalmaznak.

Ezért amikor egy szinten elérhető a célváros, a program tudja, hogy az eddigi
útvonalak közül ez használja a legkevesebb járatot.

A BFS két tömböt használ. A `current` az aktuális szint városainak legjobb
állapotait, a `next` pedig a következő szint lehetséges állapotait tárolja.
Egy adott szinten és városban csak a legkorábbi érkezésű állapot marad meg.
Ha később ugyanoda egy korábbi érkezésű útvonalat talál, lecseréli az addigit.
Azonos érkezési időnél az elsőként feldolgozott útvonal marad meg.

Minden állapot megőrzi az előző állapotára mutató hivatkozást. Amikor a cél
elérhető, ezekből a hivatkozásokból visszaállítható a teljes útvonal. A
visszaállított járatszakaszok `PathPart` láncolt listába kerülnek, indulási
sorrendben.

## A járatok időzítése

A program úgy kezeli, hogy minden járat naponta ugyanabban az időpontban indul.
Az indulási és érkezési időket a kezdőnaphoz viszonyított percekként számolja.

Az első járat nem indulhat a felhasználó által megadott kezdési idő előtt. Két
járat között legalább 60 percnek kell eltelnie. A `nextDeparture()` kiválasztja
az első napi indulást, amely elég későn van; ha az aznapi járat már elment,
akkor a következő napi indulást veszi figyelembe.

Például, ha egy utas 10:00-kor érkezik Londonba, a következő járatra legkorábbi
indulási időként 11:00 használható. Ha a Londonból induló járat 09:00-kor megy,
az utas másnap 09:00-kor tud felszállni.

## Az eredmény kiírása

A `printRoute()` az útvonal egészéről kiírja:

- az indulási és célvárost;
- az átszállások számát vagy azt, hogy közvetlen járatról van szó;
- minden járat légitársaságát, járatszámát és repülőgéptípusát;
- a járat indulási és érkezési idejét, a kezdőnaphoz viszonyított nap számmal;
- az indulás előtti, illetve az átszálláskor szükséges várakozást;
- a járatonkénti menetidőt és jegyárat;
- a teljes repülési időt, a teljes utazási időt és a jegyek összköltségét.

A teljes repülési idő a járatok menetidejének összege. A teljes utazási idő az
utolsó érkezés és a felhasználó által megadott kezdési idő különbsége, ezért a
várakozási időket is tartalmazza.

## Példa

A bemeneti fájlban szerepel:

```text
BUDAPEST; LONDON; 07:30; BA867; 150; 40000; British Airways; Airbus A320
LONDON; NEW YORK; 09:00; BA177; 450; 190000; British Airways; Boeing 777
```

Ha a felhasználó BUDAPEST és NEW YORK között `06 00` kezdési idővel keres:

1. A BA867 07:30-kor indul, tehát a kezdési idő után elérhető. 10:00-kor ér
   Londonba.
2. A Londonból 09:00-kor induló BA177 aznap már elment. A 60 perces
   átszállási idővel számolva is a következő napi, 09:00-s járat a legkorábbi
   lehetőség.
3. A BA177 16:30-kor érkezik New Yorkba.
4. Az útvonal két járatból és egy átszállásból áll. A teljes repülési idő
   600 perc (10 óra), a jegyek összköltsége 230000 Ft.

## Memória felszabadítása

A városok és járatok a teljes program futása alatt megmaradnak, ezért kilépéskor
a `freeCities()` szabadítja fel őket. A BFS közben létrehozott `State` elemeket
a keresés végén a `freeStates()` szabadítja fel. A megtalált útvonal külön
`PathPart` listája a kiírás után a `freePath()` segítségével szabadul fel.
