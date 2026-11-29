#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* External helpers */
int splitCsvLine(char *line, char *fields[], int maxFields);
int writeCsvRow(FILE *fp, const char *fields[], int fieldCount);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
void getCurrentDate(char *out, size_t size);

int getBookingById(
    int targetId,
    int *customerId,
    int *tripId,
    char *seatNo,
    size_t seatSize,
    char *passengerName,
    size_t nameSize,
    char *passengerPhone,
    size_t phoneSize,
    int *passengerAge,
    double *totalFare,
    char *status,
    size_t statusSize,
    char *bookingDate,
    size_t dateSize);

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
    size_t statusSize);

int getRouteById(
    int targetId,
    char *departure,
    size_t depSize,
    char *destination,
    size_t destSize,
    double *distanceKm);

int getPaymentStatusByBookingId(int bookingId, char *statusOut, size_t statusSize);

static int parseTicketId(const char *str, int *outId)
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

static int getNextTicketId(void)
{
    FILE *fp = fopen("database/tickets.csv", "r");
    char line[512];
    int maxId = 7000;

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[4];
        int id;
        if (splitCsvLine(line, fields, 4) == 4 && parseTicketId(fields[0], &id))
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

int displayTicketByBookingId(int bookingId)
{
    FILE *fp = fopen("database/tickets.csv", "r");
    char line[512];
    int ticketId = 0;
    char issuedDate[20] = "";
    char ticketStatus[20] = "";
    int found = 0;

    int customerId, tripId, passengerAge;
    char seatNo[10], passengerName[100], passengerPhone[20], bookingStatus[20], bookingDate[20];
    double fare;

    int busId, routeId, driverId;
    char travelDate[20], depTime[10], arrTime[10], tripStatus[20];
    double tripFare;

    char departure[100] = "Unknown";
    char destination[100] = "Unknown";
    char paymentStatus[30] = "UNKNOWN";

    if (fp == NULL)
    {
        printf("Error: Could not open tickets database.\n");
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[4];
        if (splitCsvLine(line, fields, 4) == 4 && atoi(fields[1]) == bookingId)
        {
            ticketId = atoi(fields[0]);
            if (strlen(fields[2]) < sizeof(issuedDate)) strcpy(issuedDate, fields[2]);
            if (strlen(fields[3]) < sizeof(ticketStatus)) strcpy(ticketStatus, fields[3]);
            found = 1;
            break;
        }
    }
    fclose(fp);

    if (!found)
    {
        printf("No ticket found for Booking ID %d.\n", bookingId);
        return 0;
    }

    if (getBookingById(bookingId, &customerId, &tripId, seatNo, sizeof(seatNo),
                       passengerName, sizeof(passengerName), passengerPhone, sizeof(passengerPhone),
                       &passengerAge, &fare, bookingStatus, sizeof(bookingStatus),
                       bookingDate, sizeof(bookingDate)) != 1)
    {
        printf("Error: Booking record not found for ticket.\n");
        return 0;
    }

    if (getTripById(tripId, &busId, &routeId, &driverId,
                    travelDate, sizeof(travelDate), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &tripFare, tripStatus, sizeof(tripStatus)) == 1)
    {
        getRouteById(routeId, departure, sizeof(departure), destination, sizeof(destination), NULL);
    }

    getPaymentStatusByBookingId(bookingId, paymentStatus, sizeof(paymentStatus));

    printf("\n+------------------------------------------+\n");
    printf("|           ELECTRONIC TICKET              |\n");
    printf("+------------------------------------------+\n");
    printf("| Ticket ID      : %-23d |\n", ticketId);
    printf("| Booking ID     : %-23d |\n", bookingId);
    printf("| Ticket Status  : %-23s |\n", ticketStatus);
    printf("| Issued Date    : %-23s |\n", issuedDate);
    printf("| Passenger Name : %-23.23s |\n", passengerName);
    printf("| Trip ID        : %-23d |\n", tripId);
    printf("| Departure      : %-23.23s |\n", departure);
    printf("| Destination    : %-23.23s |\n", destination);
    printf("| Travel Date    : %-23s |\n", travelDate);
    printf("| Departure Time : %-23s |\n", depTime);
    printf("| Seat Number    : %-23s |\n", seatNo);
    printf("| Fare           : %-23.2f |\n", fare);
    printf("| Payment Status : %-23s |\n", paymentStatus);
    printf("+------------------------------------------+\n");

    return 1;
}

int issueTicket(int bookingId)
{
    int ticketId = getNextTicketId();
    char issuedDate[20];
    FILE *fp;

    if (ticketId == -1)
    {
        return 0;
    }

    getCurrentDate(issuedDate, sizeof(issuedDate));
    fp = fopen("database/tickets.csv", "a");
    if (fp == NULL)
    {
        return 0;
    }

    {
        char tIdStr[20], bIdStr[20];
        const char *row[4];
        snprintf(tIdStr, sizeof(tIdStr), "%d", ticketId);
        snprintf(bIdStr, sizeof(bIdStr), "%d", bookingId);
        row[0] = tIdStr;
        row[1] = bIdStr;
        row[2] = issuedDate;
        row[3] = "ACTIVE";

        if (!writeCsvRow(fp, row, 4))
        {
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    displayTicketByBookingId(bookingId);
    return ticketId;
}

int cancelTicketByBookingId(int bookingId)
{
    FILE *fp = fopen("database/tickets.csv", "r");
    FILE *tmp = fopen("database/tickets.tmp", "w");
    char line[512];
    int found = 0;

    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/tickets.tmp"); }
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[4];
        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 4) == 4 && atoi(fields[1]) == bookingId)
        {
            const char *row[4];
            found = 1;
            row[0] = fields[0];
            row[1] = fields[1];
            row[2] = fields[2];
            row[3] = "CANCELLED";
            if (!writeCsvRow(tmp, row, 4))
            {
                fclose(fp);
                fclose(tmp);
                remove("database/tickets.tmp");
                return 0;
            }
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/tickets.tmp", "database/tickets.csv"))
    {
        remove("database/tickets.tmp");
        return 0;
    }

    return 1;
}
