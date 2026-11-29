#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* External helpers */
int readString(const char *prompt, char *output, int size);
int readInteger(const char *prompt, int min, int max);
int splitCsvLine(char *line, char *fields[], int maxFields);
int writeCsvRow(FILE *fp, const char *fields[], int fieldCount);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
int isBusReferencedByTrip(int busId);

static int isSafeText(const char *str)
{
    return str != NULL && str[0] != '\0' &&
           strchr(str, '|') == NULL &&
           strchr(str, '\n') == NULL &&
           strchr(str, '\r') == NULL;
}

static int parseBusId(const char *str, int *outId)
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

static int getNextBusId(void)
{
    FILE *fp = fopen("database/buses.csv", "r");
    char line[512];
    int maxId = 2000;

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[5];
        int id;
        if (splitCsvLine(line, fields, 5) == 5 && parseBusId(fields[0], &id))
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

static int busNumberExists(const char *busNumber, int excludeId)
{
    FILE *fp = fopen("database/buses.csv", "r");
    char line[512];

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[5];
        int id;
        if (splitCsvLine(line, fields, 5) == 5 && parseBusId(fields[0], &id))
        {
            if (id != excludeId && strcmp(fields[2], busNumber) == 0)
            {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

int getBusById(
    int targetId,
    char *name,
    size_t nameSize,
    char *busNumber,
    size_t busNumberSize,
    int *totalSeats,
    char *busType,
    size_t busTypeSize)
{
    FILE *fp = fopen("database/buses.csv", "r");
    char line[512];

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[5];
        int id;
        if (splitCsvLine(line, fields, 5) == 5 && parseBusId(fields[0], &id))
        {
            if (id == targetId)
            {
                if (name != NULL && strlen(fields[1]) < nameSize)
                    strcpy(name, fields[1]);
                if (busNumber != NULL && strlen(fields[2]) < busNumberSize)
                    strcpy(busNumber, fields[2]);
                if (totalSeats != NULL)
                    *totalSeats = atoi(fields[3]);
                if (busType != NULL && strlen(fields[4]) < busTypeSize)
                    strcpy(busType, fields[4]);

                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

int busExists(int busId)
{
    return getBusById(busId, NULL, 0, NULL, 0, NULL, NULL, 0) == 1;
}

void listBuses(void)
{
    FILE *fp = fopen("database/buses.csv", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open buses database.\n");
        return;
    }

    printf("\n%-6s | %-20s | %-15s | %-6s | %-15s\n",
           "ID", "NAME", "BUS NUMBER", "SEATS", "TYPE");
    printf("------------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[5];
        if (splitCsvLine(line, fields, 5) == 5)
        {
            printf("%-6s | %-20.20s | %-15.15s | %-6s | %-15.15s\n",
                   fields[0], fields[1], fields[2], fields[3], fields[4]);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No buses found.\n");
    }

    fclose(fp);
}

void addBus(void)
{
    char name[100];
    char busNumber[50];
    char busType[30];
    int totalSeats;
    int id;
    FILE *fp;

    printf("\n========== ADD BUS ==========\n");

    if (!readString("Enter bus name: ", name, sizeof(name)) || !isSafeText(name))
    {
        printf("Invalid bus name.\n");
        return;
    }

    if (!readString("Enter bus number (e.g., DHK-101): ", busNumber, sizeof(busNumber)) || !isSafeText(busNumber))
    {
        printf("Invalid bus number.\n");
        return;
    }

    if (busNumberExists(busNumber, -1))
    {
        printf("Error: A bus with number '%s' already exists.\n", busNumber);
        return;
    }

    totalSeats = readInteger("Enter total seats (4-60): ", 4, 60);
    if (totalSeats == -1)
    {
        return;
    }

    if (!readString("Enter bus type (e.g., AC / NON_AC / SLEEPER): ", busType, sizeof(busType)) || !isSafeText(busType))
    {
        printf("Invalid bus type.\n");
        return;
    }

    id = getNextBusId();
    if (id == -1)
    {
        printf("Error: Could not generate bus ID.\n");
        return;
    }

    fp = fopen("database/buses.csv", "a");
    if (fp == NULL)
    {
        printf("Error: Could not open buses database.\n");
        return;
    }

    {
        char idStr[20], seatsStr[20];
        const char *row[5];
        snprintf(idStr, sizeof(idStr), "%d", id);
        snprintf(seatsStr, sizeof(seatsStr), "%d", totalSeats);
        row[0] = idStr;
        row[1] = name;
        row[2] = busNumber;
        row[3] = seatsStr;
        row[4] = busType;

        if (!writeCsvRow(fp, row, 5))
        {
            fclose(fp);
            printf("Error: Failed to save bus.\n");
            return;
        }
    }

    fclose(fp);
    printf("\nBus added successfully! Bus ID: %d\n", id);
}

void editBus(void)
{
    int targetId;
    char name[100];
    char busNumber[50];
    char busType[30];
    int totalSeats;
    FILE *fp;
    FILE *tmp;
    char line[512];
    int found = 0;

    listBuses();
    targetId = readInteger("\nEnter Bus ID to edit (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
    {
        return;
    }

    if (getBusById(targetId, name, sizeof(name), busNumber, sizeof(busNumber),
                   &totalSeats, busType, sizeof(busType)) != 1)
    {
        printf("Bus ID %d not found.\n", targetId);
        return;
    }

    printf("\nEditing Bus %d (%s | %s | %d seats | %s)\n",
           targetId, name, busNumber, totalSeats, busType);

    if (!readString("Enter new bus name: ", name, sizeof(name)) || !isSafeText(name))
    {
        printf("Invalid bus name.\n");
        return;
    }

    if (!readString("Enter new bus number: ", busNumber, sizeof(busNumber)) || !isSafeText(busNumber))
    {
        printf("Invalid bus number.\n");
        return;
    }

    if (busNumberExists(busNumber, targetId))
    {
        printf("Error: Bus number '%s' is already used by another bus.\n", busNumber);
        return;
    }

    totalSeats = readInteger("Enter new total seats (4-60): ", 4, 60);
    if (totalSeats == -1)
    {
        return;
    }

    if (!readString("Enter new bus type: ", busType, sizeof(busType)) || !isSafeText(busType))
    {
        printf("Invalid bus type.\n");
        return;
    }

    fp = fopen("database/buses.csv", "r");
    tmp = fopen("database/buses.tmp", "w");
    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/buses.tmp"); }
        printf("Error: Could not open buses database for update.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[5];
        int id;

        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 5) == 5 && parseBusId(fields[0], &id) && id == targetId)
        {
            char idStr[20], seatsStr[20];
            const char *row[5];
            found = 1;
            snprintf(idStr, sizeof(idStr), "%d", targetId);
            snprintf(seatsStr, sizeof(seatsStr), "%d", totalSeats);
            row[0] = idStr;
            row[1] = name;
            row[2] = busNumber;
            row[3] = seatsStr;
            row[4] = busType;
            if (!writeCsvRow(tmp, row, 5))
            {
                fclose(fp);
                fclose(tmp);
                remove("database/buses.tmp");
                printf("Error: Failed to update bus record.\n");
                return;
            }
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/buses.tmp", "database/buses.csv"))
    {
        remove("database/buses.tmp");
        printf("Error: Failed to update bus record.\n");
        return;
    }

    printf("Bus %d updated successfully!\n", targetId);
}

void deleteBus(void)
{
    int targetId;
    FILE *fp;
    FILE *tmp;
    char line[512];
    int found = 0;

    listBuses();
    targetId = readInteger("\nEnter Bus ID to delete (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
    {
        return;
    }

    if (!busExists(targetId))
    {
        printf("Bus ID %d not found.\n", targetId);
        return;
    }

    if (isBusReferencedByTrip(targetId))
    {
        printf("Error: Cannot delete Bus %d because it is referenced by one or more trips.\n", targetId);
        return;
    }

    fp = fopen("database/buses.csv", "r");
    tmp = fopen("database/buses.tmp", "w");
    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/buses.tmp"); }
        printf("Error: Could not open buses database.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[5];
        int id;

        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 5) == 5 && parseBusId(fields[0], &id) && id == targetId)
        {
            found = 1;
            continue;
        }
        fputs(line, tmp);
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/buses.tmp", "database/buses.csv"))
    {
        remove("database/buses.tmp");
        printf("Error: Failed to delete bus.\n");
        return;
    }

    printf("Bus %d deleted successfully!\n", targetId);
}
