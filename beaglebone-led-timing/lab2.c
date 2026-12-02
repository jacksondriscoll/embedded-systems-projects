#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#/*
 * Jackson Driscoll
 * ECE231
 * Lab 2
 * February 26th 2026
 *
 * Description:
 * This program turns the BeagleBone Black USR1 LED on and off every 800 ms. 
 * It measures the actual sleep time using CLOCK_MONOTONIC. Then, it logs 375 recorded durations in nanoseconds to time_duration_file.txt.
 */include <stdio.h>
#include <time.h>
#include <unistd.h>

#define COUNT 375                               // Number of timing measurements
#define SLEEPUS 800000                          // 800ms in microsecodns

/* 
 * Computes difference in time in nanoseconds between two timespec values.
 * Used to measure how long usleep actually paused the program for
 */

long long diffns(struct timespec start, struct timespec end)
{
    long long sec = (long long)end.tv_sec - (long long)start.tv_sec;
    long long nsec = (long long)end.tv_nsec - (long long)start.tv_nsec;
    return sec * 1000000000LL + nsec;
}

int main(void)
{
    const char *triggerPath = "/sys/class/leds/beaglebone:green:usr1/trigger";
    const char *brightPath = "/sys/class/leds/beaglebone:green:usr1/brightness";

    FILE *triggerFile = fopen(triggerPath, "w");
    if (triggerFile == NULL)
    {
        printf("Error: could not open trigger file. Run with sudo.\n");
        return 1;
    }
    fprintf(triggerFile, "none");
    fclose(triggerFile);

    FILE *ledFile = fopen(brightPath, "w");
    if (ledFile == NULL)
    {
        printf("Error: could not open brightness file. Run with sudo.\n");
        return 1;
    }

    /* File to store sleep durations measured*/
    FILE *outFile = fopen("time_duration_file.txt", "w");
    if (outFile == NULL)
    {
        printf("Error: could not create time_duration_file.txt\n");
        fclose(ledFile);
        return 1;
    }

    int state = 0;        // 0 = LED is off 1 = on
    int i = 0;

    for (i = 0; i < COUNT; i++)
    {
        struct timespec t1;
        struct timespec t2;

// CLOCK_MONOTONIC is used because it is not affected by the system time changes

        clock_gettime(CLOCK_MONOTONIC, &t1);

        usleep(SLEEPUS); /* only one usleep per loop */

        clock_gettime(CLOCK_MONOTONIC, &t2);
        // Toggle LED state
        state = 1 - state;



        rewind(ledFile);
        fprintf(ledFile, "%d", state);
        fflush(ledFile);
        // Logged measured duration in nanpseconds
        fprintf(outFile, "%lld\n", diffns(t1, t2));
    }

    // Rewind resetes file postion so we overwrite the brightness level each time. Ensures LED is off before exiting
    rewind(ledFile);
    fprintf(ledFile, "0");
    fflush(ledFile);

    fclose(outFile);
    fclose(ledFile);


    printf("Done. Wrote %d lines to time_duration_file.txt\n", COUNT);
    return 0;
}
