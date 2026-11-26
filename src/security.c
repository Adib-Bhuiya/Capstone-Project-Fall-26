#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int readString(const char *prompt, char *output, int size);
int updateUserPassword(int userId, const char *newPassword);
int updateUserStatus(int userId, const char *newStatus);

static int readInputLoop(const char *prompt, char *output, int size)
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
        printf("Security Question: Who is your best friend?\n");
        break;
    case 1:
        printf("Security Question: What is your hobby?\n");
        break;
    case 2:
        printf("Security Question: What is your favourite colour?\n");
        break;
    }

    if (!readInputLoop("Your answer: ", answer, sizeof(answer)))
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

void handleAccountRecovery(
    int userId,
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor)
{
    int recoveryResult = askSecurityQuestion(bestFriend, hobby, favouriteColor);

    if (recoveryResult == 1)
    {
        char newPassword[100];
        char confirmPassword[100];

        printf("\nSecurity answer verified successfully!\n");

        while (1)
        {
            if (!readInputLoop("Enter new password (min 6 chars): ", newPassword, sizeof(newPassword)))
            {
                printf("\nPassword change cancelled.\n");
                return;
            }
            if (strlen(newPassword) < 6)
            {
                printf("Password must be at least 6 characters.\n");
                continue;
            }
            if (!readInputLoop("Confirm new password: ", confirmPassword, sizeof(confirmPassword)))
            {
                printf("\nPassword change cancelled.\n");
                return;
            }
            if (strcmp(newPassword, confirmPassword) != 0)
            {
                printf("Passwords do not match. Please try again.\n");
                continue;
            }
            if (updateUserPassword(userId, newPassword))
            {
                printf("\nPassword updated successfully! You may now log in.\n");
            }
            else
            {
                printf("\nFailed to update password. Make sure it contains no '|' characters.\n");
            }
            return;
        }
    }
    else if (recoveryResult == 0)
    {
        printf("\nIncorrect security answer!\n");
        if (updateUserStatus(userId, "BLOCKED"))
        {
            printf("Your account has been BLOCKED for security reasons.\n");
            printf("Please contact a System Administrator to unblock your account.\n");
        }
        else
        {
            printf("Error: Could not update account status.\n");
        }
    }
    else
    {
        printf("\nAccount recovery interrupted.\n");
    }
}
