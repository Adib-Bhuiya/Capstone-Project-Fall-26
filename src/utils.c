#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <time.h>

void showMessage(void)
{
    printf("\n================================\n");
    printf("   TRANSPORT BOOKING SYSTEM\n");
    printf("================================\n");
}

int readString(const char *prompt, char *output, int size)
{
    int ch;
    size_t length;

    printf("%s", prompt);

    if (fgets(output, size, stdin) == NULL)
    {
        return 0;
    }

    length = strlen(output);

    if (length > 0 && output[length - 1] == '\n')
    {
        output[length - 1] = '\0';
    }
    else
    {
        ch = getchar();

        if (ch != '\n' && ch != EOF)
        {
            while (ch != '\n' && ch != EOF)
            {
                ch = getchar();
            }

            printf("Input is too long. Please try again.\n");
            return 0;
        }
    }

    if (output[0] == '\0')
    {
        printf("Input cannot be empty.\n");
        return 0;
    }

    return 1;
}

int readInteger(const char *prompt, int min, int max)
{
    char input[100];
    char *endptr;
    long value;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            return -1;
        }

        errno = 0;
        value = strtol(input, &endptr, 10);

        if (endptr == input || (*endptr != '\n' && *endptr != '\0'))
        {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (errno == ERANGE || value < INT_MIN || value > INT_MAX)
        {
            printf("Number is too large or too small.\n");
            continue;
        }

        if (value < min || value > max)
        {
            printf("Please enter a number between %d and %d.\n", min, max);
            continue;
        }

        return (int)value;
    }
}

int readDouble(const char *prompt, double min, double max, double *out)
{
    char input[100];
    char *endptr;
    double value;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            return 0;
        }

        errno = 0;
        value = strtod(input, &endptr);

        if (endptr == input || (*endptr != '\n' && *endptr != '\0'))
        {
            printf("Invalid input. Please enter a valid number.\n");
            continue;
        }

        if (errno == ERANGE)
        {
            printf("Number is out of range.\n");
            continue;
        }

        if (value < min || value > max)
        {
            printf("Please enter a number between %.2f and %.2f.\n", min, max);
            continue;
        }

        *out = value;
        return 1;
    }
}

/* Splits a '|' delimited line into fields without collapsing empty fields */
int splitPipeLine(char *line, char *fields[], int maxFields)
{
    int count = 0;
    char *start = line;
    char *sep;

    if (line == NULL || line[0] == '\0')
    {
        return 0;
    }

    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0')
    {
        return 0;
    }

    while (count < maxFields)
    {
        fields[count++] = start;
        sep = strchr(start, '|');
        if (sep == NULL)
        {
            break;
        }
        *sep = '\0';
        start = sep + 1;
        if (count == maxFields)
        {
            /* More fields than maxFields */
            return -1;
        }
    }

    return count;
}

static int isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int isValidDate(const char *date)
{
    int year, month, day;
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i;

    if (date == NULL || strlen(date) != 10)
    {
        return 0;
    }

    if (date[4] != '-' || date[7] != '-')
    {
        return 0;
    }

    for (i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7)
            continue;
        if (date[i] < '0' || date[i] > '9')
            return 0;
    }

    year = atoi(date);
    month = atoi(date + 5);
    day = atoi(date + 8);

    if (year < 2000 || year > 2100 || month < 1 || month > 12)
    {
        return 0;
    }

    if (month == 2 && isLeapYear(year))
    {
        daysInMonth[1] = 29;
    }

    return day >= 1 && day <= daysInMonth[month - 1];
}

int isValidTime(const char *timeStr)
{
    int hour, minute;
    int i;

    if (timeStr == NULL || strlen(timeStr) != 5 || timeStr[2] != ':')
    {
        return 0;
    }

    for (i = 0; i < 5; i++)
    {
        if (i == 2)
            continue;
        if (timeStr[i] < '0' || timeStr[i] > '9')
            return 0;
    }

    hour = atoi(timeStr);
    minute = atoi(timeStr + 3);

    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

void getCurrentDate(char *out, size_t size)
{
    time_t now = time(NULL);
    struct tm *tmNow = localtime(&now);

    if (tmNow == NULL || size < 11)
    {
        if (size > 0)
            out[0] = '\0';
        return;
    }

    snprintf(out, size, "%04d-%02d-%02d",
             tmNow->tm_year + 1900,
             tmNow->tm_mon + 1,
             tmNow->tm_mday);
}

int parseDateTimeToTimeT(const char *date, const char *timeStr, time_t *out)
{
    struct tm t;
    time_t result;

    if (!isValidDate(date) || !isValidTime(timeStr))
    {
        return 0;
    }

    memset(&t, 0, sizeof(t));
    t.tm_year = atoi(date) - 1900;
    t.tm_mon = atoi(date + 5) - 1;
    t.tm_mday = atoi(date + 8);
    t.tm_hour = atoi(timeStr);
    t.tm_min = atoi(timeStr + 3);
    t.tm_sec = 0;
    t.tm_isdst = -1;

    result = mktime(&t);
    if (result == (time_t)-1)
    {
        return 0;
    }

    *out = result;
    return 1;
}

int hoursUntilDeparture(const char *date, const char *timeStr, double *hoursOut)
{
    time_t depTime;
    time_t now = time(NULL);

    if (!parseDateTimeToTimeT(date, timeStr, &depTime))
    {
        return 0;
    }

    *hoursOut = difftime(depTime, now) / 3600.0;
    return 1;
}

int timesOverlap(const char *start1, const char *end1, const char *start2, const char *end2)
{
    return strcmp(start1, end2) < 0 && strcmp(start2, end1) < 0;
}
