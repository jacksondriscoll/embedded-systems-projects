/* 
 * Jackson Driscoll
 * ECE231 Lab 3 - Part B
 *
 * Description:
 * - Configure P8_8 and P8_9 as GPIO inputs
 * - Configure P9_16 as PWM
 * - Poll buttons forever
 * - If P8_8 pressed: 100 Hz, 60% duty cycle for 5 seconds, then stop
 * - If P8_9 pressed: 1000 Hz, 70% duty cycle for 5 seconds, then stop
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* PWM directory discovered on this BBB image for P9_16 */
#define PWMDIR "/sys/class/pwm/pwmchip4/pwm-4:1"

static int fileexists(const char *path)
{
    /* Simple helper checks if a sysfs path already exists */
    return access(path, F_OK) == 0;
}

static int writeintfile(const char *path, long long val)
{
    /* Writes integer value to a sysfs file */
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;
    fprintf(f, "%lld", val);
    fclose(f);
    return 1;
}

static int writetextfile(const char *path, const char *text)
{
    /* Used for writing things like in to GPIO direction */
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;
    fprintf(f, "%s", text);
    fclose(f);
    return 1;
}

static int readintfile(const char *path, int *out)
{
    /* Reads a GPIO value 0 or 1 from sysfs */
    FILE *f = fopen(path, "r");
    if (f == NULL) return 0;

    if (fscanf(f, "%d", out) != 1)
    {
        fclose(f);
        return 0;
    }

    fclose(f);
    return 1;
}

static void exportgpio(int gpio)
{
    char gpiodir[128];
    snprintf(gpiodir, sizeof(gpiodir), "/sys/class/gpio/gpio%d", gpio);

    /* If already exported */
    if (fileexists(gpiodir)) return;

    if (!writeintfile("/sys/class/gpio/export", gpio))
    {
        printf("Error exporting gpio%d (try sudo)\n", gpio);
        exit(1);
    }

    /* Small delay so Linux has time to create the folder */
    usleep(200000);
}

static void setgpiodirin(int gpio)
{
    char dirpath[128];
    snprintf(dirpath, sizeof(dirpath), "/sys/class/gpio/gpio%d/direction", gpio);

    /* Set the GPIO as an input so it reads the button state */
    if (!writetextfile(dirpath, "in"))
    {
        printf("Error setting gpio%d direction (try sudo)\n", gpio);
        exit(1);
    }
}

static void pwmexport(int pwmchip, int pwmchan)
{
    char pwmdir[128];
    char exportpath[128];

    snprintf(pwmdir, sizeof(pwmdir), "%s", PWMDIR);
    snprintf(exportpath, sizeof(exportpath), "/sys/class/pwm/pwmchip4/export");

    /* If the PWM channel directory already exists */
    if (fileexists(pwmdir)) return;

    if (!writeintfile(exportpath, pwmchan))
    {
        printf("Error exporting pwmchip%d pwm%d (try sudo)\n", pwmchip, pwmchan);
        exit(1);
    }

    usleep(200000);
}

static void pwmenable(int pwmchip, int pwmchan, int en)
{
    char enpath[160];
    snprintf(enpath, sizeof(enpath), "%s/enable", PWMDIR);

    /* Enable or disable the PWM output */
    if (!writeintfile(enpath, en))
    {
        printf("Error writing enable for pwmchip%d pwm%d (try sudo)\n", pwmchip, pwmchan);
        exit(1);
    }
}

static void pwmset(int pwmchip, int pwmchan, int freqhz, int dutypercent)
{
    /* Convert frequency to period (nanoseconds) and calculate the duty cycle */
    long long periodns = 1000000000LL / (long long)freqhz;
    long long dutyns = (periodns * (long long)dutypercent) / 100LL;

    char periodpath[160];
    char dutypath[160];

    snprintf(periodpath, sizeof(periodpath), "%s/period", PWMDIR);
    snprintf(dutypath, sizeof(dutypath), "%s/duty_cycle", PWMDIR);

    /* Disable the PWM before changing the settings */
    pwmenable(pwmchip, pwmchan, 0);

    if (!writeintfile(periodpath, periodns))
    {
        printf("Error writing period for pwmchip%d pwm%d (try sudo)\n", pwmchip, pwmchan);
        exit(1);
    }

    if (!writeintfile(dutypath, dutyns))
    {
        printf("Error writing duty_cycle for pwmchip%d pwm%d (try sudo)\n", pwmchip, pwmchan);
        exit(1);
    }
}

int main(void)
{
    int gpiobutton1 = 67;
    int gpiobutton2 = 69;

    int pwmchip = 4;
    int pwmchan = 1;

    /* With pull up wiring button pressed reads 0 */
    int pressedval = 0;

    char b1path[128];
    char b2path[128];

    snprintf(b1path, sizeof(b1path), "/sys/class/gpio/gpio%d/value", gpiobutton1);
    snprintf(b2path, sizeof(b2path), "/sys/class/gpio/gpio%d/value", gpiobutton2);

    /* Set P9_16 to PWM mode */
    system("config-pin P9_16 pwm");

    exportgpio(gpiobutton1);
    exportgpio(gpiobutton2);
    setgpiodirin(gpiobutton1);
    setgpiodirin(gpiobutton2);

    pwmexport(pwmchip, pwmchan);
    pwmenable(pwmchip, pwmchan, 0);

    printf("Lab 3 running.\n");
    printf("P8_8 -> 100 Hz @ 60%% for 5 seconds\n");
    printf("P8_9 -> 1000 Hz @ 70%% for 5 seconds\n");
    printf("CTRL-C to exit.\n");

    while (1)
    {
        int b1 = 1;
        int b2 = 1;

        /* Read both button states */
        readintfile(b1path, &b1);
        readintfile(b2path, &b2);

        /* Handle button 1 only if button 2 is NOT pressed */
        if (b1 == pressedval && b2 != pressedval)
        {
            /* Debounce check to confirm the press is real */
            usleep(20000);
            readintfile(b1path, &b1);

            if (b1 == pressedval)
            {
                printf("Button P8_8 pressed: 100 Hz, 60%% duty\n");

                pwmset(pwmchip, pwmchan, 100, 60);
                pwmenable(pwmchip, pwmchan, 1);
                sleep(5);
                pwmenable(pwmchip, pwmchan, 0);

                /* Wait until the button is released before continuing */
                while (1)
                {
                    readintfile(b1path, &b1);
                    if (b1 != pressedval) break;
                    usleep(10000);
                }

                usleep(50000);
            }
        }

        /* Handle button 2 only if button 1 is not pressed */
        else if (b2 == pressedval && b1 != pressedval)
        {
            /* Debounce check to confrim the press is real */
            usleep(20000);
            readintfile(b2path, &b2);

            if (b2 == pressedval)
            {
                printf("Button P8_9 pressed: 1000 Hz, 70%% duty\n");

                pwmset(pwmchip, pwmchan, 1000, 70);
                pwmenable(pwmchip, pwmchan, 1);
                sleep(5);
                pwmenable(pwmchip, pwmchan, 0);

                /* Wait until the button is released before continiung */
                while (1)
                {
                    readintfile(b2path, &b2);
                    if (b2 != pressedval) break;
                    usleep(10000);
                }

                usleep(50000);
            }
        }

        /* Polling delay so the loop doesn't run too fast */
        usleep(10000);
    }

    return 0;
}