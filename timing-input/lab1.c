#include <stdio.h>
#include <time.h>

#define BUFSIZE 15
#define ROUNDS 3

/* Returns 1 if value already exists in buffer[0..count-1], else 0 */
int isDuplicate(int buffer[], int count, int value)
{
    int i = 0;
    for (i = 0; i < count; i++)
    {
        if (buffer[i] == value)
        {
            return 1;
        }
    }
    return 0;
}

/*
 * Custom function:
 * - Records timestamp with clock_gettime(CLOCK_MONOTONIC, ...)
 * - Computes integer mean of 15 integers
 * - Returns BOTH outputs through pointers (do NOT print here)
 */
void getTimestampAndMean(int buffer[], struct timespec *timestampOut, int *meanOut)
{
    long sum = 0;
    int i = 0;

    clock_gettime(CLOCK_MONOTONIC, timestampOut);

    for (i = 0; i < BUFSIZE; i++)
    {
        sum += buffer[i];
    }

    *meanOut = (int)(sum / BUFSIZE); /* integer mean */
}

int main(void)
{
    int round = 0;

    for (round = 1; round <= ROUNDS; round++)
    {
        int buffer[BUFSIZE];
        int count = 0;

        struct timespec ts;
        int mean = 0;

        printf("\n=== Round %d of %d ===\n", round, ROUNDS);
        printf("Enter %d DISTINCT integers:\n", BUFSIZE);

        while (count < BUFSIZE)
        {
            int value = 0;
            int scanResult = 0;

            printf("Value %d: ", count + 1);
            scanResult = scanf("%d", &value);

            if (scanResult != 1)
            {
                /* If user types something not an int */
                printf("Invalid input. Please enter an integer.\n");

                /* Clear the invalid token from stdin */
                int c = 0;
                do
                {
                    c = getchar();
                } while (c != '\n' && c != EOF);

                continue;
            }

            if (isDuplicate(buffer, count, value) == 1)
            {
                printf("That number was already entered. Try a different integer.\n");
                continue;
            }

            buffer[count] = value;
            count++;
        }

        /* Call your custom function (no printing inside it) */
        getTimestampAndMean(buffer, &ts, &mean);

        /* Print results from main (both seconds and nanoseconds) */
        printf("Timestamp (CLOCK_MONOTONIC): %ld seconds, %ld nanoseconds\n",
               (long)ts.tv_sec, (long)ts.tv_nsec);
        printf("Integer mean of the 15 values: %d\n", mean);
    }

    return 0;
}
