#include <stdio.h>
#include <string.h>

/* External helpers */
void changePassword(int userId);
int readInteger(const char *prompt, int min, int max);
int splitCsvLine(char *line, char *fields[], int maxFields);
int userExistsByIdAndRole(int targetId, const char *requiredRole);

void createTrip(void);
void manageTripSchedule(void);
void listAllTrips(void);
void listBuses(void);
void listRoutes(void);
void listPassengersForTrip(int tripId);

static void viewOperationalSummary(void)
{
    FILE *fp;
    char line[512];
    int totalTrips = 0, scheduled = 0, inTransit = 0, completed = 0, delayed = 0;

    fp = fopen("database/trips.csv", "r");
    if (fp != NULL)
    {
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            char *fields[9];
            if (splitCsvLine(line, fields, 9) == 9)
            {
                totalTrips++;
                if (strcmp(fields[8], "SCHEDULED") == 0)
                    scheduled++;
                else if (strcmp(fields[8], "IN_TRANSIT") == 0)
                    inTransit++;
                else if (strcmp(fields[8], "COMPLETED") == 0)
                    completed++;
                else if (strcmp(fields[8], "DELAYED") == 0)
                    delayed++;
            }
        }
        fclose(fp);
    }

    printf("\n========== OPERATIONAL SUMMARY ==========\n");
    printf("Total Trips : %d\n", totalTrips);
    printf("  SCHEDULED : %d\n", scheduled);
    printf("  IN_TRANSIT: %d\n", inTransit);
    printf("  COMPLETED : %d\n", completed);
    printf("  DELAYED   : %d\n", delayed);
    printf("=========================================\n");
}

void operatorDashboard(int operatorId, const char *name)
{
    int choice;

    if (!userExistsByIdAndRole(operatorId, "OPERATOR"))
    {
        printf("Access denied: Active OPERATOR role required.\n");
        return;
    }

    while (1)
    {
        printf("\n========== OPERATOR DASHBOARD (%s) ==========\n", name);
        printf("1. Create Trip\n");
        printf("2. Manage Trip Schedule (Bus / Driver / Time / Status)\n");
        printf("3. View All Operational Schedules\n");
        printf("4. View Buses\n");
        printf("5. View Routes\n");
        printf("6. View Passenger List for a Trip\n");
        printf("7. View Operational Summary\n");
        printf("8. Change Password\n");
        printf("9. Logout\n");
        printf("=============================================\n");

        choice = readInteger("Enter your choice: ", 1, 9);

        if (choice == -1 || choice == 9)
        {
            printf("Logging out...\n");
            return;
        }
        switch (choice)
        {
        case 1:
            createTrip();
            break;
        case 2:
            manageTripSchedule();
            break;
        case 3:
            listAllTrips();
            break;
        case 4:
            listBuses();
            break;
        case 5:
            listRoutes();
            break;
        case 6:
        {
            int tripId;
            listAllTrips();
            tripId = readInteger("\nEnter Trip ID (0 to cancel): ", 0, 2147483647);
            if (tripId > 0)
                listPassengersForTrip(tripId);
            break;
        }
        case 7:
            viewOperationalSummary();
            break;
        case 8:
            changePassword(operatorId);
            break;
        }
    }
}
