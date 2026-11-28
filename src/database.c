#include <stdio.h>
#include <string.h>

int splitPipeLine(char *line, char *fields[], int maxFields);
int migrateUserCredentials(void);

int saveUser(
    const char *name,
    const char *email,
    const char *password,
    const char *phone,
    const char *role,
    const char *status,
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor);

static int hasAdminAccount(void)
{
    FILE *fp = fopen("database/users.txt", "r");
    char line[1024];

    if (fp == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *fields[10];
        int count = splitPipeLine(line, fields, 10);
        if (count == 10 && strcmp(fields[5], "ADMIN") == 0)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

int initializeDatabase(void)
{
    const char *files[] = {
        "database/users.txt",
        "database/buses.txt",
        "database/routes.txt",
        "database/trips.txt",
        "database/bookings.txt",
        "database/payments.txt",
        "database/tickets.txt"
    };

    int totalFiles = (int)(sizeof(files) / sizeof(files[0]));
    int i;

    for (i = 0; i < totalFiles; i++)
    {
        FILE *fp = fopen(files[i], "a");

        if (fp == NULL)
        {
            printf("Error: Could not initialize %s\n", files[i]);
            return 0;
        }

        if (fclose(fp) != 0)
        {
            printf("Error: Could not close %s\n", files[i]);
            return 0;
        }
    }

    if (!migrateUserCredentials())
{
    printf("Error: Could not migrate user credentials.\n");
    return 0;
}

    /* Seed default ADMIN account if none exists */
    if (!hasAdminAccount())
    {
        if (saveUser(
                "System Admin",
                "admin@transport.com",
                "admin123",
                "01700000001",
                "ADMIN",
                "ACTIVE",
                "admin",
                "management",
                "blue") <= 0)
        {
            printf("Warning: Could not seed default admin account.\n");
        }
    }

    return 1;
}

int replaceFileWithTemp(const char *tempPath, const char *targetPath)
{
    if (rename(tempPath, targetPath) != 0)
    {
        remove(tempPath);
        return 0;
    }
    return 1;
}
