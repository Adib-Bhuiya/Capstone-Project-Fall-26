#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Validation function prototypes */
static int isValidField(const char *value, size_t maxLength);
static int isValidEmail(const char *email);
static int isValidPhone(const char *phone);
static int isValidRole(const char *role);
static int isValidStatus(const char *status);
typedef struct
{
    int id;
    char name[100];
    char email[100];
    char password[100];
    char phone[20];
    char role[20];
    char status[20];
    char bestFriend[100];
    char hobby[100];
    char favouriteColor[50];

} User;

// generate user IDs
int getNextUserId(void)
{
    FILE *fp;
    char line[1024];
    int maxId = 1000;

    fp = fopen("database/users.txt", "r");

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *token;
        int id;

        token = strtok(line, "|");

        if (token != NULL)
        {
            id = atoi(token);

            if (id > maxId)
            {
                maxId = id;
            }
        }
    }

    fclose(fp);

    return maxId + 1;
}

// an email search function to find duplicate
int emailExists(const char *email)
{
    FILE *fp;
    char line[1024];

    fp = fopen("database/users.txt", "r");

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *token;

        token = strtok(line, "|");

        /* Skip ID */
        token = strtok(NULL, "|");

        /* Get email */
        token = strtok(NULL, "|");

        if (token != NULL && strcmp(token, email) == 0)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);

    return 0;
}

// records the user into database
int saveUser(
    const char *name,
    const char *email,
    const char *password,
    const char *phone,
    const char *role,
    const char *status,
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor)
{
    User user;
    FILE *fp;
    int id;

    /* Check whether email already exists */
    if (emailExists(email) != 0)
    {
        return -1;
    }

    /* Validate field lengths and delimiters */

    if (
        !isValidField(name, sizeof(user.name)) ||
        !isValidField(email, sizeof(user.email)) ||
        !isValidField(password, sizeof(user.password)) ||
        !isValidField(phone, sizeof(user.phone)) ||
        !isValidField(role, sizeof(user.role)) ||
        !isValidField(status, sizeof(user.status)) ||
        !isValidField(bestFriend, sizeof(user.bestFriend)) ||
        !isValidField(hobby, sizeof(user.hobby)) ||
        !isValidField(favouriteColor, sizeof(user.favouriteColor)))
    {
        return -1;
    }

    if (strlen(password) < 6)
        return -1;

    if (!isValidEmail(email))
        return -1;

    if (!isValidPhone(phone))
        return -1;

    if (!isValidRole(role))
        return -1;

    if (!isValidStatus(status))
        return -1;

    /* Check for duplicate email only after validating it */
    /* Check for duplicate email only after validating it */
    if (emailExists(email) != 0)
    {
        return -1;
    }

    /* Generate user ID */
    id = getNextUserId();

    if (id == -1)
    {
        return -1;
    }

    user.id = id;

    /* Copy information into User structure */
    strcpy(user.name, name);
    strcpy(user.email, email);
    strcpy(user.password, password);
    strcpy(user.phone, phone);
    strcpy(user.role, role);
    strcpy(user.status, status);
    strcpy(user.bestFriend, bestFriend);
    strcpy(user.hobby, hobby);
    strcpy(user.favouriteColor, favouriteColor);

    /* Open database in append mode */
    fp = fopen("database/users.txt", "a");

    if (fp == NULL)
    {
        return -1;
    }

    /* Save user record */
    if (fprintf(
            fp,
            "%d|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
            user.id,
            user.name,
            user.email,
            user.password,
            user.phone,
            user.role,
            user.status,
            user.bestFriend,
            user.hobby,
            user.favouriteColor) < 0)
    {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0)
    {
        return -1;
    }

    return user.id;
}

int getUserByEmail(
    const char *email,
    int *id,
    char *name,
    size_t nameSize,
    char *password,
    size_t passwordSize,
    char *role,
    size_t roleSize,
    char *status,
    size_t statusSize,
    char *bestFriend,
    size_t bestFriendSize,
    char *hobby,
    size_t hobbySize,
    char *favouriteColor,
    size_t favouriteColorSize)
{
    FILE *fp;
    char line[1024];

    fp = fopen("database/users.txt", "r");

    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        char *token;
        int count = 0;

        /* Remove newline */
        line[strcspn(line, "\r\n")] = '\0';

        /* Extract all ten fields */
        token = strtok(line, "|");

        while (token != NULL && count < 10)
        {
            fields[count++] = token;
            token = strtok(NULL, "|");
        }

        /* Ignore incomplete or invalid records */
        if (count != 10 || token != NULL)
        {
            continue;
        }

        /* Compare email */
        if (strcmp(fields[2], email) == 0)
        {
            char *endptr;
            long userId;

            userId = strtol(fields[0], &endptr, 10);

            if (*endptr != '\0' || userId < 1 || userId > 2147483647L)
            {
                fclose(fp);
                return -1;
            }

            /* Check destination buffer sizes */
            if (
                strlen(fields[1]) >= nameSize ||
                strlen(fields[3]) >= passwordSize ||
                strlen(fields[5]) >= roleSize ||
                strlen(fields[6]) >= statusSize ||
                strlen(fields[7]) >= bestFriendSize ||
                strlen(fields[8]) >= hobbySize ||
                strlen(fields[9]) >= favouriteColorSize)
            {
                fclose(fp);
                return -1;
            }

            /* Return user information */
            *id = (int)userId;

            strcpy(name, fields[1]);
            strcpy(password, fields[3]);
            strcpy(role, fields[5]);
            strcpy(status, fields[6]);
            strcpy(bestFriend, fields[7]);
            strcpy(hobby, fields[8]);
            strcpy(favouriteColor, fields[9]);

            fclose(fp);

            return 1;
        }
    }

    fclose(fp);

    return 0;
}

/* Checks whether a field is non-empty and safe for TXT storage */
static int isValidField(const char *value, size_t maxLength)
{
    size_t i;

    if (value == NULL || value[0] == '\0')
        return 0;

    if (strlen(value) >= maxLength)
        return 0;

    for (i = 0; value[i] != '\0'; i++)
    {
        if (value[i] == '|' ||
            value[i] == '\n' ||
            value[i] == '\r')
        {
            return 0;
        }
    }

    return 1;
}

// this func can only be used inside this source file
/* Basic email format validation */
static int isValidEmail(const char *email)
{
    const char *at;
    const char *dot;

    if (email == NULL || strchr(email, ' ') != NULL)
        return 0;

    at = strchr(email, '@');

    if (at == NULL || at == email || strchr(at + 1, '@') != NULL)
        return 0;

    dot = strrchr(at, '.');

    if (dot == NULL || dot <= at + 1 || dot[1] == '\0')
        return 0;

    return 1;
}

/* Allows an optional leading + followed by 7–15 digits */
static int isValidPhone(const char *phone)
{
    int digits = 0;
    int i = 0;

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

/* Checks whether the role is supported */
static int isValidRole(const char *role)
{
    return strcmp(role, "CUSTOMER") == 0 ||
           strcmp(role, "DRIVER") == 0 ||
           strcmp(role, "ADMIN") == 0 ||
           strcmp(role, "OPERATOR") == 0 ||
           strcmp(role, "BOOKING_AGENT") == 0;
}

/* Checks whether the account status is supported */
static int isValidStatus(const char *status)
{
    return strcmp(status, "ACTIVE") == 0 ||
           strcmp(status, "BLOCKED") == 0;
}
