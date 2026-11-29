#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* External helpers */
int isStrongPassword(const char *password);
int splitPipeLine(char *line, char *fields[], int maxFields);
int replaceFileWithTemp(const char *tempPath, const char *targetPath);
int splitCsvLine(char *line, char *fields[], int maxFields);
int writeCsvField(FILE *fp, const char *field);
int writeCsvRow(FILE *fp, const char *fields[], int fieldCount);

/* Validation function prototypes */
static int isValidField(const char *value, size_t maxLength);
static int isValidEmail(const char *email);
static int isValidPhone(const char *phone);
static int isValidRole(const char *role);
static int isValidStatus(const char *status);

int hashSecret(
    const char *secret,
    char *output,
    size_t outputSize);
typedef struct
{
    int id;
    char name[100];
    char email[100];
    char password[128];
    char phone[20];
    char role[20];
    char status[20];
    char bestFriend[128];
    char hobby[128];
    char favouriteColor[128];
} User;

static int parseUserId(const char *str, int *outId)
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

/* Generate next user ID starting from 1001 */
int getNextUserId(void)
{
    FILE *fp;
    char line[1024];
    int maxId = 1000;

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int id;
        if (splitCsvLine(line, fields, 10) == 10 && parseUserId(fields[0], &id))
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

static int equalsIgnoreCase(const char *a, const char *b)
{
    size_t i = 0;
    if (a == NULL || b == NULL)
        return 0;

    while (a[i] != '\0' && b[i] != '\0')
    {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

/* Check whether an email already exists (case-insensitive) */
int emailExists(const char *email)
{
    FILE *fp;
    char line[1024];

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitCsvLine(line, fields, 10) == 10 && equalsIgnoreCase(fields[2], email))
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Save a new user record into database */

/* Save a new user record with hashed credentials */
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

    if (!isValidField(name, sizeof(user.name)) ||
        !isValidField(email, sizeof(user.email)) ||
        !isValidField(password, 100) ||
        !isValidField(phone, sizeof(user.phone)) ||
        !isValidField(role, sizeof(user.role)) ||
        !isValidField(status, sizeof(user.status)) ||
        !isValidField(bestFriend, 100) ||
        !isValidField(hobby, 100) ||
        !isValidField(favouriteColor, 50))
    {
        return -1;
    }
    if (!isStrongPassword(password))
    {
        printf("\nPassword must meet all security requirements:\n");
        printf("- At least 8 characters\n");
        printf("- At least one uppercase letter\n");
        printf("- At least one lowercase letter\n");
        printf("- At least one number\n");
        printf("- At least one special character\n");
        return -1;
    }
    if (!isValidEmail(email) ||
        !isValidPhone(phone) ||
        !isValidRole(role) ||
        !isValidStatus(status))
    {
        return -1;
    }

    if (emailExists(email) != 0)
        return -1;

    id = getNextUserId();
    if (id == -1)
        return -1;

    user.id = id;

    strcpy(user.name, name);
    strcpy(user.email, email);
    strcpy(user.phone, phone);
    strcpy(user.role, role);
    strcpy(user.status, status);

    /* Hash password and all three security answers */
    if (!hashSecret(password, user.password, sizeof(user.password)) ||
        !hashSecret(bestFriend, user.bestFriend, sizeof(user.bestFriend)) ||
        !hashSecret(hobby, user.hobby, sizeof(user.hobby)) ||
        !hashSecret(favouriteColor, user.favouriteColor,
                    sizeof(user.favouriteColor)))
    {
        printf("Error: Could not securely hash account credentials.\n");
        return -1;
    }

    fp = fopen("database/users.csv", "a");
    if (fp == NULL)
        return -1;

    {
        char idStr[20];
        const char *row[10];
        snprintf(idStr, sizeof(idStr), "%d", user.id);
        row[0] = idStr;
        row[1] = user.name;
        row[2] = user.email;
        row[3] = user.password;
        row[4] = user.phone;
        row[5] = user.role;
        row[6] = user.status;
        row[7] = user.bestFriend;
        row[8] = user.hobby;
        row[9] = user.favouriteColor;

        if (!writeCsvRow(fp, row, 10))
        {
            fclose(fp);
            return -1;
        }
    }

    if (fclose(fp) != 0)
        return -1;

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

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int count = splitCsvLine(line, fields, 10);

        if (count != 10)
        {
            continue;
        }

        if (equalsIgnoreCase(fields[2], email))
        {
            int userId;
            if (!parseUserId(fields[0], &userId))
            {
                fclose(fp);
                return -1;
            }

            if (strlen(fields[1]) >= nameSize ||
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

            *id = userId;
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

int getUserById(
    int targetId,
    char *name,
    size_t nameSize,
    char *email,
    size_t emailSize,
    char *phone,
    size_t phoneSize,
    char *role,
    size_t roleSize,
    char *status,
    size_t statusSize)
{
    FILE *fp;
    char line[1024];

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int userId;

        if (splitCsvLine(line, fields, 10) != 10)
        {
            continue;
        }

        if (parseUserId(fields[0], &userId) && userId == targetId)
        {
            if (name != NULL && strlen(fields[1]) < nameSize)
                strcpy(name, fields[1]);
            if (email != NULL && strlen(fields[2]) < emailSize)
                strcpy(email, fields[2]);
            if (phone != NULL && strlen(fields[4]) < phoneSize)
                strcpy(phone, fields[4]);
            if (role != NULL && strlen(fields[5]) < roleSize)
                strcpy(role, fields[5]);
            if (status != NULL && strlen(fields[6]) < statusSize)
                strcpy(status, fields[6]);

            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}


int getUserPasswordHashById(
    int targetId,
    char *passwordHash,
    size_t hashSize)
{
    FILE *fp;
    char line[1024];

    if (passwordHash == NULL || hashSize == 0)
        return -1;

    passwordHash[0] = '\0';

    fp = fopen("database/users.csv", "r");

    if (fp == NULL)
        return -1;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int userId;

        if (splitCsvLine(line, fields, 10) != 10)
            continue;

        if (parseUserId(fields[0], &userId) && userId == targetId)
        {
            if (strlen(fields[3]) >= hashSize)
            {
                fclose(fp);
                return -1;
            }

            strcpy(passwordHash, fields[3]);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}


int userExistsByIdAndRole(int targetId, const char *requiredRole)
{
    char role[20];
    char status[20];

    if (getUserById(targetId, NULL, 0, NULL, 0, NULL, 0, role, sizeof(role), status, sizeof(status)) != 1)
    {
        return 0;
    }

    return strcmp(role, requiredRole) == 0 && strcmp(status, "ACTIVE") == 0;
}

static int rewriteUserField(int targetId, int fieldIndex, const char *newValue)
{
    FILE *fp;
    FILE *tmp;
    char line[1024];
    int found = 0;

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
    {
        return 0;
    }

    tmp = fopen("database/users.tmp", "w");
    if (tmp == NULL)
    {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char copy[1024];
        char *fields[10];
        int userId;

        strcpy(copy, line);
        if (splitCsvLine(copy, fields, 10) == 10 &&
            parseUserId(fields[0], &userId) &&
            userId == targetId)
        {
            const char *row[10];
            int i;
            found = 1;
            fields[fieldIndex] = (char *)newValue;
            for (i = 0; i < 10; i++)
                row[i] = fields[i];
            if (!writeCsvRow(tmp, row, 10))
            {
                fclose(fp);
                fclose(tmp);
                remove("database/users.tmp");
                return 0;
            }
        }
        else
        {
            if (fputs(line, tmp) == EOF)
            {
                fclose(fp);
                fclose(tmp);
                remove("database/users.tmp");
                return 0;
            }
        }
    }

    fclose(fp);
    if (fclose(tmp) != 0)
    {
        remove("database/users.tmp");
        return 0;
    }

    if (!found)
    {
        remove("database/users.tmp");
        return 0;
    }

    return replaceFileWithTemp("database/users.tmp", "database/users.csv");
}

static int isPbkdf2Hash(const char *value)
{
    return strncmp(value, "pbkdf2-sha256$", 13) == 0;
}

int migrateUserCredentials(void)
{
    FILE *fp;
    FILE *tmp;
    char line[2048];
    int success = 1;

    fp = fopen("database/users.csv", "r");
    if (fp == NULL)
        return 0;

    tmp = fopen("database/users.tmp", "w");
    if (tmp == NULL)
    {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char parseLine[2048];
        char *fields[10];
        char *hashFields[4];
        char *outputFields[10];
        char hashes[4][128];
        int count;
        int i;

        if (strchr(line, '\n') == NULL && !feof(fp))
        {
            success = 0;
            break;
        }

        if (line[0] == '\n' || line[0] == '\r')
            continue;

        strcpy(parseLine, line);

        /* Try the existing pipe-delimited format first. */
        count = splitPipeLine(parseLine, fields, 10);

        /* If it isn't a valid 10-field pipe record, try CSV. */
        if (count != 10)
        {
            strcpy(parseLine, line);
            count = splitCsvLine(parseLine, fields, 10);
        }

        if (count != 10)
        {
            success = 0;
            break;
        }

        hashFields[0] = fields[3];
        hashFields[1] = fields[7];
        hashFields[2] = fields[8];
        hashFields[3] = fields[9];

        for (i = 0; i < 4; i++)
        {
            if (!isPbkdf2Hash(hashFields[i]))
            {
                if (!hashSecret(
                        hashFields[i],
                        hashes[i],
                        sizeof(hashes[i])))
                {
                    success = 0;
                    break;
                }

                hashFields[i] = hashes[i];
            }
        }

        if (!success)
            break;

        outputFields[0] = fields[0];
        outputFields[1] = fields[1];
        outputFields[2] = fields[2];
        outputFields[3] = hashFields[0];
        outputFields[4] = fields[4];
        outputFields[5] = fields[5];
        outputFields[6] = fields[6];
        outputFields[7] = hashFields[1];
        outputFields[8] = hashFields[2];
        outputFields[9] = hashFields[3];

        for (i = 0; i < 10; i++)
        {
            if (i > 0 && fputc(',', tmp) == EOF)
            {
                success = 0;
                break;
            }

            if (!writeCsvField(tmp, outputFields[i]))
            {
                success = 0;
                break;
            }
        }

        if (!success || fputc('\n', tmp) == EOF)
        {
            success = 0;
            break;
        }
    }

    if (ferror(fp))
        success = 0;

    if (fclose(fp) != 0)
        success = 0;

    if (fclose(tmp) != 0)
        success = 0;

    if (!success)
    {
        remove("database/users.tmp");
        return 0;
    }

    return replaceFileWithTemp(
        "database/users.tmp",
        "database/users.csv");
}

int updateUserPassword(int userId, const char *newPassword)
{
    char passwordHash[128];
    if (!isValidField(newPassword, 100) ||
        !isStrongPassword(newPassword))
    {
        printf("\nPassword does not meet the security requirements.\n");
        return 0;
    }

    if (!hashSecret(
            newPassword,
            passwordHash,
            sizeof(passwordHash)))
    {
        printf("Error: Could not hash the new password.\n");
        return 0;
    }

    return rewriteUserField(userId, 3, passwordHash);
}

int updateUserStatus(int userId, const char *newStatus)
{
    if (!isValidStatus(newStatus))
    {
        return 0;
    }
    return rewriteUserField(userId, 6, newStatus);
}

void listAllUsers(void)
{
    FILE *fp = fopen("database/users.csv", "r");
    char line[1024];
    int count = 0;

    if (fp == NULL)
    {
        printf("Error: Could not open users database.\n");
        return;
    }

    printf("\n%-6s | %-20s | %-25s | %-15s | %-14s | %-8s\n",
           "ID", "NAME", "EMAIL", "PHONE", "ROLE", "STATUS");
    printf("--------------------------------------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        if (splitCsvLine(line, fields, 10) == 10)
        {
            printf("%-6s | %-20.20s | %-25.25s | %-15.15s | %-14.14s | %-8s\n",
                   fields[0], fields[1], fields[2], fields[4], fields[5], fields[6]);
            count++;
        }
    }

    if (count == 0)
    {
        printf("No users found.\n");
    }

    fclose(fp);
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

/* Validates DIU student ID pattern: XXX-XX-XXX where X is a digit */
static int isValidDiuStudentId(const char *local, size_t len)
{
    size_t i;

    if (local == NULL || len != 10)
        return 0;

    if (local[3] != '-' || local[6] != '-')
        return 0;

    for (i = 0; i < 10; i++)
    {
        if (i == 3 || i == 6)
            continue;
        if (local[i] < '0' || local[i] > '9')
            return 0;
    }

    return 1;
}

/* Email format validation (enforces XXX-XX-XXX@diu.edu.bd for DIU student emails,
   while preserving standard validation for other legitimate addresses) */
static int isValidEmail(const char *email)
{
    const char *at;
    const char *dot;
    const char *domain;
    size_t localLen;
    int isDiuDomain;
    int isDiuIdFormat;

    if (email == NULL || strchr(email, ' ') != NULL)
        return 0;

    at = strchr(email, '@');

    if (at == NULL || at == email || strchr(at + 1, '@') != NULL)
        return 0;

    dot = strrchr(at, '.');

    if (dot == NULL || dot <= at + 1 || dot[1] == '\0')
        return 0;

    localLen = (size_t)(at - email);
    domain = at + 1;
    isDiuDomain = equalsIgnoreCase(domain, "diu.edu.bd");
    isDiuIdFormat = isValidDiuStudentId(email, localLen);

    if (isDiuDomain)
        return isDiuIdFormat;

    if (isDiuIdFormat)
        return 0;

    return 1;
}

/* Allows an optional leading + followed by 7-15 digits */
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
