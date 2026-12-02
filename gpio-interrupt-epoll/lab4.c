/*
 * Jackson Driscoll
 * ECE231 Lab 4
 *
 * Description:
 * - Configure P8_9 as GPIO input
 * - Enable rising edge interrupt on P8_9
 * - Create a thread that uses epoll to wait for interrupts
 * - On each rising edge, take a CLOCK_MONOTONIC timestamp
 * - Store only tv_sec in a buffer of size 5
 * - Exit thread after 5 timestamps
 * - Print timestamps from main
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <pthread.h>
#include <sys/epoll.h>
#include <time.h>

/* Buffer to hold the 5 captured timestamps from rising-edge events */
static long timesbuf[5];

/* Global count lets the interrupt thread know when 5 events have been captured */
static int count = 0;

static int fileexists(const char *path)
{
    /* access() checks whether the GPIO sysfs directory already exists */
    return access(path, F_OK) == 0;
}

static int writeintfile(const char *path, long long val)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;

    /* Used for sysfs files that expect an integer, like gpio export */
    fprintf(f, "%lld", val);
    fclose(f);
    return 1;
}

static int writetextfile(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;

    /* Used for sysfs attributes like direction or edge type */
    fprintf(f, "%s", text);
    fclose(f);
    return 1;
}

static void exportgpio(int gpio)
{
    char gpiodir[128];

    snprintf(gpiodir, sizeof(gpiodir), "/sys/class/gpio/gpio%d", gpio);

    /* If gpio69 is already exported, do not export it again */
    if (fileexists(gpiodir)) return;

    if (!writeintfile("/sys/class/gpio/export", gpio))
    {
        printf("Error exporting gpio%d\n", gpio);
        exit(1);
    }

    {
        struct timespec req;
        req.tv_sec = 0;
        req.tv_nsec = 200000000L;

        /* Small delay gives Linux time to create the gpio69 sysfs files */
        nanosleep(&req, NULL);
    }
}

static void setgpiodirin(int gpio)
{
    char dirpath[128];

    snprintf(dirpath, sizeof(dirpath), "/sys/class/gpio/gpio%d/direction", gpio);

    /* P8_9 is the input pin, so gpio69 must be configured as input */
    if (!writetextfile(dirpath, "in"))
    {
        printf("Error setting gpio%d as input\n", gpio);
        exit(1);
    }
}

static void setgpioedge(int gpio, const char *edge)
{
    char edgepath[128];

    snprintf(edgepath, sizeof(edgepath), "/sys/class/gpio/gpio%d/edge", gpio);

    /* Rising edge means the interrupt happens when the signal goes 0 -> 1 */
    if (!writetextfile(edgepath, edge))
    {
        printf("Error setting gpio%d edge\n", gpio);
        exit(1);
    }
}

static void *threadfunc(void *arg)
{
    int gpio = *(int *)arg;
    char valpath[128];
    int fd;
    int epfd;
    struct epoll_event ev;
    struct epoll_event events[1];
    char dummy[8];
    int n;

    snprintf(valpath, sizeof(valpath), "/sys/class/gpio/gpio%d/value", gpio);

    /* Open the GPIO value file so the program can monitor the pin state */
    fd = open(valpath, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
    {
        perror("open");
        pthread_exit(NULL);
    }

    /* epoll lets the thread block efficiently until an interrupt occurs */
    epfd = epoll_create1(0);
    if (epfd < 0)
    {
        perror("epoll_create1");
        close(fd);
        pthread_exit(NULL);
    }

    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLPRI;
    ev.data.fd = fd;

    /* EPOLLPRI is the event type used for GPIO sysfs interrupt notifications */
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev) < 0)
    {
        perror("epoll_ctl");
        close(epfd);
        close(fd);
        pthread_exit(NULL);
    }

    /* Dummy read clears any stale interrupt state before waiting for new ones */
    lseek(fd, 0, SEEK_SET);
    read(fd, dummy, sizeof(dummy));

    while (count < 5)
    {
        struct timespec ts;

        /* Wait forever until a rising-edge event occurs on gpio69 */
        n = epoll_wait(epfd, events, 1, -1);
        if (n < 0)
        {
            perror("epoll_wait");
            break;
        }

        /* After epoll reports an event, read the file again to acknowledge it */
        lseek(fd, 0, SEEK_SET);
        read(fd, dummy, sizeof(dummy));

        /* CLOCK_MONOTONIC is appropriate for elapsed-time style measurements */
        if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        {
            perror("clock_gettime");
            break;
        }

        /* The lab asks for tv_sec only, so only the seconds field is stored */
        timesbuf[count] = (long)ts.tv_sec;
        count++;

        printf("Interrupt %d captured: %ld\n", count, (long)ts.tv_sec);
    }

    close(epfd);
    close(fd);
    pthread_exit(NULL);
}

int main(void)
{
    int gpio = 69;
    pthread_t tid;
    int i;

    /* P8_9 must first be switched into GPIO mode before sysfs can use it */
    system("config-pin P8_9 in");

    exportgpio(gpio);
    setgpiodirin(gpio);
    setgpioedge(gpio, "rising");

    printf("Lab 4 running.\n");
    printf("Waiting for 5 rising edge interrupts on P8_9...\n");

    /* Create a separate thread so interrupt waiting is handled independently */
    if (pthread_create(&tid, NULL, threadfunc, &gpio) != 0)
    {
        printf("Error creating thread\n");
        return 1;
    }

    /* Main waits here until the thread finishes collecting all 5 timestamps */
    if (pthread_join(tid, NULL) != 0)
    {
        printf("Error joining thread\n");
        return 1;
    }

    printf("\nCollected timestamps (tv_sec only):\n");
    for (i = 0; i < 5; i++)
    {
        printf("timestamp[%d] = %ld\n", i, timesbuf[i]);
    }

    return 0;
}