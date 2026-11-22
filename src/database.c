#include <stdio.h>

int initializeDatabase()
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

    int totalFiles = sizeof(files) / sizeof(files[0]);

    for (int i = 0; i < totalFiles; i++)
    {
        FILE *fp = fopen(files[i], "a");

        if (fp == NULL)
        {
            printf("Error: Could not initialize %s\n", files[i]);
            return 0;
        }

        fclose(fp);
    }

    return 1;
}