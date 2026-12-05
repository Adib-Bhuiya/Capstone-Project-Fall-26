#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* External helpers */
void changePassword(int userId);
int readString(const char *prompt, char *output, int size);
int readInteger(const char *prompt, int min, int max);
int splitPipeLine(char *line, char *fields[], int maxFields);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
void getCurrentDate(char *out, size_t size);
int hoursUntilDeparture(const char *date, const char *timeStr, double *hoursOut);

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

int getBusById(
    int targetId,
    char *name,
    size_t nameSize,
    char *busNumber,
    size_t busNumberSize,
    int *totalSeats,
    char *busType,
    size_t busTypeSize);

void listAllTrips(void);
void searchTrips(void);

int processPaymentSession(double totalAmount, char *chosenMethodOut, size_t methodSize);
int savePaymentRecord(int bookingId, double amount, const char *method, const char *status);
int updatePaymentStatusForRefund(int bookingId, const char *newStatus);

int issueTicket(int bookingId);
int displayTicketByBookingId(int bookingId);
int cancelTicketByBookingId(int bookingId);
int userExistsByIdAndRole(int targetId, const char *requiredRole);

static int isValidPhoneSimple(const char *phone)
{
    int i = 0;
    int digits = 0;
    if (phone == NULL)
        return 0;
    if (phone[0] == '+')
        i++;
    for (; phone[i] != '\0'; i++)
    {
        if (phone[i] < '0' || phone[i] > '9')
            return 0;
        digits++;
    }
    return digits >= 7 && digits <= 15;
}

static int parseBookingId(const char *str, int *outId)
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

static int getNextBookingId(void)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];
    int maxId = 5000;

    if (fp == NULL)
        return -1;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int id;
        if (splitPipeLine(line, fields, 10) == 10 && parseBookingId(fields[0], &id))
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

static void indexToSeatLabel(int index, char *out)
{
    char row = (char)('A' + (index / 4));
    int col = (index % 4) + 1;
    sprintf(out, "%c%d", row, col);
}

static int seatLabelToIndex(const char *label, int totalSeats)
{
    int row, col, idx;
    if (label == NULL || strlen(label) != 2)
        return -1;

    row = label[0];
    if (row >= 'a' && row <= 'z')
        row = row - 'a' + 'A';

    if (row < 'A' || row > 'O' || label[1] < '1' || label[1] > '4')
        return -1;

    col = label[1] - '1';
    idx = (row - 'A') * 4 + col;
    if (idx < 0 || idx >= totalSeats)
        return -1;

    return idx;
}

int isSeatOccupied(int tripId, const char *seatNo)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];

    if (fp == NULL)
        return 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitPipeLine(line, fields, 10) == 10 && atoi(fields[2]) == tripId)
        {
            if (strcmp(fields[3], seatNo) == 0 &&
                (strcmp(fields[8], "PENDING") == 0 ||
                 strcmp(fields[8], "PENDING_APPROVAL") == 0 ||
                 strcmp(fields[8], "CONFIRMED") == 0))
            {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

int displaySeatMap(int tripId, int totalSeats)
{
    int occupied[60];
    int i;
    int availableCount = 0;

    if (totalSeats > 60)
        totalSeats = 60;

    for (i = 0; i < totalSeats; i++)
    {
        char label[4];
        indexToSeatLabel(i, label);
        occupied[i] = isSeatOccupied(tripId, label);
        if (!occupied[i])
            availableCount++;
    }

    printf("\n========== SEAT MAP (Trip %d) ==========\n", tripId);
    printf("[Seat] = Available | [XX] = Occupied\n\n");

    for (i = 0; i < totalSeats; i++)
    {
        char label[4];
        indexToSeatLabel(i, label);

        if (occupied[i])
            printf("[XX] ");
        else
            printf("[%s] ", label);

        if ((i % 4) == 1)
            printf("   "); /* Aisle */
        if ((i % 4) == 3 || i == totalSeats - 1)
            printf("\n");
    }

    printf("\nAvailable seats: %d / %d\n", availableCount, totalSeats);
    return availableCount;
}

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
    size_t dateSize)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];

    if (fp == NULL)
        return -1;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int id;
        if (splitPipeLine(line, fields, 10) == 10 && parseBookingId(fields[0], &id) && id == targetId)
        {
            if (customerId)
                *customerId = atoi(fields[1]);
            if (tripId)
                *tripId = atoi(fields[2]);
            if (seatNo && strlen(fields[3]) < seatSize)
                strcpy(seatNo, fields[3]);
            if (passengerName && strlen(fields[4]) < nameSize)
                strcpy(passengerName, fields[4]);
            if (passengerPhone && strlen(fields[5]) < phoneSize)
                strcpy(passengerPhone, fields[5]);
            if (passengerAge)
                *passengerAge = atoi(fields[6]);
            if (totalFare)
                *totalFare = atof(fields[7]);
            if (status && strlen(fields[8]) < statusSize)
                strcpy(status, fields[8]);
            if (bookingDate && strlen(fields[9]) < dateSize)
                strcpy(bookingDate, fields[9]);

            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static int updateBookingStatus(int bookingId, const char *newStatus)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    FILE *tmp = fopen("database/bookings.tmp", "w");
    char line[512];
    int found = 0;

    if (fp == NULL || tmp == NULL)
    {
        if (fp)
            fclose(fp);
        if (tmp)
        {
            fclose(tmp);
            remove("database/bookings.tmp");
        }
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[10];
        int id;

        strcpy(copy, line);
        if (splitPipeLine(copy, fields, 10) == 10 && parseBookingId(fields[0], &id) && id == bookingId)
        {
            found = 1;
            fprintf(tmp, "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
                    fields[0], fields[1], fields[2], fields[3], fields[4],
                    fields[5], fields[6], fields[7], newStatus, fields[9]);
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/bookings.tmp", "database/bookings.csv"))
    {
        remove("database/bookings.tmp");
        return 0;
    }

    return 1;
}


void reviewBookingRequests(void)
{
    FILE *fp;
    char line[512];
    int count = 0;
    int bookingId;
    int customerId, tripId, passengerAge;
    char seatNo[10], passengerName[100];
    char passengerPhone[20], status[20], bookingDate[20];
    double fare;
    int action;

    fp = fopen("database/bookings.csv", "r");

    if (fp == NULL)
    {
        printf("Error: Could not open bookings database.\n");
        return;
    }

    printf("\n========== PENDING BOOKING REQUESTS ==========\n");
    printf("%-8s | %-8s | %-8s | %-6s | %-20s | %-10s\n",
           "BK_ID", "CUSTOMER", "TRIP", "SEAT", "PASSENGER", "FARE");
    printf("-----------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];

        if (splitPipeLine(line, fields, 10) == 10 &&
            strcmp(fields[8], "PENDING_APPROVAL") == 0)
        {
            printf("%-8s | %-8s | %-8s | %-6s | %-20.20s | %-10s\n",
                   fields[0], fields[1], fields[2],
                   fields[3], fields[4], fields[7]);
            count++;
        }
    }

    fclose(fp);

    if (count == 0)
    {
        printf("No pending booking requests.\n");
        return;
    }

    bookingId = readInteger(
        "\nEnter Booking ID to review (0 to go back): ",
        0, 2147483647);

    if (bookingId <= 0)
        return;

    if (getBookingById(
            bookingId,
            &customerId, &tripId,
            seatNo, sizeof(seatNo),
            passengerName, sizeof(passengerName),
            passengerPhone, sizeof(passengerPhone),
            &passengerAge, &fare,
            status, sizeof(status),
            bookingDate, sizeof(bookingDate)) != 1)
    {
        printf("Booking not found.\n");
        return;
    }

    if (strcmp(status, "PENDING_APPROVAL") != 0)
    {
        printf("This booking is not awaiting approval.\n");
        return;
    }

    printf("\n========== BOOKING REQUEST DETAILS ==========\n");
    printf("Booking ID     : %d\n", bookingId);
    printf("Customer ID    : %d\n", customerId);
    printf("Trip ID        : %d\n", tripId);
    printf("Seat           : %s\n", seatNo);
    printf("Passenger      : %s\n", passengerName);
    printf("Phone          : %s\n", passengerPhone);
    printf("Age            : %d\n", passengerAge);
    printf("Fare           : %.2f\n", fare);
    printf("Request Date   : %s\n", bookingDate);
    printf("Status         : %s\n", status);
    printf("=============================================\n");

    printf("\n1. Approve Booking (Payment Received)\n");
    printf("2. Reject Booking\n");
    printf("0. Go Back\n");

    action = readInteger("Choose an action: ", 0, 2);

    if (action == 0)
        return;

    if (action == 2)
    {
        if (updateBookingStatus(bookingId, "REJECTED"))
        {
            printf("\nBooking request rejected successfully.\n");
            printf("The reserved seat is now available.\n");
        }
        else
        {
            printf("Error: Could not reject booking request.\n");
        }
        return;
    }

    printf("\nConfirm that you have physically received %.2f in cash.\n", fare);
    action = readInteger("1. Yes, payment received  2. No, payment not received: ", 1, 2);

    if (action != 1)
    {
        printf("\nBooking remains pending. No payment was recorded.\n");
        return;
    }

    if (savePaymentRecord(bookingId, fare, "CASH", "PAID") <= 0)
    {
        printf("Error: Could not save payment record.\n");
        return;
    }

    if (!updateBookingStatus(bookingId, "CONFIRMED"))
    {
        printf("Error: Payment recorded, but booking confirmation failed.\n");
        printf("Please check the payment and booking records before retrying.\n");
        return;
    }

    if (issueTicket(bookingId) <= 0)
    {
        printf("Booking confirmed and payment recorded, but ticket issuance failed.\n");
        printf("Please investigate ticket issuance before retrying.\n");
        return;
    }

    printf("\nBooking approved successfully!\n");
    printf("Payment received: %.2f\n", fare);
    printf("Payment method: CASH\n");
    printf("Booking status: CONFIRMED\n");
    printf("Electronic ticket issued successfully.\n");
}


/* Shared booking + payment + ticket workflow for CUSTOMER and BOOKING_AGENT */
void createBookingWorkflow(int actorUserId, int isCustomer)
{
    int tripId, busId, routeId, driverId;
    char date[20], depTime[10], arrTime[10], tripStatus[20];
    double tripFare;
    int totalSeats = 0;
    int availableSeats;
    int numSeats;
    int bookingIds[60];
    int createdCount = 0;
    char today[20];
    char paymentMethod[30];
    int i;

    listAllTrips();
    tripId = readInteger("\nEnter Trip ID to book (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, &busId, &routeId, &driverId,
                    date, sizeof(date), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &tripFare, tripStatus, sizeof(tripStatus)) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    if (strcmp(tripStatus, "COMPLETED") == 0)
    {
        printf("Error: Cannot book a COMPLETED trip.\n");
        return;
    }

    if (getBusById(busId, NULL, 0, NULL, 0, &totalSeats, NULL, 0) != 1 || totalSeats <= 0)
    {
        printf("Error: Assigned bus information is invalid.\n");
        return;
    }

    availableSeats = displaySeatMap(tripId, totalSeats);
    if (availableSeats <= 0)
    {
        printf("Sorry, no seats are available on this trip.\n");
        return;
    }

    numSeats = readInteger("How many seats do you want to book? (0 to cancel): ", 0, availableSeats);
    if (numSeats <= 0)
        return;

    getCurrentDate(today, sizeof(today));

    for (i = 0; i < numSeats; i++)
    {
        char seatInput[10];
        char seatLabel[4];
        char passengerName[100];
        char passengerPhone[20];
        int passengerAge;
        int seatIdx;
        int bId;
        FILE *fp;

        printf("\n--- Passenger %d of %d ---\n", i + 1, numSeats);

        while (1)
        {
            if (!readString("Enter seat number (e.g., A1): ", seatInput, sizeof(seatInput)))
            {
                if (feof(stdin))
                    goto cleanup_pending;
                continue;
            }
            seatIdx = seatLabelToIndex(seatInput, totalSeats);
            if (seatIdx == -1)
            {
                printf("Invalid seat label for this bus.\n");
                continue;
            }
            indexToSeatLabel(seatIdx, seatLabel);
            if (isSeatOccupied(tripId, seatLabel))
            {
                printf("Seat %s is already occupied. Choose another seat.\n", seatLabel);
                continue;
            }
            break;
        }

        while (1)
        {
            if (!readString("Enter passenger name: ", passengerName, sizeof(passengerName)))
            {
                if (feof(stdin))
                    goto cleanup_pending;
                continue;
            }
            if (strchr(passengerName, '|') != NULL)
            {
                printf("Name cannot contain '|'.\n");
                continue;
            }
            break;
        }

        while (1)
        {
            if (!readString("Enter passenger phone (7-15 digits): ", passengerPhone, sizeof(passengerPhone)))
            {
                if (feof(stdin))
                    goto cleanup_pending;
                continue;
            }
            if (!isValidPhoneSimple(passengerPhone))
            {
                printf("Invalid phone number.\n");
                continue;
            }
            break;
        }

        passengerAge = readInteger("Enter passenger age (1-120): ", 1, 120);
        if (passengerAge == -1)
            goto cleanup_pending;

        bId = getNextBookingId();
        if (bId == -1)
            goto cleanup_pending;

        fp = fopen("database/bookings.csv", "a");
        if (fp == NULL)
            goto cleanup_pending;

        if (fprintf(fp, "%d|%d|%d|%s|%s|%s|%d|%.2f|%s|%s\n",
                    bId, actorUserId, tripId, seatLabel,
                    passengerName, passengerPhone, passengerAge,
                    tripFare,
                    isCustomer ? "PENDING_APPROVAL" : "PENDING",
                    today) < 0)
        {
            fclose(fp);
            goto cleanup_pending;
        }
        fclose(fp);

        bookingIds[createdCount++] = bId;
        printf("Seat %s reserved (Booking ID: %d, Status: %s).\n",
               seatLabel, bId,
               isCustomer ? "PENDING_APPROVAL" : "PENDING");
    }

    if (isCustomer)
    {
        printf("\n============================================\n");
        printf("       BOOKING REQUEST SUBMITTED!\n");
        printf("============================================\n");
        printf("Total booking requests: %d\n", createdCount);
        printf("Total amount due: %.2f\n", tripFare * createdCount);
        printf("\nYour booking request(s) are pending approval.\n");
        printf("Please visit your nearest Booking Agent\n");
        printf("and pay the required amount to complete\n");
        printf("your booking.\n");
        printf("\nYour ticket will be issued after payment\n");
        printf("verification and approval by the agent.\n");
        printf("============================================\n");
        return;
    }

    if (processPaymentSession(tripFare * createdCount, paymentMethod, sizeof(paymentMethod)))
    {
        for (i = 0; i < createdCount; i++)
        {
            updateBookingStatus(bookingIds[i], "CONFIRMED");
            savePaymentRecord(bookingIds[i], tripFare, paymentMethod, "PAID");
            issueTicket(bookingIds[i]);
        }
        printf("\nAll %d booking(s) confirmed and tickets issued!\n", createdCount);
    }
    else
    {
    cleanup_pending:
        for (i = 0; i < createdCount; i++)
        {
            updateBookingStatus(bookingIds[i], "CANCELLED");
        }
        if (createdCount > 0)
        {
            printf("\nPending booking(s) cancelled and seat(s) released.\n");
        }
    }
}

static void printBookingHeader(void)
{
    printf("\n%-6s | %-6s | %-6s | %-4s | %-18s | %-8s | %-10s | %-10s\n",
           "BK_ID", "CUST", "TRIP", "SEAT", "PASSENGER", "FARE", "STATUS", "DATE");
    printf("---------------------------------------------------------------------------------------\n");
}

void listBookingsForCustomer(int customerId)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open bookings database.\n");
        return;
    }

    printBookingHeader();
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitPipeLine(line, fields, 10) == 10 && atoi(fields[1]) == customerId)
        {
            printf("%-6s | %-6s | %-6s | %-4s | %-18.18s | %-8s | %-10s | %-10s\n",
                   fields[0], fields[1], fields[2], fields[3],
                   fields[4], fields[7], fields[8], fields[9]);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No bookings found.\n");
    }

    fclose(fp);
}

void listAllBookings(void)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open bookings database.\n");
        return;
    }

    printBookingHeader();
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitPipeLine(line, fields, 10) == 10)
        {
            printf("%-6s | %-6s | %-6s | %-4s | %-18.18s | %-8s | %-10s | %-10s\n",
                   fields[0], fields[1], fields[2], fields[3],
                   fields[4], fields[7], fields[8], fields[9]);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No bookings found.\n");
    }

    fclose(fp);
}

void listPassengersForTrip(int tripId)
{
    FILE *fp = fopen("database/bookings.csv", "r");
    char line[512];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open bookings database.\n");
        return;
    }

    printf("\n========== PASSENGER LIST (Trip %d) ==========\n", tripId);
    printf("%-6s | %-4s | %-20s | %-15s | %-4s | %-10s\n",
           "BK_ID", "SEAT", "PASSENGER NAME", "PHONE", "AGE", "STATUS");
    printf("------------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitPipeLine(line, fields, 10) == 10 && atoi(fields[2]) == tripId)
        {
            if (strcmp(fields[8], "CONFIRMED") == 0 || strcmp(fields[8], "PENDING") == 0)
            {
                printf("%-6s | %-4s | %-20.20s | %-15.15s | %-4s | %-10s\n",
                       fields[0], fields[3], fields[4], fields[5], fields[6], fields[8]);
                count++;
            }
        }
    }

    if (count == 0)
    {
        printf("No active passengers for this trip.\n");
    }

    fclose(fp);
}

void cancelBookingWorkflow(int actorUserId, int isStaff)
{
    int bookingId;
    int customerId, tripId, passengerAge;
    char seatNo[10], passengerName[100], passengerPhone[20], status[20], bookingDate[20];
    double fare;

    int busId, routeId, driverId;
    char date[20], depTime[10], arrTime[10], tripStatus[20];
    double tripFare;
    double hoursLeft = 0.0;
    int refundPercent = 0;
    double refundAmount = 0.0;
    const char *refundStatus = "NO_REFUND";
    int confirm;

    if (isStaff)
        listAllBookings();
    else
        listBookingsForCustomer(actorUserId);

    bookingId = readInteger("\nEnter Booking ID to cancel (0 to go back): ", 0, 2147483647);
    if (bookingId <= 0)
        return;

    if (getBookingById(bookingId, &customerId, &tripId, seatNo, sizeof(seatNo),
                       passengerName, sizeof(passengerName), passengerPhone, sizeof(passengerPhone),
                       &passengerAge, &fare, status, sizeof(status),
                       bookingDate, sizeof(bookingDate)) != 1)
    {
        printf("Booking ID %d not found.\n", bookingId);
        return;
    }

    if (!isStaff && customerId != actorUserId)
    {
        printf("Access denied: You can only cancel your own bookings.\n");
        return;
    }

    if (strcmp(status, "CANCELLED") == 0)
    {
        printf("Booking %d is already CANCELLED.\n", bookingId);
        return;
    }

    if (getTripById(tripId, &busId, &routeId, &driverId,
                    date, sizeof(date), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &tripFare, tripStatus, sizeof(tripStatus)) == 1)
    {
        if (strcmp(tripStatus, "COMPLETED") == 0)
        {
            printf("Cannot cancel booking for a COMPLETED trip.\n");
            return;
        }
        if (hoursUntilDeparture(date, depTime, &hoursLeft))
        {
            if (hoursLeft >= 24.0)
            {
                refundPercent = 100;
                refundStatus = "REFUNDED_100";
            }
            else if (hoursLeft >= 6.0)
            {
                refundPercent = 50;
                refundStatus = "REFUNDED_50";
            }
            else
            {
                refundPercent = 0;
                refundStatus = "NO_REFUND";
            }
        }
    }

    refundAmount = fare * (refundPercent / 100.0);

    printf("\n========== CANCELLATION SUMMARY ==========\n");
    printf("Booking ID     : %d\n", bookingId);
    printf("Passenger      : %s (Seat %s)\n", passengerName, seatNo);
    printf("Original Fare  : %.2f\n", fare);
    printf("Hours to Dep.  : %.1f hours\n", hoursLeft);
    printf("Refund Policy  : %d%% (Refund Amount: %.2f)\n", refundPercent, refundAmount);

    confirm = readInteger("Confirm cancellation? (1 = Yes, 0 = No): ", 0, 1);
    if (confirm != 1)
    {
        printf("Cancellation aborted.\n");
        return;
    }

    if (!updateBookingStatus(bookingId, "CANCELLED"))
    {
        printf("Error: Could not update booking status.\n");
        return;
    }

    cancelTicketByBookingId(bookingId);
    if (strcmp(status, "CONFIRMED") == 0)
    {
        updatePaymentStatusForRefund(bookingId, refundStatus);
    }

    printf("Booking %d cancelled. Seat %s is now available. Refund: %.2f (%d%%).\n",
           bookingId, seatNo, refundAmount, refundPercent);
}

void viewTicketWorkflow(int actorUserId, int isStaff)
{
    int bookingId;
    int customerId;

    if (isStaff)
        listAllBookings();
    else
        listBookingsForCustomer(actorUserId);

    bookingId = readInteger("\nEnter Booking ID to view ticket (0 to go back): ", 0, 2147483647);
    if (bookingId <= 0)
        return;

    if (getBookingById(bookingId, &customerId, NULL, NULL, 0, NULL, 0, NULL, 0,
                       NULL, NULL, NULL, 0, NULL, 0) != 1)
    {
        printf("Booking ID %d not found.\n", bookingId);
        return;
    }

    if (!isStaff && customerId != actorUserId)
    {
        printf("Access denied: You can only view your own tickets.\n");
        return;
    }

    displayTicketByBookingId(bookingId);
}

void customerDashboard(int customerId, const char *name)
{
    int choice;

    if (!userExistsByIdAndRole(customerId, "CUSTOMER"))
    {
        printf("Access denied: Active CUSTOMER role required.\n");
        return;
    }

    while (1)
    {
        printf("\n========== CUSTOMER DASHBOARD (%s) ==========\n", name);
        printf("1. Search Available Trips\n");
        printf("2. View All Trips\n");
        printf("3. Book Seats & Make Payment\n");
        printf("4. View My Booking History\n");
        printf("5. View Electronic Ticket\n");
        printf("6. Cancel Booking & View Refund Info\n");
        printf("7. Change Password\n");
        printf("8. Logout\n");
        printf("=============================================\n");

        choice = readInteger("Enter your choice: ", 1, 8);

        if (choice == -1 || choice == 8)
        {
            printf("Logging out...\n");
            return;
        }
        switch (choice)
        {
        case 1:
            searchTrips();
            break;
        case 2:
            listAllTrips();
            break;
        case 3:
            createBookingWorkflow(customerId, 1);
            break;
        case 4:
            listBookingsForCustomer(customerId);
            break;
        case 5:
            viewTicketWorkflow(customerId, 0);
            break;
        case 6:
            cancelBookingWorkflow(customerId, 0);
            break;
        case 7:
            changePassword(customerId);
            break;
        }
    }
}
