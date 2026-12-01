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

void makeUppercase(char *text)
{
    while (*text)
    {
        *text = (char)toupper((unsigned char)*text);
        text++;
    }
}

int copyText(char *to, int size, const char *from)
{
    if (strlen(from) >= (size_t)size)
        return 0;

    strcpy(to, from);
    return 1;
}

int readTime(const char *text, char separator, int *hour, int *minute)
{
    if (strlen(text) != 5 || text[2] != separator)
        return 0;

    if (!isdigit((unsigned char)text[0]) ||
        !isdigit((unsigned char)text[1]) ||
        !isdigit((unsigned char)text[3]) ||
        !isdigit((unsigned char)text[4]))
        return 0;

    *hour = (text[0] - '0') * 10 + text[1] - '0';
    *minute = (text[3] - '0') * 10 + text[4] - '0';

    return *hour < 24 && *minute < 60;
}

int readNumber(const char *text, long long *number)
{
    char *end;
    long long value = strtoll(text, &end, 10);

    if (text == end || *end != '\0')
        return 0;

    *number = value;
    return 1;
}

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

City *getCity(const char *name)
{
    City *city = findCity(name);
    if (city != NULL)
        return city;

    city = calloc(1, sizeof(City));
    if (city == NULL)
        return NULL;

    if (!copyText(city->name, NAME_SIZE, name))
    {
        free(city);
        return NULL;
    }

    city->index = cityCount;
    cityCount++;

    if (lastCity == NULL)
        cities = city;
    else
        lastCity->next = city;

    lastCity = city;
    return city;
}

int addFlight(City *from, City *to, int hour, int minute,
              const char *code, int duration, long long price,
              const char *airline, const char *plane)
{
    Flight *flight = calloc(1, sizeof(Flight));
    if (flight == NULL)
        return 0;

    flight->destination = to;
    flight->hour = hour;
    flight->minute = minute;
    flight->duration = duration;
    flight->price = price;

    if (!copyText(flight->code, CODE_SIZE, code) ||
        !copyText(flight->airline, AIRLINE_SIZE, airline) ||
        !copyText(flight->plane, PLANE_SIZE, plane))
    {
        free(flight);
        return 0;
    }

    if (from->lastFlight == NULL)
        from->flights = flight;
    else
        from->lastFlight->next = flight;

    from->lastFlight = flight;
    return 1;
}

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

    while (fgets(line, sizeof(line), file) != NULL)
    {
        lineNumber++;

        if (strchr(line, '\n') == NULL && !feof(file))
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

        if (fieldCount != 8)
        {
            printf("Hibas mezoszam a(z) %d. sorban, kihagyom.\n", lineNumber);
            continue;
        }

        for (int i = 0; i < 8; i++)
            fields[i] = trim(fields[i]);

        makeUppercase(fields[0]);
        makeUppercase(fields[1]);

        int hour;
        int minute;
        long long duration;
        long long price;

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
            printf("Hibas adat a(z) %d. sorban, kihagyom.\n", lineNumber);
            continue;
        }

        City *from = getCity(fields[0]);
        City *to = getCity(fields[1]);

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

    fclose(file);
    printf("%d jarat beolvasva.\n", loaded);
    return 1;
}

long long nextDeparture(Flight *flight, long long earliestTime)
{
    long long timeToday = flight->hour * 60LL + flight->minute;
    long long day = earliestTime / MINUTES_IN_DAY;
    long long departure = day * MINUTES_IN_DAY + timeToday;

    if (departure < earliestTime)
        departure += MINUTES_IN_DAY;

    return departure;
}

State *newState(State **allStates, City *city, State *previous,
                Flight *flight, long long departure, long long arrival)
{
    State *state = malloc(sizeof(State));
    if (state == NULL)
        return NULL;

    state->city = city;
    state->previous = previous;
    state->flight = flight;
    state->departure = departure;
    state->arrival = arrival;
    state->nextAllocated = *allStates;
    *allStates = state;

    return state;
}

void freeStates(State *state)
{
    while (state != NULL)
    {
        State *next = state->nextAllocated;
        free(state);
        state = next;
    }
}

void freePath(PathPart *path)
{
    while (path != NULL)
    {
        PathPart *next = path->next;
        free(path);
        path = next;
    }
}

int findRoute(City *start, City *goal, long long startTime, PathPart **path)
{
    *path = NULL;

    State **current = calloc(cityCount, sizeof(State *));
    State **next = calloc(cityCount, sizeof(State *));
    State *allStates = NULL;

    if (current == NULL || next == NULL)
    {
        free(current);
        free(next);
        return -1;
    }

    State *first = newState(&allStates, start, NULL, NULL, startTime, startTime);
    if (first == NULL)
    {
        free(current);
        free(next);
        return -1;
    }

    current[start->index] = first;
    State *result = NULL;

    for (int level = 1; level < cityCount; level++)
    {
        memset(next, 0, cityCount * sizeof(State *));
        int any = 0;

        for (int i = 0; i < cityCount; i++)
        {
            State *state = current[i];
            if (state == NULL)
                continue;

            Flight *flight = state->city->flights;
            while (flight != NULL)
            {
                long long earliestTime = state->arrival;
                if (state != first)
                    earliestTime += CHANGE_TIME;

                long long departure = nextDeparture(flight, earliestTime);
                long long arrival = departure + flight->duration;
                int destinationIndex = flight->destination->index;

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

        if (next[goal->index] != NULL)
        {
            result = next[goal->index];
            break;
        }

        if (!any)
            break;

        State **temporary = current;
        current = next;
        next = temporary;
    }

    if (result != NULL)
    {
        State *state = result;

        while (state->previous != NULL)
        {
            PathPart *part = malloc(sizeof(PathPart));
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

    if (result == NULL)
        return 0;

    return 1;
}

void printTime(long long minutes)
{
    printf("%02lld:%02lld (nap +%lld)",
           (minutes % MINUTES_IN_DAY) / 60,
           minutes % 60,
           minutes / MINUTES_IN_DAY);
}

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

    for (PathPart *part = path; part != NULL; part = part->next)
        flightCount++;

    if (flightCount == 1)
        printf("Atallasok szama: Kozvetlen jarat\n");
    else
        printf("Atallasok szama: %d\n", flightCount - 1);

    puts("-----------------------------------------------------------------------");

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

        totalFlightTime += flight->duration;
        totalPrice += flight->price;
        previousArrival = part->arrival;
        lastArrival = part->arrival;
    }

    printf("Teljes repulesi ido: ");
    printDuration(totalFlightTime);
    printf("\nTeljes utazasi ido: ");
    printDuration(lastArrival - startTime);
    printf("\nTeljes koltseg: %lld Ft\n", totalPrice);
}

int readLine(const char *question, char *text, int size)
{
    printf("%s", question);

    if (fgets(text, size, stdin) == NULL)
        return 0;

    if (strchr(text, '\n') == NULL && !feof(stdin))
    {
        int character;
        while ((character = getchar()) != '\n' && character != EOF)
        {
        }
        return 0;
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
            printf("Az egyik varos nem szerepel az adatokban.\n");
            continue;
        }

        if (start == goal)
        {
            printf("Az indulasi es celvaros nem lehet ugyanaz.\n");
            continue;
        }

        if (!readLine("Utazas kezdete (HH MM): ", timeText, sizeof(timeText)))
        {
            printf("Hibas bemenet.\n");
            continue;
        }

        int hour;
        int minute;
        if (!readTime(timeText, ' ', &hour, &minute))
        {
            printf("Hibas idopont. Pelda: 06 00\n");
            continue;
        }

        long long startTime = hour * 60LL + minute;
        PathPart *path = NULL;
        int answer = findRoute(start, goal, startTime, &path);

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
        fgets(choice, sizeof(choice), stdin);
    }

    freeCities();
    return 0;
}
