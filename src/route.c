#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* External helpers */
int readString(const char *prompt, char *output, int size);
int readInteger(const char *prompt, int min, int max);
int readDouble(const char *prompt, double min, double max, double *out);
int splitCsvLine(char *line, char *fields[], int maxFields);
int writeCsvRow(FILE *fp, const char *fields[], int fieldCount);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
int isRouteReferencedByTrip(int routeId);

static int isSafeText(const char *str)
{
    return str != NULL && str[0] != '\0' &&
           strchr(str, '|') == NULL &&
           strchr(str, '\n') == NULL &&
           strchr(str, '\r') == NULL;
}

static int parseRouteId(const char *str, int *outId)
{
    char *endptr;
    long val = strtol(str, &endptr, 10);
    if (str[0] == '\0' || *endptr != '\0' || val < 1 || val > 2147483647L)
    {
        return 0;
    }
    *outId = (int)val;
    return 1;
}

static int getNextRouteId(void)
{
    FILE *fp = fopen("database/routes.csv", "r");
    char line[512];
    int maxId = 3000;

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[4];
        int id;
        if (splitCsvLine(line, fields, 4) == 4 && parseRouteId(fields[0], &id))
        {
            if (id > maxId)
            {
                maxId = id;
            }
        }
    }

    fclose(fp);
    return maxId + 1;
}

int getRouteById(
    int targetId,
    char *departure,
    size_t depSize,
    char *destination,
    size_t destSize,
    double *distanceKm)
{
    FILE *fp = fopen("database/routes.csv", "r");
    char line[512];

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[4];
        int id;
        if (splitCsvLine(line, fields, 4) == 4 && parseRouteId(fields[0], &id))
        {
            if (id == targetId)
            {
                if (departure != NULL && strlen(fields[1]) < depSize)
                    strcpy(departure, fields[1]);
                if (destination != NULL && strlen(fields[2]) < destSize)
                    strcpy(destination, fields[2]);
                if (distanceKm != NULL)
                    *distanceKm = atof(fields[3]);

                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

int routeExists(int routeId)
{
    return getRouteById(routeId, NULL, 0, NULL, 0, NULL) == 1;
}

void listRoutes(void)
{
    FILE *fp = fopen("database/routes.csv", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open routes database.\n");
        return;
    }

    printf("\n%-6s | %-20s | %-20s | %-12s\n",
           "ID", "DEPARTURE", "DESTINATION", "DISTANCE(KM)");
    printf("------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[4];
        if (splitCsvLine(line, fields, 4) == 4)
        {
            printf("%-6s | %-20.20s | %-20.20s | %-12s\n",
                   fields[0], fields[1], fields[2], fields[3]);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No routes found.\n");
    }

    fclose(fp);
}

void addRoute(void)
{
    char departure[100];
    char destination[100];
    double distanceKm;
    int id;
    FILE *fp;

    printf("\n========== ADD ROUTE ==========\n");

    if (!readString("Enter departure city/terminal: ", departure, sizeof(departure)) || !isSafeText(departure))
    {
        printf("Invalid departure.\n");
        return;
    }

    if (!readString("Enter destination city/terminal: ", destination, sizeof(destination)) || !isSafeText(destination))
    {
        printf("Invalid destination.\n");
        return;
    }

    if (strcmp(departure, destination) == 0)
    {
        printf("Error: Departure and destination cannot be the same.\n");
        return;
    }

    if (!readDouble("Enter distance in km (1.0 - 5000.0): ", 1.0, 5000.0, &distanceKm))
    {
        return;
    }

    id = getNextRouteId();
    if (id == -1)
    {
        printf("Error: Could not generate route ID.\n");
        return;
    }

    fp = fopen("database/routes.csv", "a");
    if (fp == NULL)
    {
        printf("Error: Could not open routes database.\n");
        return;
    }

    {
        char idStr[20], distStr[30];
        const char *row[4];
        snprintf(idStr, sizeof(idStr), "%d", id);
        snprintf(distStr, sizeof(distStr), "%.1f", distanceKm);
        row[0] = idStr;
        row[1] = departure;
        row[2] = destination;
        row[3] = distStr;

        if (!writeCsvRow(fp, row, 4))
        {
            fclose(fp);
            printf("Error: Failed to save route.\n");
            return;
        }
    }

    fclose(fp);
    printf("\nRoute added successfully! Route ID: %d\n", id);
}

void editRoute(void)
{
    int targetId;
    char departure[100];
    char destination[100];
    double distanceKm;
    FILE *fp;
    FILE *tmp;
    char line[512];
    int found = 0;

    listRoutes();
    targetId = readInteger("\nEnter Route ID to edit (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
    {
        return;
    }

    if (getRouteById(targetId, departure, sizeof(departure), destination, sizeof(destination), &distanceKm) != 1)
    {
        printf("Route ID %d not found.\n", targetId);
        return;
    }

    printf("\nEditing Route %d (%s -> %s, %.1f km)\n", targetId, departure, destination, distanceKm);

    if (!readString("Enter new departure: ", departure, sizeof(departure)) || !isSafeText(departure))
    {
        printf("Invalid departure.\n");
        return;
    }

    if (!readString("Enter new destination: ", destination, sizeof(destination)) || !isSafeText(destination))
    {
        printf("Invalid destination.\n");
        return;
    }

    if (strcmp(departure, destination) == 0)
    {
        printf("Error: Departure and destination cannot be the same.\n");
        return;
    }

    if (!readDouble("Enter new distance in km (1.0 - 5000.0): ", 1.0, 5000.0, &distanceKm))
    {
        return;
    }

    fp = fopen("database/routes.csv", "r");
    tmp = fopen("database/routes.tmp", "w");
    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/routes.tmp"); }
        printf("Error: Could not open routes database.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[4];
        int id;

        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 4) == 4 && parseRouteId(fields[0], &id) && id == targetId)
        {
            char idStr[20], distStr[30];
            const char *row[4];
            found = 1;
            snprintf(idStr, sizeof(idStr), "%d", targetId);
            snprintf(distStr, sizeof(distStr), "%.1f", distanceKm);
            row[0] = idStr;
            row[1] = departure;
            row[2] = destination;
            row[3] = distStr;
            if (!writeCsvRow(tmp, row, 4))
            {
                fclose(fp);
                fclose(tmp);
                remove("database/routes.tmp");
                printf("Error: Failed to update route.\n");
                return;
            }
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/routes.tmp", "database/routes.csv"))
    {
        remove("database/routes.tmp");
        printf("Error: Failed to update route.\n");
        return;
    }

    printf("Route %d updated successfully!\n", targetId);
}

void deleteRoute(void)
{
    int targetId;
    FILE *fp;
    FILE *tmp;
    char line[512];
    int found = 0;

    listRoutes();
    targetId = readInteger("\nEnter Route ID to delete (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
    {
        return;
    }

    if (!routeExists(targetId))
    {
        printf("Route ID %d not found.\n", targetId);
        return;
    }

    if (isRouteReferencedByTrip(targetId))
    {
        printf("Error: Cannot delete Route %d because it is referenced by one or more trips.\n", targetId);
        return;
    }

    fp = fopen("database/routes.csv", "r");
    tmp = fopen("database/routes.tmp", "w");
    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/routes.tmp"); }
        printf("Error: Could not open routes database.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[4];
        int id;

        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 4) == 4 && parseRouteId(fields[0], &id) && id == targetId)
        {
            found = 1;
            continue;
        }
        fputs(line, tmp);
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/routes.tmp", "database/routes.csv"))
    {
        remove("database/routes.tmp");
        printf("Error: Failed to delete route.\n");
        return;
    }

    printf("Route %d deleted successfully!\n", targetId);
}
