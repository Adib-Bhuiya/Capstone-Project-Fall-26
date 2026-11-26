#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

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

/* Function prototypes */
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

/* Function prototype */
void registerCustomer(void);

/* User registration */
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

    /* Personal information */
    if (!readRegistrationField("Enter your name: ", name, sizeof(name)))
        return;

    if (!readRegistrationField("Enter your email: ", email, sizeof(email)))
        return;

    if (!readRegistrationField("Enter your password: ", password, sizeof(password)))
        return;

    if (!readRegistrationField("Enter your phone: ", phone, sizeof(phone)))
        return;

    /* Security questions */
    printf("\n========== SECURITY QUESTIONS ==========\n");

    if (!readRegistrationField(
            "Who is your best friend? ",
            bestFriend,
            sizeof(bestFriend)))
        return;

    if (!readRegistrationField(
            "What is your hobby? ",
            hobby,
            sizeof(hobby)))
        return;

    if (!readRegistrationField(
            "What is your favourite colour? ",
            favouriteColor,
            sizeof(favouriteColor)))
        return;

    /* Save customer account */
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
        printf("Please check your information or email address.\n");
    }
}

static int askSecurityQuestion(
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor)
{
    int question = rand() % 3;
    char answer[100];

    printf("\n========== ACCOUNT RECOVERY ==========\n");

    switch (question)
    {
    case 0:
        printf("Who is your best friend? ");
        break;

    case 1:
        printf("What is your hobby? ");
        break;

    case 2:
        printf("What is your favourite colour? ");
        break;
    }

    if (!readRegistrationField(
            "Your answer: ",
            answer,
            sizeof(answer)))
    {
        return -1;
    }

    switch (question)
    {
    case 0:
        return strcmp(answer, bestFriend) == 0;

    case 1:
        return strcmp(answer, hobby) == 0;

    case 2:
        return strcmp(answer, favouriteColor) == 0;
    }

    return 0;
}

void loginUser(void)
{
    int recoveryResult;
    int id;
    int result;
    int attempts = 0;
    const int maxAttempts = 3;

    char email[100];
    char enteredPassword[100];

    char name[100];
    char storedPassword[100];
    char role[20];
    char status[20];

    char bestFriend[100];
    char hobby[100];
    char favouriteColor[50];

    printf("\n========== USER LOGIN ==========\n");

    /* Collect email */
    if (!readRegistrationField(
            "Enter your email: ",
            email,
            sizeof(email)))
        return;

    /* Retrieve account information */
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
        return;
    }

    if (result == 0)
    {
        printf("\nInvalid email or password.\n");
        return;
    }

    /* Check account status */
    if (strcmp(status, "BLOCKED") == 0)
    {
        printf("\nYour account is BLOCKED.\n");
        printf("You cannot log in.\n");
        return;
    }

    if (strcmp(status, "ACTIVE") != 0)
    {
        printf("\nInvalid account status.\n");
        return;
    }

    /* Allow three password attempts */
    while (attempts < maxAttempts)
    {
        if (!readRegistrationField(
                "Enter your password: ",
                enteredPassword,
                sizeof(enteredPassword)))
            return;

        if (strcmp(enteredPassword, storedPassword) == 0)
        {
            printf("\nLogin successful!\n");
            printf("Welcome, %s!\n", name);
            printf("User ID: %d\n", id);
            printf("Role: %s\n", role);
            return;
        }

        attempts++;

        printf("\nIncorrect password.\n");
        printf("Attempts remaining: %d\n",
               maxAttempts - attempts);
    }

    printf("\nYou have exceeded the maximum login attempts.\n");

    recoveryResult = askSecurityQuestion(
        bestFriend,
        hobby,
        favouriteColor);

    if (recoveryResult == 1)
    {
        printf("\nSecurity answer verified successfully!\n");
        printf("You are authorized to recover your password.\n");
        printf("Password changing will be implemented next.\n");
    }
    else if (recoveryResult == 0)
    {
        printf("\nIncorrect security answer!\n");
        printf("Account blocking will be implemented next.\n");
    }
    else
    {
        printf("\nAccount recovery interrupted.\n");
    }
}
