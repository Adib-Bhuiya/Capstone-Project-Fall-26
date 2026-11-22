#include <stdio.h>

/* Function prototypes */
void showMessage();
int readInteger(const char *prompt, int min, int max);
int initializeDatabase();

void showMainMenu()
{
    printf("\n========== MAIN MENU ==========\n");
    printf("1. Login\n");
    printf("2. Register\n");
    printf("3. Exit\n");
    printf("===============================\n");
}

int main()
{
    int choice;

    /* Initialize database */
    if (!initializeDatabase())
    {
        printf("Database initialization failed.\n");
        return 1;
    }

    /* Display application title */
    showMessage();

    /* Main menu loop */
    while (1)
    {
        showMainMenu();

        choice = readInteger("Enter your choice: ", 1, 3);

        if (choice == -1)
        {
            printf("\nInput ended. Exiting application...\n");
            break;
        }

        switch (choice)
        {
            case 1:
                printf("\nLogin functionality coming soon.\n");
                break;

            case 2:
                printf("\nRegistration functionality coming soon.\n");
                break;

            case 3:
                printf("\nThank you for using our system!\n");
                return 0;
        }
    }

    return 0;
}