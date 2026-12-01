# A program adatszerkezetei

A program a repülőtereket és járatokat láncolt listákban tárolja. Az útvonal
keresésekor külön állapotokat hoz létre, a megtalált útvonalat pedig egy másik
listába rendezi.

## `City` – város

Egy csomópont a repülőjáratok irányított gráfjában.

| Mező | Jelentése |
|---|---|
| `name` | A város neve. Beolvasáskor nagybetűssé alakul. |
| `index` | Egyedi sorszám; ez alapján szerepel a BFS tömbjeiben. |
| `flights` | A városból induló járatok listájának első eleme. |
| `lastFlight` | A járatlista utolsó eleme, így az új járat a lista végére fűzhető. |
| `next` | A következő város a városok láncolt listájában. |

Minden város `City` eleme egy `Flight` listához kapcsolódik. A program a
`getCity()` függvényben hozza létre, a `freeCities()` függvényben szabadítja fel.

## `Flight` – járat

Egy irányított járatot tárol az indulási várostól az érkezési városig.

| Mező | Jelentése |
|---|---|
| `destination` | A járat célvárosára mutató hivatkozás. |
| `hour`, `minute` | A járat napi indulási ideje. |
| `duration` | A repülés hossza percben. |
| `price` | A jegy ára forintban. |
| `code` | A járatszám, például `BA867`. |
| `airline` | A légitársaság neve. |
| `plane` | A repülőgép típusa. |
| `next` | A következő járat ugyanannak az indulási városnak a listájában. |

A járatot az indulási város listája tartalmazza; visszafelé mutató lista nincs,
ezért a járatok irányítottak. A `destination` mutató a már létrehozott célvárosra
hivatkozik.

## `State` – keresési állapot

Egy BFS-útvonal egy pontját írja le: melyik városba jutott el a keresés, és
milyen járattal érkezett oda.

| Mező | Jelentése |
|---|---|
| `city` | Az állapothoz tartozó város. |
| `flight` | Az ide vezető járat; a kezdőállapotban `NULL`. |
| `previous` | Az útvonal előző keresési állapota. Ebből állítható vissza az út. |
| `departure`, `arrival` | Az adott járat indulási és érkezési ideje percekben, a kezdőnaphoz képest. |
| `nextAllocated` | A lefoglalt állapotokat nyilvántartó lista következő eleme. |

A `previous` és a `nextAllocated` más célt szolgál: az előbbi az útvonalat
kapcsolja össze, az utóbbi az összes lefoglalt állapot felszabadítását teszi
lehetővé.

## `PathPart` – útvonalszakasz

A sikeres keresés eredményének egy járatszakaszát tárolja.

| Mező | Jelentése |
|---|---|
| `from` | Az indulási város. |
| `flight` | A kiválasztott járat. |
| `departure`, `arrival` | A járat kiválasztott indulási és érkezési ideje. |
| `next` | A következő szakasz az útvonalban. |

A `findRoute()` a `State.previous` hivatkozásai alapján állítja össze a
`PathPart` listát indulástól érkezésig. A keresési állapotok felszabadítása után
ez a lista marad meg a kiíráshoz; a program a kiírás után a `freePath()`
függvénnyel szabadítja fel.

## Kapcsolatok áttekintése

```text
City
 ├── flights ──> Flight ── destination ──> City
 │                  └── next ──> Flight
 └── next ──> City

State
 ├── previous ──> State
 └── nextAllocated ──> State

PathPart
 ├── from ──> City
 ├── flight ──> Flight
 └── next ──> PathPart
```
