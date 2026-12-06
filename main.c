#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void openWebsite(void)
{
#ifdef _WIN32
    system("start \"\" \"https://transport-booking-system-ifuz.vercel.app/\"");
#else
    system("xdg-open \"https://transport-booking-system-ifuz.vercel.app/\"");
#endif
}

/* Function prototypes */
void registerCustomer(void);
int loginUser(int *loggedInId, char *loggedInRole, size_t roleSize, char *loggedInName, size_t nameSize);
void showMessage(void);
int readInteger(const char *prompt, int min, int max);
int initializeDatabase(void);

void customerDashboard(int customerId, const char *name);
void driverDashboard(int driverId, const char *name);
void adminDashboard(int adminId, const char *name);
void operatorDashboard(int operatorId, const char *name);
void bookingAgentDashboard(int agentId, const char *name);

static void showMainMenu(void)
{
    printf("\n========== MAIN MENU ==========\n");
    printf("1. Login\n");
    printf("2. Register (Customer)\n");
    printf("3. GUI\n");
    printf("4. Exit\n");
    printf("===============================\n");
}

static void dispatchDashboard(int userId, const char *role, const char *name)
{
    if (strcmp(role, "CUSTOMER") == 0)
    {
        customerDashboard(userId, name);
    }
    else if (strcmp(role, "DRIVER") == 0)
    {
        driverDashboard(userId, name);
    }
    else if (strcmp(role, "ADMIN") == 0)
    {
        adminDashboard(userId, name);
    }
    else if (strcmp(role, "OPERATOR") == 0)
    {
        operatorDashboard(userId, name);
    }
    else if (strcmp(role, "BOOKING_AGENT") == 0)
    {
        bookingAgentDashboard(userId, name);
    }
    else
    {
        printf("Unknown role '%s'. Access denied.\n", role);
    }
}

int main(void)
{
    int choice;
    srand((unsigned int)time(NULL));

    if (!initializeDatabase())
    {
        printf("Database initialization failed.\n");
        return 1;
    }

    showMessage();

    while (1)
    {
        showMainMenu();

        choice = readInteger("Enter your choice: ", 1, 4);

        if (choice == -1)
        {
            printf("\nInput ended. Exiting application...\n");
            break;
        }

        switch (choice)
        {
        case 1:
        {
            int userId = 0;
            char role[20];
            char name[100];

            if (loginUser(&userId, role, sizeof(role), name, sizeof(name)))
            {
                dispatchDashboard(userId, role, name);
            }
            break;
        }

        case 2:
            registerCustomer();
            break;

        case 3:
            openWebsite();
            break;

        case 4:
            printf("\nThank you for using our system!\n");
            return 0;
        }
    }

    return 0;
}
