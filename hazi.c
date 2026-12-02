#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define LINE_SIZE 2048
#define NAME_SIZE 128
#define CODE_SIZE 64
#define AIRLINE_SIZE 128
#define PLANE_SIZE 128
#define MINUTES_IN_DAY 1440
#define CHANGE_TIME 60

typedef struct City City;
typedef struct Flight Flight;

struct Flight
{
    City *destination;
    int hour;
    int minute;
    int duration;
    long long price;
    char code[CODE_SIZE];
    char airline[AIRLINE_SIZE];
    char plane[PLANE_SIZE];
    Flight *next;
};

struct City
{
    char name[NAME_SIZE];
    int index;
    Flight *flights;
    Flight *lastFlight;
    City *next;
};

typedef struct State
{
    City *city;
    Flight *flight;
    struct State *previous;
    long long departure;
    long long arrival;
    struct State *nextAllocated;
} State;

typedef struct PathPart
{
    City *from;
    Flight *flight;
    long long departure;
    long long arrival;
    struct PathPart *next;
} PathPart;

City *cities = NULL;
City *lastCity = NULL;
int cityCount = 0;

// Trim-eli a beérkező szöveget, eltávolítva a szóközöket az elejéről és a végéről
char *trim(char *text)
{
    while (isspace((unsigned char)*text))
        text++;

    int length = (int)strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1]))
    {
        text[length - 1] = '\0';
        length--;
    }

    return text;
}

// Nagybetűssé alakítját a beérkező szöveget
void makeUppercase(char *text)
{
    while (*text)
    {
        *text = (char)toupper((unsigned char)*text);
        text++;
    }
}

// Másoló függvény
int copyText(char *to, int size, const char *from)
{
    if (strlen(from) >= (size_t)size)
        return 0;

    strcpy(to, from);
    return 1;
}

// A Beolvasott időt feldolgoza, ha a formátuma helyes
int readTime(const char *text, char separator, int *hour, int *minute)
{
    if (strlen(text) != 5 || text[2] != separator)
        return 0;

    if (!isdigit((unsigned char)text[0]) || // itt nézi meg hogy szam e a beolvasott karakterek
        !isdigit((unsigned char)text[1]) ||
        !isdigit((unsigned char)text[3]) ||
        !isdigit((unsigned char)text[4]))
        return 0;

    *hour = (text[0] - '0') * 10 + text[1] - '0';   // az óra kiolvasasa
    *minute = (text[3] - '0') * 10 + text[4] - '0'; // a perc kiolvasasa

    return *hour < 24 && *minute < 60; //
}

// Ellenőrzi és feldolgozza a számot tartalmazó szöveget
int readNumber(const char *text, long long *number)
{
    char *end;
    long long value = strtoll(text, &end, 10); // kiszedi a számot a szövegből a tízes számrendszerben

    if (text == end || *end != '\0')
        return 0;

    *number = value;
    return 1;
}

// Megkeresi a várost a láncolt városlistában
City *findCity(const char *name)
{
    City *city = cities;

    while (city != NULL)
    {
        if (strcmp(city->name, name) == 0)
            return city;

        city = city->next;
    }

    return NULL;
}

// Meglévő várost ad vissza, vagy létrehoz és hozzáad egy újat
City *getCity(const char *name)
{
    City *city = findCity(name); // Meg keresi a várost a listában
    if (city != NULL)            // van e olyna varos a listában
        return city;

    city = calloc(1, sizeof(City)); // Ha nincs akkor létrehoz egy új várost, calloc-ot használ mert lefoglalja a memóriát és nullázza az értékeket

    if (city == NULL)
        return NULL;

    if (!copyText(city->name, NAME_SIZE, name)) // Elmenti a város nevét a struktúrába
    {
        free(city);  // Felszabadítja az átmeneti város struktúrát túl hosszú név esetén
        return NULL; // A város létrehozása sikertelen
    }

    city->index = cityCount; // Megadja az új város sorszámát
    cityCount++;             // Eggyel növeli a városok számát

    if (lastCity == NULL) // Ellenőrzi, hogy ez az első város-e
        cities = city;    // Az első város lesz a városlista kezdőeleme
    else
        lastCity->next = city; // Az előző városhoz kapcsolja az új várost

    lastCity = city; // Az új város lesz a városlista utolsó eleme
    return city;     // Visszaadja a létrehozott városra mutató pointert
}

// Hozzáad egy új járatot a városhoz
int addFlight(City *from, City *to, int hour, int minute,
              const char *code, int duration, long long price,
              const char *airline, const char *plane)
{
    Flight *flight = calloc(1, sizeof(Flight)); // Lefoglalja egy járat struktúrájának memóriáját és kinullázza
    if (flight == NULL)                         // Ellenőrzi, hogy sikerült-e a memóriát lefoglalni
        return 0;

    flight->destination = to;    // Megadja a járat célvárosára mutató pointert
    flight->hour = hour;         // Elmenti az indulási órát
    flight->minute = minute;     // Elmenti az indulási percet
    flight->duration = duration; // Elmenti a menetidőt percben
    flight->price = price;       // Elmenti a jegy árát

    if (!copyText(flight->code, CODE_SIZE, code) ||          // Átmásolja a járatszámot
        !copyText(flight->airline, AIRLINE_SIZE, airline) || // Átmásolja a légitársaság nevét
        !copyText(flight->plane, PLANE_SIZE, plane))         // Átmásolja a repülőgéptípust
    {
        free(flight);
        return 0; 
    }

    if (from->lastFlight == NULL) // Ellenőrzi hogy az indulási város első járata e
        from->flights = flight;   // Az új járat lesz a város járatlistájának első eleme
    else
        from->lastFlight->next = flight; // A korábbi utolsó járathoz kapcsolja az új járatot

    from->lastFlight = flight; // Az új járat lesz a város járatlistájának utolsó eleme
    return 1;
}

// Felszabadítja az összes várost, járatot és a hozzájuk tartozó memóriát.
void freeCities(void)
{
    City *city = cities;

    while (city != NULL)
    {
        Flight *flight = city->flights;
        while (flight != NULL)
        {
            Flight *nextFlight = flight->next;
            free(flight);
            flight = nextFlight;
        }

        City *nextCity = city->next;
        free(city);
        city = nextCity;
    }

    cities = NULL;
    lastCity = NULL;
    cityCount = 0;
}

// Beolvassa a fájl járatait, majd felépíti a város- és járatlistát.
int loadFlights(const char *fileName)
{
    FILE *file = fopen(fileName, "r");
    if (file == NULL)
    {
        printf("Nem sikerult megnyitni a fajlt: %s\n", fileName);
        return 0;
    }

    char line[LINE_SIZE];
    int lineNumber = 0;
    int loaded = 0;

    // Soronként beolvassa és feldolgozza a fájl tartalmát.
    while (fscanf(file, " %2047[^\n]%*c", line) == 1)
    {
        lineNumber++;

        // Ha a szöveges mező maximális szélességig telt, a maradék sort kihagyjuk.
        if (strlen(line) == LINE_SIZE - 1)
        {
            int character;
            while ((character = fgetc(file)) != '\n' && character != EOF)
            {
            }

            printf("Tul hosszu sor a(z) %d. sorban, kihagyom.\n", lineNumber);
            continue;
        }

        
        char *text = trim(line);
        if (*text == '\0' || *text == '#')
            continue;

        // Szétválasztja a pontosvesszővel elválasztott mezőket.
        char *fields[8];
        int fieldCount = 1;
        fields[0] = text;

        for (char *p = text; *p != '\0'; p++)
        {
            if (*p == ';')
            {
                *p = '\0';
                if (fieldCount == 8)
                {
                    fieldCount++;
                    break;
                }

                fields[fieldCount] = p + 1;
                fieldCount++;
            }
        }

       

        // Mindegyik mező széleit megtisztítja a felesleges szóközektől.
        for (int i = 0; i < 8; i++)
            fields[i] = trim(fields[i]);

        // Egységesíti a városnevek formáját nagybetűssé alakítással.
        makeUppercase(fields[0]);
        makeUppercase(fields[1]);

        int hour;
        int minute;
        long long duration;
        long long price;

        // Ellenőrzi a szöveghosszokat, az időt, az értékeket és a kötelező mezőket.
        if (strlen(fields[0]) >= NAME_SIZE ||
            strlen(fields[1]) >= NAME_SIZE ||
            strlen(fields[3]) >= CODE_SIZE ||
            strlen(fields[6]) >= AIRLINE_SIZE ||
            strlen(fields[7]) >= PLANE_SIZE ||
            fields[0][0] == '\0' || fields[1][0] == '\0' ||
            fields[3][0] == '\0' || fields[6][0] == '\0' ||
            fields[7][0] == '\0' ||
            !readTime(fields[2], ':', &hour, &minute) ||
            !readNumber(fields[4], &duration) ||
            !readNumber(fields[5], &price) ||
            duration < 1 || duration > INT_MAX || price < 0)
        {
            printf("Hibas adat a %d. sorban.\n", lineNumber);
            continue;
        }

        // Megkeresi vagy létrehozza a kiindulási és célvárost.
        City *from = getCity(fields[0]);
        City *to = getCity(fields[1]);

        // Memóriahiba vagy sikertelen járathozzáadás esetén megszakítja a beolvasást
        if (from == NULL || to == NULL ||
            !addFlight(from, to, hour, minute, fields[3],
                       (int)duration, price, fields[6], fields[7]))
        {
            printf("Nem sikerult memoriat foglalni.\n");
            fclose(file);
            return 0;
        }

        loaded++;
    }

    // Bezárja a fájlt, és sikeresen beolvasott járatok számával tér vissza
    fclose(file);
    printf("%d jarat beolvasva.\n", loaded);
    return 1;
}

// Kiszámítja a járat következő indulási időpontját az adott pillanathoz képest
long long nextDeparture(Flight *flight, long long earliestTime)
{
    // A járat napi indulási idejét percekre alakítja
    long long timeToday = flight->hour * 60LL + flight->minute;

    // Meghatározza, hogy az utazás melyik napján vagyunk
    long long day = earliestTime / MINUTES_IN_DAY;

    // A járat indulási idejét az aktuális naphoz helyezi
    long long departure = day * MINUTES_IN_DAY + timeToday;

    // Ha az indulás már elmúlt ugyanezt az időt a következő napon veszi figyelembe
    if (departure < earliestTime)
        departure += MINUTES_IN_DAY;

    return departure;
}

// Új útkeresési állapotot hoz létre, és felveszi a felszabadítandó állapotok közé
State *newState(State **allStates, City *city, State *previous,
                Flight *flight, long long departure, long long arrival)
{
    // Lefoglalja az útkeresési állapothoz szükséges memóriát
    State *state = malloc(sizeof(State));
    if (state == NULL)
        return NULL;

    // Elmenti az állapot városát, előző lépését és a használt járatot
    state->city = city;
    state->previous = previous;
    state->flight = flight;

    // Rögzíti az indulási és érkezési időt
    state->departure = departure;
    state->arrival = arrival;

    // Az új állapotot a későbbi felszabadításhoz tartott lánc elejére illeszti
    state->nextAllocated = *allStates;
    *allStates = state;

    return state;
}

// Felszabadítja az útkeresés során lefoglalt összes állapotot
void freeStates(State *state)
{
    while (state != NULL)
    {
        State *next = state->nextAllocated;
        free(state);
        state = next;
    }
}

// Felszabadítja a megtalált útvonal elemeit.
void freePath(PathPart *path)
{
    while (path != NULL)
    {
        PathPart *next = path->next;
        free(path);
        path = next;
    }
}

// Szintekre bontva megkeresi a legkorábbi érkezést biztosító útvonalat
int bfs(City *start, City *goal, long long startTime, PathPart **path)
{
    *path = NULL;

    State **current = calloc(cityCount, sizeof(State *));
    State **next = calloc(cityCount, sizeof(State *));
    State *allStates = NULL;

    // Ha nem sikerült az egyik lefoglalása, hibát jelezünk
    if (current == NULL || next == NULL)
    {
        free(current);
        free(next);
        return -1;
    }

    // Létrehozzuk a kezdőállapotot a megadott indulási időponttal
    State *first = newState(&allStates, start, NULL, NULL, startTime, startTime);
    if (first == NULL)
    {
        free(current);
        free(next);
        return -1;
    }

    // A kezdővárost beállítjuk a jelenlegi szint táblájában
    current[start->index] = first;
    State *result = NULL;

    // Szintenként terjesztjük a keresést: minden lépés egy új járatot jelent
    for (int level = 1; level < cityCount; level++)
    {
        memset(next, 0, cityCount * sizeof(State *));
        int any = 0;

        // Végignézzük az összes város jelenlegi legjobb állapotát
        for (int i = 0; i < cityCount; i++)
        {
            State *state = current[i];
            if (state == NULL)
                continue;

            // Minden induló járatot megvizsgálunk az aktuális városból
            Flight *flight = state->city->flights;
            while (flight != NULL)
            {
                // Átszállás előtt hozzáadjuk az átszállási várakozást
                long long earliestTime = state->arrival;
                if (state != first)
                    earliestTime += CHANGE_TIME;

                long long departure = nextDeparture(flight, earliestTime);
                long long arrival = departure + flight->duration;
                int destinationIndex = flight->destination->index;

                // Csak akkor cserélünk állapotot, ha a korábbi érkezést ad a célvárosba
                if (next[destinationIndex] == NULL ||
                    arrival < next[destinationIndex]->arrival)
                {
                    State *newOne = newState(&allStates, flight->destination,
                                             state, flight, departure, arrival);
                    if (newOne == NULL)
                    {
                        free(current);
                        free(next);
                        freeStates(allStates);
                        return -1;
                    }

                    next[destinationIndex] = newOne;
                    any = 1;
                }

                flight = flight->next;
            }
        }

        // Ha a cél elérhető ezen a szinten, ezt az útvonalat választjuk
        if (next[goal->index] != NULL)
        {
            result = next[goal->index];
            break;
        }

        // Nincs több új állapot, ezért az útkeresés nem folytatható
        if (!any)
            break;

        // Felcseréljük a táblákat, hogy a következő szint új lépéseket kezdjen
        State **temporary = current;
        current = next;
        next = temporary;
    }

    // A találat állapotából visszafelé felépítjük a tényleges útvonalat
    if (result != NULL)
    {
        State *state = result;

        while (state->previous != NULL)
        {
            PathPart *part = malloc(sizeof(PathPart));
            // Útvonalelem foglalása sikertelen, ezért felszabadítunk és hibát jelezünk
            if (part == NULL)
            {
                freePath(*path);
                *path = NULL;
                free(current);
                free(next);
                freeStates(allStates);
                return -1;
            }

            part->from = state->previous->city;
            part->flight = state->flight;
            part->departure = state->departure;
            part->arrival = state->arrival;
            part->next = *path;
            *path = part;
            state = state->previous;
        }
    }

    free(current);
    free(next);
    freeStates(allStates);

    // A cél nem volt elérhető, vagy sikeres útvonalat találtunk.
    if (result == NULL)
        return 0;

    return 1;
}

// Időtartamot órában, percben és napeltolódásban ír ki
void printTime(long long minutes)
{
    printf("%02lld:%02lld (nap +%lld)",
           (minutes % MINUTES_IN_DAY) / 60,
           minutes % 60,
           minutes / MINUTES_IN_DAY);
}

// Percben megadott időtartamot emberi olvasásra alkalmas formában ír ki
void printDuration(long long minutes)
{
    long long hours = minutes / 60;
    long long extraMinutes = minutes % 60;

    if (extraMinutes == 0)
        printf("%lld ora", hours);
    else if (extraMinutes == 30)
        printf("%lld.5 ora", hours);
    else
        printf("%lld ora %lld perc", hours, extraMinutes);
}

// Kiírja a teljes útvonalat, az átállásokat, az árakat és az időadatokat.
void printRoute(City *start, City *goal, PathPart *path, long long startTime)
{
    int flightCount = 0;
    long long totalPrice = 0;
    long long totalFlightTime = 0;
    long long lastArrival = startTime;
    long long previousArrival = startTime;

    printf("\nTALALT UTVONAL (%s -> %s):\n", start->name, goal->name);
    printf("\nIndulas: %s\n", start->name);
    printf("Erkezes: %s\n", goal->name);

    // Megszámolja, hány járatból áll az útvonal
    for (PathPart *part = path; part != NULL; part = part->next)
        flightCount++;

    // Egy járat esetén közvetlen, több járat esetén átállások szerint írja ki
    if (flightCount == 1)
        printf("Atallasok szama: Kozvetlen jarat\n");
    else
        printf("Atallasok szama: %d\n", flightCount - 1);

    puts("-----------------------------------------------------------------------");

    // Soronként kiírja az útvonal minden járatának adatait
    for (PathPart *part = path; part != NULL; part = part->next)
    {
        Flight *flight = part->flight;

        printf("A jarat adatai (%s -> %s):\n",
               part->from->name, flight->destination->name);
        printf(" Legitarsasag: %s, Jaratszam: %s\n",
               flight->airline, flight->code);
        printf(" Repulogep tipusa: %s\n", flight->plane);
        printf(" Indulasi idopont: ");
        printTime(part->departure);
        printf("\n Erkezesi idopont: ");
        printTime(part->arrival);
        printf("\n Varakozasi ido: %lld perc\n", part->departure - previousArrival);
        printf(" Menetido: ");
        printDuration(flight->duration);
        printf("\n Jegyar: %lld Ft\n", flight->price);
        puts("-----------------------------------------------------------------------");

        // Hozzáadja az aktuális járat menetidejét és árát a végösszeghez
        totalFlightTime += flight->duration;
        totalPrice += flight->price;
        previousArrival = part->arrival;
        lastArrival = part->arrival;
    }

    // Kiírja a repülési időt, teljes utazási időt és teljes költséget
    printf("Teljes repulesi ido: ");
    printDuration(totalFlightTime);
    printf("\nTeljes utazasi ido: ");
    printDuration(lastArrival - startTime);
    printf("\nTeljes koltseg: %lld Ft\n", totalPrice);
}

// Kérdést ír ki, majd egy sort beolvas és ellenőrzött formára tisztít
int readLine(const char *question, char *text, int size)
{
    printf("%s", question);

    char format[32];
    snprintf(format, sizeof(format), " %%%d[^\\n]", size - 1);

    if (scanf(format, text) != 1)
        return 0;

    // Kitörli a sor maradékát, így az új beolvasás nem ragad fenn az előző sorból.
    int character;
    while ((character = getchar()) != '\n' && character != EOF)
    {
    }

    char *cleanText = trim(text);
    if (cleanText != text)
        memmove(text, cleanText, strlen(cleanText) + 1);

    return 1;
}


int main(int argc, char *argv[])
{
    const char *fileName = "jaratok.txt";
    if (argc > 1)
        fileName = argv[1];

    if (!loadFlights(fileName))
    {
        freeCities();
        return 1;
    }

    char choice[32];
    char startName[NAME_SIZE];
    char goalName[NAME_SIZE];
    char timeText[32];

    while (1)
    {
        printf("\n1. Utvonal keresese\n");
        printf("2. Kilepes\n");

        if (!readLine("Valasztas: ", choice, sizeof(choice)))
            break;

        if (strcmp(choice, "2") == 0)
            break;

        if (strcmp(choice, "1") != 0)
        {
            printf("Hibas menupont.\n");
            continue;
        }

        if (!readLine("Indulasi varos: ", startName, sizeof(startName)) ||
            !readLine("Celvaros: ", goalName, sizeof(goalName)))
        {
            printf("Tul hosszu vagy ervenytelen bemenet.\n");
            continue;
        }

        makeUppercase(startName);
        makeUppercase(goalName);

        City *start = findCity(startName);
        City *goal = findCity(goalName);

        if (start == NULL || goal == NULL)
        {
            printf("Az egyik varos nem szerepel az adatok kozott.\n");
            continue;
        }

        if (start == goal)
        {
            printf("Az indulasi es celvaros nem lehet ugyanaz.\n");
            continue;
        }

        if (!readLine("Utazas kezdete (ORA PERC): ", timeText, sizeof(timeText)))
        {
            printf("Hibas bemenet.\n");
            continue;
        }

        int hour;
        int minute;
        if (!readTime(timeText, ' ', &hour, &minute))
        {
            printf("Hibas idopont. Pelda: 06 20\n");
            continue;
        }

        long long startTime = hour * 60LL + minute;
        PathPart *path = NULL;
        int answer = bfs(start, goal, startTime, &path);

        if (answer == -1)
        {
            printf("Nem sikerult memoriat foglalni.\n");
            break;
        }
        else if (answer == 0)
        {
            printf("Nincs utvonal a ket varos kozott.\n");
        }
        else
        {
            printRoute(start, goal, path, startTime);
            freePath(path);
        }

        printf("\nNyomj ENTER-t a folytatashoz...");
        scanf("%*c");
    }

    freeCities();
    return 0;
}
