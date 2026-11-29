#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>

#define PBKDF2_ITERATIONS 600000
#define SALT_SIZE 16
#define HASH_SIZE 32
#define HASH_TEXT_SIZE 128

int readStrongPassword(const char *prompt, char *output, int size);
int readPassword(const char *prompt, char *output, int size);
int readString(const char *prompt, char *output, int size);
int updateUserPassword(int userId, const char *newPassword);
int updateUserStatus(int userId, const char *newStatus);
int verifySecret(const char *secret, const char *storedHash);
int getUserPasswordHashById(
    int targetId,
    char *passwordHash,
    size_t hashSize);

static void bytesToHex(
    const unsigned char *input,
    size_t length,
    char *output)
{
    static const char hex[] = "0123456789abcdef";

    size_t i;

    for (i = 0; i < length; i++)
    {
        output[i * 2] = hex[input[i] >> 4];
        output[i * 2 + 1] = hex[input[i] & 0x0F];
    }

    output[length * 2] = '\0';
}

static int hexToBytes(
    const char *input,
    size_t inputLength,
    unsigned char *output)
{
    size_t i;

    if (inputLength % 2 != 0)
    {
        return 0;
    }

    for (i = 0; i < inputLength; i += 2)
    {
        unsigned int value;

        if (sscanf(input + i, "%2x", &value) != 1)
        {
            return 0;
        }

        output[i / 2] = (unsigned char)value;
    }

    return 1;
}

int hashSecret(
    const char *secret,
    char *output,
    size_t outputSize)
{
    unsigned char salt[SALT_SIZE];
    unsigned char hash[HASH_SIZE];

    char saltHex[SALT_SIZE * 2 + 1];
    char hashHex[HASH_SIZE * 2 + 1];

    int result = 0;
    size_t secretLength;

    if (secret == NULL || output == NULL)
    {
        return 0;
    }

    secretLength = strlen(secret);

    if (secretLength == 0 || secretLength > INT_MAX)
    {
        return 0;
    }

    if (RAND_bytes(salt, sizeof(salt)) != 1)
    {
        return 0;
    }

    if (PKCS5_PBKDF2_HMAC(
            secret,
            (int)secretLength,
            salt,
            sizeof(salt),
            PBKDF2_ITERATIONS,
            EVP_sha256(),
            sizeof(hash),
            hash) != 1)
    {
        goto cleanup;
    }

    bytesToHex(salt, sizeof(salt), saltHex);
    bytesToHex(hash, sizeof(hash), hashHex);

    if (snprintf(
            output,
            outputSize,
            "pbkdf2-sha256$%d$%s$%s",
            PBKDF2_ITERATIONS,
            saltHex,
            hashHex) >= (int)outputSize)
    {
        output[0] = '\0';
        goto cleanup;
    }

    result = 1;

cleanup:

    OPENSSL_cleanse(salt, sizeof(salt));
    OPENSSL_cleanse(hash, sizeof(hash));

    return result;
}

int verifySecret(
    const char *secret,
    const char *storedHash)
{
    char stored[HASH_TEXT_SIZE];
    char *first;
    char *second;
    char *third;
    char *extra;

    unsigned char salt[SALT_SIZE];
    unsigned char expectedHash[HASH_SIZE];
    unsigned char calculatedHash[HASH_SIZE];

    long iterations;
    char *endPointer;
    size_t secretLength;
    int result = 0;

    if (secret == NULL || storedHash == NULL)
    {
        return 0;
    }

    if (strlen(storedHash) >= sizeof(stored))
    {
        return 0;
    }

    strcpy(stored, storedHash);

    first = strchr(stored, '$');

    if (first == NULL)
        return 0;

    *first = '\0';

    if (strcmp(stored, "pbkdf2-sha256") != 0)
        return 0;

    second = strchr(first + 1, '$');

    if (second == NULL)
        return 0;

    *second = '\0';

    iterations = strtol(first + 1, &endPointer, 10);

    if (*endPointer != '\0' ||
        iterations < 100000 ||
        iterations > 2000000)
    {
        return 0;
    }

    third = strchr(second + 1, '$');

    if (third == NULL)
        return 0;

    *third = '\0';

    extra = strchr(third + 1, '$');

    if (extra != NULL)
        return 0;

    if (strlen(second + 1) != SALT_SIZE * 2 ||
        strlen(third + 1) != HASH_SIZE * 2)
    {
        return 0;
    }

    if (!hexToBytes(second + 1, SALT_SIZE * 2, salt) ||
        !hexToBytes(third + 1, HASH_SIZE * 2, expectedHash))
    {
        return 0;
    }

    secretLength = strlen(secret);

    if (secretLength == 0 || secretLength > INT_MAX)
        return 0;

    if (PKCS5_PBKDF2_HMAC(
            secret,
            (int)secretLength,
            salt,
            sizeof(salt),
            (int)iterations,
            EVP_sha256(),
            sizeof(calculatedHash),
            calculatedHash) != 1)
    {
        goto cleanup;
    }

    result = (CRYPTO_memcmp(
                  calculatedHash,
                  expectedHash,
                  HASH_SIZE) == 0);

cleanup:

    OPENSSL_cleanse(salt, sizeof(salt));
    OPENSSL_cleanse(expectedHash, sizeof(expectedHash));
    OPENSSL_cleanse(calculatedHash, sizeof(calculatedHash));

    return result;
}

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
        return verifySecret(answer, bestFriend);
    case 1:
        return verifySecret(answer, hobby);
    case 2:
        return verifySecret(answer, favouriteColor);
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
            if (!readStrongPassword("Enter your new password: ", newPassword, sizeof(newPassword)))
            {
                printf("\nPassword change cancelled.\n");
                return;
            }
            
            if (!readPassword("Confirm new password: ", confirmPassword, sizeof(confirmPassword)))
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


void changePassword(int userId)
{
    char currentPassword[128];
    char newPassword[128];
    char confirmPassword[128];
    char storedHash[128];

    int result;

    result = getUserPasswordHashById(
        userId,
        storedHash,
        sizeof(storedHash));

    if (result != 1)
    {
        printf("\nError: Could not retrieve account credentials.\n");
        return;
    }

    printf("\n========== CHANGE PASSWORD ==========\n");

    if (!readPassword(
            "Enter your current password: ",
            currentPassword,
            sizeof(currentPassword)))
    {
        return;
    }

    if (!verifySecret(currentPassword, storedHash))
    {
        printf("\nIncorrect current password.\n");
        return;
    }

    if (!readStrongPassword(
            "Enter your new password: ",
            newPassword,
            sizeof(newPassword)))
    {
        return;
    }

    if (strcmp(currentPassword, newPassword) == 0)
    {
        printf("\nNew password must be different from the current password.\n");
        return;
    }

    if (!readPassword(
            "Confirm your new password: ",
            confirmPassword,
            sizeof(confirmPassword)))
    {
        return;
    }

    if (strcmp(newPassword, confirmPassword) != 0)
    {
        printf("\nPasswords do not match.\n");
        return;
    }

    if (updateUserPassword(userId, newPassword))
    {
        printf("\nPassword changed successfully!\n");
    }
    else
    {
        printf("\nError: Could not update your password.\n");
    }
}
