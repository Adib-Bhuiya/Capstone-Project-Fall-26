
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// User structure
struct User
{
    int id;
    char name[50];
    char email[50];
    char password[30];
    char phone[20];
    char role[15];
    char status[15];

    char bestFriend[50];
    char hobby[50];
    char favouriteColor[30];
};

// Function declarations
void registerCustomer();
void loginUser();
int emailExists(char email[]);
int getNextUserId();
int readInput(char prompt[], char input[], int size);
int isValidEmail(char email[]);

// Read user input safely
int readInput(char prompt[], char input[], int size)
{

    printf("%s", prompt);

    if (fgets(input, size, stdin) == NULL)
    {
        return 0;
    }

    // Detect input that exceeded the buffer
    if (strchr(input, '\n') == NULL)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
        printf("Input is too long!\n");
        return 0;
    }

    input[strcspn(input, "\n")] = '\0';

    if (strlen(input) == 0 || strchr(input, '|') != NULL)
    {
        printf("Input cannot be empty or contain '|'.\n");
        return 0;
    }

    return 1;
}

// Basic email validation
int isValidEmail(char email[])
{

    char *at = strchr(email, '@');
    char *dot = strrchr(email, '.');

    if (at == NULL || dot == NULL)
    {
        return 0;
    }

    if (at == email || dot < at + 2 || dot[1] == '\0')
    {
        return 0;
    }

    return 1;
}

// Check whether email already exists
int emailExists(char email[])
{

    FILE *file = fopen("database/users.txt", "r");

    if (file == NULL)
    {
        return 0;
    }

    char line[256];

    while (fgets(line, sizeof(line), file))
    {

        char *token = strtok(line, "|");

        token = strtok(NULL, "|"); // Name
        token = strtok(NULL, "|"); // Email

        if (token != NULL)
        {

            token[strcspn(token, "\r\n")] = '\0';

            if (strcmp(token, email) == 0)
            {
                fclose(file);
                return 1;
            }
        }
    }

    fclose(file);
    return 0;
}

// Generate the next user ID
int getNextUserId()
{

    FILE *file = fopen("database/users.txt", "r");

    if (file == NULL)
    {
        return 1001;
    }

    char line[256];
    int id;
    int maxId = 1000;

    while (fgets(line, sizeof(line), file))
    {

        if (sscanf(line, "%d|", &id) == 1)
        {

            if (id > maxId)
            {
                maxId = id;
            }
        }
    }

    fclose(file);

    return maxId + 1;
}

// Customer registration
void registerCustomer()
{

    struct User user;

    printf("\n========================================\n");
    printf("          CUSTOMER REGISTRATION\n");
    printf("========================================\n");

    if (!readInput("Enter Name: ", user.name, sizeof(user.name)))
        return;

    if (!readInput("Enter Email: ", user.email, sizeof(user.email)))
        return;

    if (!isValidEmail(user.email))
    {
        printf("Invalid email address!\n");
        return;
    }

    if (emailExists(user.email))
    {
        printf("This email is already registered!\n");
        return;
    }

    if (!readInput("Enter Phone: ", user.phone, sizeof(user.phone)))
        return;

    if (!readInput("Enter Password: ", user.password, sizeof(user.password)))
        return;

    if (strlen(user.password) < 5)
    {
        printf("Password must contain at least 5 characters.\n");
        return;
    }
    printf("\n--- Security Questions ---\n");

    if (!readInput("1. Who is your best friend? ",
                   user.bestFriend, sizeof(user.bestFriend)))
    {
        return;
    }

    if (!readInput("2. What is your hobby? ",
                   user.hobby, sizeof(user.hobby)))
    {
        return;
    }

    if (!readInput("3. What is your favourite color? ",
                   user.favouriteColor, sizeof(user.favouriteColor)))
    {
        return;
    }

    // Automatically assign user information
    user.id = getNextUserId();

    strcpy(user.role, "CUSTOMER");
    strcpy(user.status, "ACTIVE");

    // Open database file in append mode
    FILE *file = fopen("database/users.txt", "a");

    if (file == NULL)
    {
        printf("Error: Cannot open users.txt!\n");
        printf("Make sure the database folder exists.\n");
        return;
    }

    // Save user information
    fprintf(file, "%d|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
        user.id, user.name, user.email, user.password, user.phone, user.role, user.status,
        user.bestFriend, user.hobby, user.favouriteColor);

    fclose(file);

    printf("\nRegistration Successful!\n");
    printf("Your User ID: %d\n", user.id);
}


void loginUser()
{
    char email[50];
    char password[30];
    char savedPassword[30];
    char savedName[50];
    char savedRole[15];
    char savedStatus[15];

    char line[512];
    int userFound = 0;

    FILE *fp;

    printf("\n========== USER LOGIN ==========\n");

    // Step 1: Get email
    if (!readInput("Enter email: ", email, sizeof(email)))
    {
        return;
    }

    // Step 2: Open user database
    fp = fopen("database/users.txt", "r");

    if (fp == NULL)
    {
        printf("No user records found. Please register first.\n");
        return;
    }

    // Step 3: Search for the email
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *id;
        char *name;
        char *savedEmail;
        char *passwordField;
        char *phone;
        char *role;
        char *status;

        id = strtok(line, "|");
        name = strtok(NULL, "|");
        savedEmail = strtok(NULL, "|");
        passwordField = strtok(NULL, "|");
        phone = strtok(NULL, "|");
        role = strtok(NULL, "|");
        status = strtok(NULL, "|\r\n");

        if (id == NULL || name == NULL ||
            savedEmail == NULL || passwordField == NULL ||
            phone == NULL || role == NULL || status == NULL)
        {
            continue;
        }

        if (strcmp(email, savedEmail) == 0)
        {
            strcpy(savedName, name);
            strcpy(savedPassword, passwordField);
            strcpy(savedRole, role);
            strcpy(savedStatus, status);

            userFound = 1;
            break;
        }
    }

    fclose(fp);

    // Step 4: Check whether email exists
    if (!userFound)
    {
        printf("\nInvalid email or password.\n");
        return;
    }

    // Step 5: Check account status
    if (strcmp(savedStatus, "BLOCKED") == 0)
    {
        printf("\nYour account has been BLOCKED.\n");
        printf("You cannot log in.\n");
        return;
    }

    if (strcmp(savedStatus, "ACTIVE") != 0)
    {
        printf("\nYour account is not active.\n");
        return;
    }

    // Step 6: Allow three password attempts
    for (int attempt = 1; attempt <= 3; attempt++)
    {
        printf("\nLogin Attempt %d of 3\n", attempt);

        if (!readInput("Enter password: ", password, sizeof(password)))
        {
            return;
        }

        if (strcmp(password, savedPassword) == 0)
        {
            printf("\nLogin successful!\n");
            printf("Welcome, %s!\n", savedName);
            printf("Your role: %s\n", savedRole);
            return;
        }

        printf("Incorrect password!\n");
    }

    // Step 7: Three attempts exhausted
    printf("\nYou have used all 3 login attempts.\n");
    printf("Security verification will be required.\n");

    // Security question verification will be added next.
}


// Main menu
int main()
{

    char input[20];
    int choice;

    while (1)
    {

        printf("\n========================================\n");
        printf("       TRANSPORT BOOKING SYSTEM\n");
        printf("========================================\n");

        printf("1. Login\n");
        printf("2. Register\n");
        printf("3. Exit\n");

        printf("----------------------------------------\n");

        if (!readInput("Enter your choice: ", input, sizeof(input)))
        {
            continue;
        }

        char *end;
        long value = strtol(input, &end, 10);

        if (*end != '\0' || value < 1 || value > 3)
        {
            printf("Invalid choice! Try again.\n");
            continue;
        }

        choice = (int)value;

        switch (choice)
        {

        case 1:
            loginUser();
            break;

        case 2:
            registerCustomer();
            break;

        case 3:
            printf("\nThank you for using our system!\n");
            return 0;
        }
    }
}
