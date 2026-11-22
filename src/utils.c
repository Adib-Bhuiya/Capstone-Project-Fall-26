#include <stdio.h>

void showMessage()
{
    printf("\n================================\n");
    printf("   TRANSPORT BOOKING SYSTEM\n");
    printf("================================\n");
}

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

int readString(const char *prompt, char *output, int size)
{
    int ch;
    size_t length;

    printf("%s", prompt);

    if (fgets(output, size, stdin) == NULL)
    {
        return 0;
    }

    length = strlen(output);

    if (length > 0 && output[length - 1] == '\n')
    {
        output[length - 1] = '\0';
    }
    else
    {
        ch = getchar();

        if (ch != '\n' && ch != EOF)
        {
            while (ch != '\n' && ch != EOF)
            {
                ch = getchar();
            }

            printf("Input is too long. Please try again.\n");
            return 0;
        }
    }

    if (output[0] == '\0')
    {
        printf("Input cannot be empty.\n");
        return 0;
    }

    return 1;
}

int readInteger(const char *prompt, int min, int max)
{
    char input[100];
    char *endptr;
    long value;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            return -1;
        }

        errno = 0;
        value = strtol(input, &endptr, 10);

        if (endptr == input || (*endptr != '\n' && *endptr != '\0'))
        {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (errno == ERANGE || value < INT_MIN || value > INT_MAX)
        {
            printf("Number is too large or too small.\n");
            continue;
        }

        if (value < min || value > max)
        {
            printf("Please enter a number between %d and %d.\n", min, max);
            continue;
        }

        return (int)value;
    }
}