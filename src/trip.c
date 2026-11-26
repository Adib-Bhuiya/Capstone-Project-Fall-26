#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* External helpers */
int readString(const char *prompt, char *output, int size);
int readInteger(const char *prompt, int min, int max);
int readDouble(const char *prompt, double min, double max, double *out);
int splitPipeLine(char *line, char *fields[], int maxFields);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
int isValidDate(const char *date);
int isValidTime(const char *timeStr);
int timesOverlap(const char *start1, const char *end1, const char *start2, const char *end2);

int busExists(int busId);
int getBusById(int targetId, char *name, size_t nameSize, char *busNumber, size_t busNumberSize,
               int *totalSeats, char *busType, size_t busTypeSize);
void listBuses(void);

int routeExists(int routeId);
int getRouteById(int targetId, char *departure, size_t depSize,
                 char *destination, size_t destSize, double *distanceKm);
void listRoutes(void);

int userExistsByIdAndRole(int targetId, const char *requiredRole);
int getUserById(int targetId, char *name, size_t nameSize, char *email, size_t emailSize,
                char *phone, size_t phoneSize, char *role, size_t roleSize,
                char *status, size_t statusSize);

static int parseTripId(const char *str, int *outId)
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

static int getNextTripId(void)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];
    int maxId = 4000;

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        int id;
        if (splitPipeLine(line, fields, 9) == 9 && parseTripId(fields[0], &id))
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

static int strContainsCaseInsensitive(const char *haystack, const char *needle)
{
    size_t hLen = strlen(haystack);
    size_t nLen = strlen(needle);
    size_t i, j;

    if (nLen == 0)
        return 1;
    if (nLen > hLen)
        return 0;

    for (i = 0; i <= hLen - nLen; i++)
    {
        for (j = 0; j < nLen; j++)
        {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j]))
            {
                break;
            }
        }
        if (j == nLen)
            return 1;
    }
    return 0;
}

int isBusReferencedByTrip(int busId)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        if (splitPipeLine(line, fields, 9) == 9 && atoi(fields[1]) == busId)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

int isRouteReferencedByTrip(int routeId)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        if (splitPipeLine(line, fields, 9) == 9 && atoi(fields[2]) == routeId)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static int countBookedSeatsForTrip(int tripId)
{
    FILE *fp = fopen("database/bookings.txt", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitPipeLine(line, fields, 10) == 10 && atoi(fields[2]) == tripId)
        {
            if (strcmp(fields[8], "PENDING") == 0 || strcmp(fields[8], "CONFIRMED") == 0)
            {
                count++;
            }
        }
    }

    fclose(fp);
    return count;
}

static int hasOverlappingAssignment(
    int excludeTripId,
    int busId,
    int driverId,
    const char *date,
    const char *depTime,
    const char *arrTime,
    int *conflictType)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        int tId, tBusId, tDriverId;

        if (splitPipeLine(line, fields, 9) != 9)
        {
            continue;
        }

        if (!parseTripId(fields[0], &tId) || tId == excludeTripId)
        {
            continue;
        }

        if (strcmp(fields[8], "COMPLETED") == 0)
        {
            continue;
        }

        if (strcmp(fields[4], date) != 0)
        {
            continue;
        }

        if (timesOverlap(depTime, arrTime, fields[5], fields[6]))
        {
            tBusId = atoi(fields[1]);
            tDriverId = atoi(fields[3]);

            if (busId > 0 && tBusId == busId)
            {
                if (conflictType) *conflictType = 1;
                fclose(fp);
                return 1;
            }
            if (driverId > 0 && tDriverId == driverId)
            {
                if (conflictType) *conflictType = 2;
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

int getTripById(
    int targetId,
    int *busId,
    int *routeId,
    int *driverId,
    char *date,
    size_t dateSize,
    char *depTime,
    size_t depSize,
    char *arrTime,
    size_t arrSize,
    double *fare,
    char *status,
    size_t statusSize)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        int id;
        if (splitPipeLine(line, fields, 9) == 9 && parseTripId(fields[0], &id) && id == targetId)
        {
            if (busId) *busId = atoi(fields[1]);
            if (routeId) *routeId = atoi(fields[2]);
            if (driverId) *driverId = atoi(fields[3]);
            if (date && strlen(fields[4]) < dateSize) strcpy(date, fields[4]);
            if (depTime && strlen(fields[5]) < depSize) strcpy(depTime, fields[5]);
            if (arrTime && strlen(fields[6]) < arrSize) strcpy(arrTime, fields[6]);
            if (fare) *fare = atof(fields[7]);
            if (status && strlen(fields[8]) < statusSize) strcpy(status, fields[8]);

            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static void printTripRow(char *fields[])
{
    char dep[100] = "Unknown";
    char dest[100] = "Unknown";
    char busName[100] = "Unknown";
    char busNum[50] = "-";
    char busType[30] = "-";
    int totalSeats = 0;
    int tripId = atoi(fields[0]);
    int busId = atoi(fields[1]);
    int routeId = atoi(fields[2]);
    int booked = countBookedSeatsForTrip(tripId);
    int avail;

    getRouteById(routeId, dep, sizeof(dep), dest, sizeof(dest), NULL);
    getBusById(busId, busName, sizeof(busName), busNum, sizeof(busNum),
               &totalSeats, busType, sizeof(busType));
    avail = totalSeats - booked;
    if (avail < 0) avail = 0;

    printf("%-5s | %-12.12s -> %-12.12s | %-10s | %-5s-%-5s | %-10.10s(%-6.6s) | %2d/%2d | %-8s | %-10s\n",
           fields[0], dep, dest, fields[4], fields[5], fields[6],
           busName, busType, avail, totalSeats, fields[7], fields[8]);
}

static void printTripTableHeader(void)
{
    printf("\n%-5s | %-28s | %-10s | %-11s | %-18s | %-5s | %-8s | %-10s\n",
           "ID", "ROUTE", "DATE", "TIME", "BUS", "SEATS", "FARE", "STATUS");
    printf("-------------------------------------------------------------------------------------------------------------\n");
}

void listAllTrips(void)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open trips database.\n");
        return;
    }

    printTripTableHeader();
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        if (splitPipeLine(line, fields, 9) == 9)
        {
            printTripRow(fields);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No trips found.\n");
    }

    fclose(fp);
}

void listTripsForDriver(int driverId)
{
    FILE *fp = fopen("database/trips.txt", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open trips database.\n");
        return;
    }

    printTripTableHeader();
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        if (splitPipeLine(line, fields, 9) == 9 && atoi(fields[3]) == driverId)
        {
            printTripRow(fields);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No trips assigned to you.\n");
    }

    fclose(fp);
}

void searchTrips(void)
{
    char depQuery[100];
    char destQuery[100];
    char dateQuery[20];
    FILE *fp;
    char line[512];
    int count = 0;

    printf("\n========== SEARCH TRIPS ==========\n");
    if (!readString("Enter departure city: ", depQuery, sizeof(depQuery)))
        return;
    if (!readString("Enter destination city: ", destQuery, sizeof(destQuery)))
        return;
    if (!readString("Enter travel date (YYYY-MM-DD): ", dateQuery, sizeof(dateQuery)))
        return;

    if (!isValidDate(dateQuery))
    {
        printf("Invalid date format. Please use YYYY-MM-DD.\n");
        return;
    }

    fp = fopen("database/trips.txt", "r");
    if (fp == NULL)
    {
        printf("Error: Could not open trips database.\n");
        return;
    }

    printTripTableHeader();
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[9];
        if (splitPipeLine(line, fields, 9) == 9)
        {
            char dep[100] = "";
            char dest[100] = "";
            int routeId = atoi(fields[2]);

            if (strcmp(fields[8], "COMPLETED") == 0)
                continue;
            if (strcmp(fields[4], dateQuery) != 0)
                continue;

            if (getRouteById(routeId, dep, sizeof(dep), dest, sizeof(dest), NULL) == 1)
            {
                if (strContainsCaseInsensitive(dep, depQuery) &&
                    strContainsCaseInsensitive(dest, destQuery))
                {
                    printTripRow(fields);
                    count++;
                }
            }
        }
    }

    if (count == 0)
    {
        printf("No matching trips found.\n");
    }

    fclose(fp);
}

void createTrip(void)
{
    int busId, routeId, driverId, id;
    char date[20], depTime[10], arrTime[10];
    double fare;
    int conflictType = 0;
    FILE *fp;

    printf("\n========== CREATE TRIP ==========\n");

    listBuses();
    busId = readInteger("Enter Bus ID: ", 1, 2147483647);
    if (busId == -1 || !busExists(busId))
    {
        printf("Error: Bus ID %d does not exist.\n", busId);
        return;
    }

    listRoutes();
    routeId = readInteger("Enter Route ID: ", 1, 2147483647);
    if (routeId == -1 || !routeExists(routeId))
    {
        printf("Error: Route ID %d does not exist.\n", routeId);
        return;
    }

    driverId = readInteger("Enter Driver User ID: ", 1, 2147483647);
    if (driverId == -1 || !userExistsByIdAndRole(driverId, "DRIVER"))
    {
        printf("Error: Active DRIVER with ID %d not found.\n", driverId);
        return;
    }

    if (!readString("Enter travel date (YYYY-MM-DD): ", date, sizeof(date)) || !isValidDate(date))
    {
        printf("Invalid date format.\n");
        return;
    }

    if (!readString("Enter departure time (HH:MM): ", depTime, sizeof(depTime)) || !isValidTime(depTime))
    {
        printf("Invalid departure time.\n");
        return;
    }

    if (!readString("Enter arrival time (HH:MM): ", arrTime, sizeof(arrTime)) || !isValidTime(arrTime))
    {
        printf("Invalid arrival time.\n");
        return;
    }

    if (strcmp(arrTime, depTime) <= 0)
    {
        printf("Error: Arrival time must be after departure time.\n");
        return;
    }

    if (hasOverlappingAssignment(-1, busId, driverId, date, depTime, arrTime, &conflictType))
    {
        if (conflictType == 1)
            printf("Error: Bus %d is already assigned to an overlapping trip.\n", busId);
        else
            printf("Error: Driver %d is already assigned to an overlapping trip.\n", driverId);
        return;
    }

    if (!readDouble("Enter fare amount: ", 1.0, 100000.0, &fare))
    {
        return;
    }

    id = getNextTripId();
    if (id == -1)
    {
        printf("Error: Could not generate trip ID.\n");
        return;
    }

    fp = fopen("database/trips.txt", "a");
    if (fp == NULL)
    {
        printf("Error: Could not open trips database.\n");
        return;
    }

    if (fprintf(fp, "%d|%d|%d|%d|%s|%s|%s|%.2f|SCHEDULED\n",
                id, busId, routeId, driverId, date, depTime, arrTime, fare) < 0)
    {
        fclose(fp);
        printf("Error: Failed to save trip.\n");
        return;
    }

    fclose(fp);
    printf("\nTrip created successfully! Trip ID: %d\n", id);
}

static int rewriteTripRecord(
    int targetId,
    int busId,
    int routeId,
    int driverId,
    const char *date,
    const char *depTime,
    const char *arrTime,
    double fare,
    const char *status)
{
    FILE *fp = fopen("database/trips.txt", "r");
    FILE *tmp = fopen("database/trips.tmp", "w");
    char line[512];
    int found = 0;

    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/trips.tmp"); }
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[9];
        int id;

        strcpy(copy, line);
        if (splitPipeLine(copy, fields, 9) == 9 && parseTripId(fields[0], &id) && id == targetId)
        {
            found = 1;
            fprintf(tmp, "%d|%d|%d|%d|%s|%s|%s|%.2f|%s\n",
                    targetId, busId, routeId, driverId, date, depTime, arrTime, fare, status);
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/trips.tmp", "database/trips.txt"))
    {
        remove("database/trips.tmp");
        return 0;
    }

    return 1;
}

void manageTripSchedule(void)
{
    int tripId, busId, routeId, driverId;
    char date[20], depTime[10], arrTime[10], status[20];
    double fare;
    int choice;
    int conflictType = 0;

    listAllTrips();
    tripId = readInteger("\nEnter Trip ID to manage (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, &busId, &routeId, &driverId,
                    date, sizeof(date), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &fare, status, sizeof(status)) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    printf("\n1. Reassign Bus\n2. Reassign Driver\n3. Update Date & Times\n4. Update Fare\n5. Update Status\n0. Cancel\n");
    choice = readInteger("Choose action: ", 0, 5);
    if (choice <= 0)
        return;

    if (choice == 1)
    {
        listBuses();
        busId = readInteger("Enter new Bus ID: ", 1, 2147483647);
        if (busId == -1 || !busExists(busId))
        {
            printf("Bus does not exist.\n");
            return;
        }
    }
    else if (choice == 2)
    {
        driverId = readInteger("Enter new Driver ID: ", 1, 2147483647);
        if (driverId == -1 || !userExistsByIdAndRole(driverId, "DRIVER"))
        {
            printf("Active DRIVER not found.\n");
            return;
        }
    }
    else if (choice == 3)
    {
        if (!readString("Enter new date (YYYY-MM-DD): ", date, sizeof(date)) || !isValidDate(date))
        {
            printf("Invalid date.\n");
            return;
        }
        if (!readString("Enter new departure time (HH:MM): ", depTime, sizeof(depTime)) || !isValidTime(depTime))
        {
            printf("Invalid time.\n");
            return;
        }
        if (!readString("Enter new arrival time (HH:MM): ", arrTime, sizeof(arrTime)) || !isValidTime(arrTime))
        {
            printf("Invalid time.\n");
            return;
        }
        if (strcmp(arrTime, depTime) <= 0)
        {
            printf("Arrival time must be after departure time.\n");
            return;
        }
    }
    else if (choice == 4)
    {
        if (!readDouble("Enter new fare: ", 1.0, 100000.0, &fare))
            return;
    }
    else if (choice == 5)
    {
        int stChoice;
        printf("1. SCHEDULED  2. IN_TRANSIT  3. COMPLETED  4. DELAYED\n");
        stChoice = readInteger("Select status: ", 1, 4);
        if (stChoice == -1) return;
        if (stChoice == 1) strcpy(status, "SCHEDULED");
        else if (stChoice == 2) strcpy(status, "IN_TRANSIT");
        else if (stChoice == 3) strcpy(status, "COMPLETED");
        else strcpy(status, "DELAYED");
    }

    if (strcmp(status, "COMPLETED") != 0 &&
        hasOverlappingAssignment(tripId, busId, driverId, date, depTime, arrTime, &conflictType))
    {
        if (conflictType == 1)
            printf("Error: Bus %d has an overlapping trip.\n", busId);
        else
            printf("Error: Driver %d has an overlapping trip.\n", driverId);
        return;
    }

    if (rewriteTripRecord(tripId, busId, routeId, driverId, date, depTime, arrTime, fare, status))
    {
        printf("Trip %d updated successfully!\n", tripId);
    }
    else
    {
        printf("Error: Failed to update trip.\n");
    }
}

void updateTripStatusForDriver(int driverId)
{
    int tripId, busId, routeId, assignedDriver;
    char date[20], depTime[10], arrTime[10], status[20];
    double fare;
    int stChoice;

    listTripsForDriver(driverId);
    tripId = readInteger("\nEnter Trip ID to update status (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, &busId, &routeId, &assignedDriver,
                    date, sizeof(date), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &fare, status, sizeof(status)) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    if (assignedDriver != driverId)
    {
        printf("Access denied: Trip %d is not assigned to you.\n", tripId);
        return;
    }

    printf("Current status: %s\n", status);
    printf("1. SCHEDULED  2. IN_TRANSIT  3. COMPLETED  4. DELAYED\n");
    stChoice = readInteger("Select new status: ", 1, 4);
    if (stChoice == -1)
        return;

    if (stChoice == 1) strcpy(status, "SCHEDULED");
    else if (stChoice == 2) strcpy(status, "IN_TRANSIT");
    else if (stChoice == 3) strcpy(status, "COMPLETED");
    else strcpy(status, "DELAYED");

    if (rewriteTripRecord(tripId, busId, routeId, assignedDriver, date, depTime, arrTime, fare, status))
    {
        printf("Trip %d status updated to %s.\n", tripId, status);
    }
    else
    {
        printf("Error: Failed to update trip status.\n");
    }
}

void deleteTrip(void)
{
    int targetId;
    FILE *fp, *tmp;
    char line[512];
    int found = 0;

    listAllTrips();
    targetId = readInteger("\nEnter Trip ID to delete (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
        return;

    if (getTripById(targetId, NULL, NULL, NULL, NULL, 0, NULL, 0, NULL, 0, NULL, NULL, 0) != 1)
    {
        printf("Trip ID %d not found.\n", targetId);
        return;
    }

    if (countBookedSeatsForTrip(targetId) > 0)
    {
        printf("Error: Cannot delete Trip %d because it has active bookings.\n", targetId);
        return;
    }

    fp = fopen("database/trips.txt", "r");
    tmp = fopen("database/trips.tmp", "w");
    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/trips.tmp"); }
        printf("Error: Could not open trips database.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[9];
        int id;
        strcpy(copy, line);
        if (splitPipeLine(copy, fields, 9) == 9 && parseTripId(fields[0], &id) && id == targetId)
        {
            found = 1;
            continue;
        }
        fputs(line, tmp);
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/trips.tmp", "database/trips.txt"))
    {
        remove("database/trips.tmp");
        printf("Error: Failed to delete trip.\n");
        return;
    }

    printf("Trip %d deleted successfully!\n", targetId);
}
