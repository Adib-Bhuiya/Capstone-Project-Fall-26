#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* External helpers */
int readInteger(const char *prompt, int min, int max);
int splitCsvLine(char *line, char *fields[], int maxFields);
int writeCsvRow(FILE *fp, const char *fields[], int fieldCount);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
void getCurrentDate(char *out, size_t size);

static int parsePaymentId(const char *str, int *outId)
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

static int getNextPaymentId(void)
{
    FILE *fp = fopen("database/payments.csv", "r");
    char line[512];
    int maxId = 6000;

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[6];
        int id;
        if (splitCsvLine(line, fields, 6) == 6 && parsePaymentId(fields[0], &id))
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

int savePaymentRecord(int bookingId, double amount, const char *method, const char *status)
{
    int id = getNextPaymentId();
    char date[20];
    FILE *fp;

    if (id == -1)
        return 0;

    getCurrentDate(date, sizeof(date));
    fp = fopen("database/payments.csv", "a");
    if (fp == NULL)
        return 0;

    {
        char idStr[20], bIdStr[20], amtStr[30];
        const char *row[6];
        snprintf(idStr, sizeof(idStr), "%d", id);
        snprintf(bIdStr, sizeof(bIdStr), "%d", bookingId);
        snprintf(amtStr, sizeof(amtStr), "%.2f", amount);
        row[0] = idStr;
        row[1] = bIdStr;
        row[2] = amtStr;
        row[3] = method;
        row[4] = status;
        row[5] = date;

        if (!writeCsvRow(fp, row, 6))
        {
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    return id;
}

/* Simulates payment for a batch of bookings (up to 3 attempts). Returns 1 on success, 0 on failure/cancel. */
int processPaymentSession(double totalAmount, char *chosenMethodOut, size_t methodSize)
{
    int attempt;
    const int maxAttempts = 3;

    printf("\n========== PAYMENT SIMULATION ==========\n");
    printf("Total Amount Due: %.2f\n", totalAmount);

    for (attempt = 1; attempt <= maxAttempts; attempt++)
    {
        int choice;
        const char *method;
        int succeeded = 0;

        printf("\nAttempt %d of %d\n", attempt, maxAttempts);
        printf("Select payment method:\n");
        printf("1. CASH\n");
        printf("2. MOBILE_BANKING\n");
        printf("3. CARD\n");
        printf("0. Cancel Payment\n");

        choice = readInteger("Enter choice: ", 0, 3);
        if (choice <= 0)
        {
            printf("Payment cancelled by user.\n");
            return 0;
        }

        if (choice == 1)
        {
            method = "CASH";
            succeeded = 1;
        }
        else if (choice == 2)
        {
            method = "MOBILE_BANKING";
            succeeded = (rand() % 100) < 90;
        }
        else
        {
            method = "CARD";
            succeeded = (rand() % 100) < 90;
        }

        if (succeeded)
        {
            printf("Payment of %.2f via %s SUCCEEDED!\n", totalAmount, method);
            if (chosenMethodOut != NULL && strlen(method) < methodSize)
            {
                strcpy(chosenMethodOut, method);
            }
            return 1;
        }

        printf("Payment via %s FAILED. Please try again.\n", method);
    }

    printf("\nMaximum payment attempts (%d) reached. Payment failed.\n", maxAttempts);
    return 0;
}

int getPaymentStatusByBookingId(int bookingId, char *statusOut, size_t statusSize)
{
    FILE *fp = fopen("database/payments.csv", "r");
    char line[512];

    if (fp == NULL)
        return 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[6];
        if (splitCsvLine(line, fields, 6) == 6 && atoi(fields[1]) == bookingId)
        {
            if (statusOut && strlen(fields[4]) < statusSize)
            {
                strcpy(statusOut, fields[4]);
            }
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

int updatePaymentStatusForRefund(int bookingId, const char *newStatus)
{
    FILE *fp = fopen("database/payments.csv", "r");
    FILE *tmp = fopen("database/payments.tmp", "w");
    char line[512];
    int found = 0;

    if (fp == NULL || tmp == NULL)
    {
        if (fp) fclose(fp);
        if (tmp) { fclose(tmp); remove("database/payments.tmp"); }
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[512];
        char *fields[6];
        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 6) == 6 && atoi(fields[1]) == bookingId)
        {
            const char *row[6];
            found = 1;
            row[0] = fields[0];
            row[1] = fields[1];
            row[2] = fields[2];
            row[3] = fields[3];
            row[4] = newStatus;
            row[5] = fields[5];
            if (!writeCsvRow(tmp, row, 6))
            {
                fclose(fp);
                fclose(tmp);
                remove("database/payments.tmp");
                return 0;
            }
        }
        else
        {
            fputs(line, tmp);
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0 || !found || !replaceFileWithTemp("database/payments.tmp", "database/payments.csv"))
    {
        remove("database/payments.tmp");
        return 0;
    }

    return 1;
}

void listAllPayments(void)
{
    FILE *fp = fopen("database/payments.csv", "r");
    char line[512];
    int count = 0;
    double totalPaid = 0.0;

    if (fp == NULL)
    {
        printf("Error: Could not open payments database.\n");
        return;
    }

    printf("\n%-6s | %-10s | %-10s | %-15s | %-16s | %-12s\n",
           "PAY_ID", "BOOKING_ID", "AMOUNT", "METHOD", "STATUS", "DATE");
    printf("------------------------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[6];
        if (splitCsvLine(line, fields, 6) == 6)
        {
            printf("%-6s | %-10s | %-10s | %-15s | %-16s | %-12s\n",
                   fields[0], fields[1], fields[2], fields[3], fields[4], fields[5]);
            if (strcmp(fields[4], "PAID") == 0)
            {
                totalPaid += atof(fields[2]);
            }
            count++;
        }
    }

    if (count == 0)
    {
        printf("No payment records found.\n");
    }
    else
    {
        printf("------------------------------------------------------------------------------------\n");
        printf("Total Payments: %d | Active Paid Revenue: %.2f\n", count, totalPaid);
    }

    fclose(fp);
}
