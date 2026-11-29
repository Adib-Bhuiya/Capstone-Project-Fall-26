#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int readStrongPassword(const char *prompt, char *output, int size);
int readPassword(const char *prompt, char *output, int size);
int verifySecret(const char *secret, const char *storedHash);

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
    size_t favouriteColorSize);

int readString(const char *prompt, char *output, int size);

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

void handleAccountRecovery(
    int userId,
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor);

static int readRegistrationField(
    const char *prompt,
    char *output,
    int size)
{
    while (1)
    {
        if (readString(prompt, output, size))
        {
            return 1;
        }

        if (feof(stdin))
        {
            return 0;
        }
    }
}

/* Public customer registration (CUSTOMER role only) */
void registerCustomer(void)
{
    char name[100];
    char email[100];
    char password[100];
    char phone[20];

    char bestFriend[100];
    char hobby[100];
    char favouriteColor[50];

    int result;

    printf("\n========== CUSTOMER REGISTRATION ==========\n");

    if (!readRegistrationField("Enter your name: ", name, sizeof(name)))
        return;

    if (!readRegistrationField("Enter your email: ", email, sizeof(email)))
        return;

    if (!readStrongPassword("Enter a strong password: ", password, sizeof(password)))
    return;

    if (!readRegistrationField("Enter your phone: ", phone, sizeof(phone)))
        return;

    printf("\n========== SECURITY QUESTIONS ==========\n");

    if (!readRegistrationField("Who is your best friend? ", bestFriend, sizeof(bestFriend)))
        return;

    if (!readRegistrationField("What is your hobby? ", hobby, sizeof(hobby)))
        return;

    if (!readRegistrationField("What is your favourite colour? ", favouriteColor, sizeof(favouriteColor)))
        return;

    result = saveUser(
        name,
        email,
        password,
        phone,
        "CUSTOMER",
        "ACTIVE",
        bestFriend,
        hobby,
        favouriteColor);

    if (result > 0)
    {
        printf("\nRegistration successful!\n");
        printf("Your User ID is: %d\n", result);
    }
    else
    {
        printf("\nRegistration failed.\n");
        printf("Please check your information (valid email, 7-15 digit phone, password >= 6 chars, unique email).\n");
    }
}

/* Unified login for all five roles */
int loginUser(
    int *loggedInId,
    char *loggedInRole,
    size_t roleSize,
    char *loggedInName,
    size_t nameSize)
{
    int id;
    int result;
    int attempts = 0;
    const int maxAttempts = 3;

    char email[100];
    char enteredPassword[100];

    char name[100];
    char storedPassword[128];
    char role[20];
    char status[20];

    char bestFriend[128];
    char hobby[128];
    char favouriteColor[128];

    printf("\n========== USER LOGIN ==========\n");

    if (!readRegistrationField("Enter your email: ", email, sizeof(email)))
        return 0;

    result = getUserByEmail(
        email,
        &id,
        name,
        sizeof(name),
        storedPassword,
        sizeof(storedPassword),
        role,
        sizeof(role),
        status,
        sizeof(status),
        bestFriend,
        sizeof(bestFriend),
        hobby,
        sizeof(hobby),
        favouriteColor,
        sizeof(favouriteColor));

    if (result == -1)
    {
        printf("\nDatabase error. Please try again later.\n");
        return 0;
    }

    if (result == 0)
    {
        printf("\nInvalid email or password.\n");
        return 0;
    }

    if (strcmp(status, "BLOCKED") == 0)
    {
        printf("\nYour account is BLOCKED.\n");
        printf("You cannot log in.\n");
        return 0;
    }

    if (strcmp(status, "ACTIVE") != 0)
    {
        printf("\nInvalid account status.\n");
        return 0;
    }

    while (attempts < maxAttempts)
    {
        if (!readPassword("Enter your password: ", enteredPassword, sizeof(enteredPassword)))
            return 0;

        if (verifySecret(enteredPassword, storedPassword))
        {
            printf("\nLogin successful!\n");
            printf("Welcome, %s!\n", name);
            printf("User ID: %d\n", id);
            printf("Role: %s\n", role);

            if (loggedInId != NULL)
                *loggedInId = id;
            if (loggedInRole != NULL && strlen(role) < roleSize)
                strcpy(loggedInRole, role);
            if (loggedInName != NULL && strlen(name) < nameSize)
                strcpy(loggedInName, name);

            return 1;
        }

        attempts++;
        printf("\nIncorrect password.\n");
        printf("Attempts remaining: %d\n", maxAttempts - attempts);
    }

    printf("\nYou have exceeded the maximum login attempts.\n");
    handleAccountRecovery(id, bestFriend, hobby, favouriteColor);
    return 0;
}
