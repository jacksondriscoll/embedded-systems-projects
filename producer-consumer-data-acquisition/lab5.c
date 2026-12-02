#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <sys/epoll.h>
#include <string.h>

// Program uses two threads one of them captuers GPIO interrupts/producer,
// the other one writes collected data to a file/consumer

struct data_type {
    struct timespec timestamp;
    pthread_t thread_id;
};

// Shared cicrular buffer size of 10 for storing captured data
struct data_type buffer[10];

int writeIndex = 0;
int readIndex = 0;
int count = 0;
int totalCollected = 0;
int totalWritten = 0;

// Mutex and condition variables for safe synchronization between the threads
pthread_mutex_t bufferMutex;
pthread_cond_t notFull;
pthread_cond_t notEmpty;

// Helper function used to write to sysfs GPIO files
void writeToFile(const char *path, const char *value) {
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        perror(path);
        exit(1);
    }

    write(fd, value, strlen(value));
    close(fd);
}

void *inputThread(void *arg) {
    int gpioFd;
    int epollFd;
    int ready;
    struct epoll_event event;
    struct epoll_event events[1];
    char clearBuf[8];
    struct timespec ts;
    pthread_t tid;

    // Export GPIO 69 P8_9 + configure it as input with rising edge interrupt
    if (access("/sys/class/gpio/gpio69", F_OK) != 0) {
        writeToFile("/sys/class/gpio/export", "69");
        usleep(100000);
    }
    writeToFile("/sys/class/gpio/gpio69/direction", "in");
    writeToFile("/sys/class/gpio/gpio69/edge", "rising");

    gpioFd = open("/sys/class/gpio/gpio69/value", O_RDONLY);
    if (gpioFd < 0) {
        perror("Failed to open GPIO value file");
        pthread_exit(NULL);
    }

    // Use epoll to efficiently wait for GPIO interrupts. no busy polling
    epollFd = epoll_create1(0);
    if (epollFd < 0) {
        perror("Failed to create epoll");
        close(gpioFd);
        pthread_exit(NULL);
    }

    event.events = EPOLLPRI | EPOLLERR;
    event.data.fd = gpioFd;

    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, gpioFd, &event) < 0) {
        perror("Failed to add GPIO fd to epoll");
        close(gpioFd);
        close(epollFd);
        pthread_exit(NULL);
    }

    // Clear any prior interrupt before entering the loop
    lseek(gpioFd, 0, SEEK_SET);
    read(gpioFd, clearBuf, sizeof(clearBuf));

    while (1) {
        // Wait however long for a rising edge interrupt
        ready = epoll_wait(epollFd, events, 1, -1);
        if (ready < 0) {
            perror("epoll_wait failed");
            break;
        }

        lseek(gpioFd, 0, SEEK_SET);
        read(gpioFd, clearBuf, sizeof(clearBuf));

        // Capture timestamp and thread the ID when interrupt occurs
        clock_gettime(CLOCK_MONOTONIC, &ts);
        tid = pthread_self();

        pthread_mutex_lock(&bufferMutex);

        if (totalCollected >= 50) {
            pthread_cond_signal(&notEmpty);
            pthread_mutex_unlock(&bufferMutex);
            break;
        }

        // If buffer is full wait until consumer removes data
        while (count == 10) {
            pthread_cond_wait(&notFull, &bufferMutex);
        }

        // Store data in circular buffer
        buffer[writeIndex].timestamp = ts;
        buffer[writeIndex].thread_id = tid;

        writeIndex = (writeIndex + 1) % 10;
        count++;
        totalCollected++;

        // Singal that new data is available for consumer
        pthread_cond_signal(&notEmpty);
        pthread_mutex_unlock(&bufferMutex);
    }

    close(gpioFd);
    close(epollFd);
    pthread_exit(NULL);
}

void *outputThread(void *arg) {
    FILE *fp;
    struct data_type tempData;

    // Open output file to store the collected data points
    fp = fopen("jackson_driscoll_data.txt", "w");
    if (fp == NULL) {
        perror("Failed to open output file");
        pthread_exit(NULL);
    }

    while (1) {
        pthread_mutex_lock(&bufferMutex);

        // Wait if buffer is empty until producer adds data
        while (count == 0 && totalWritten < 50) {
            pthread_cond_wait(&notEmpty, &bufferMutex);
        }

        if (totalWritten >= 50) {
            pthread_mutex_unlock(&bufferMutex);
            break;
        }

        // Read data in FIFO order from circular buffer
        tempData = buffer[readIndex];
        readIndex = (readIndex + 1) % 10;
        count--;
        totalWritten++;

        // Signal that buffer now has space for producer
        pthread_cond_signal(&notFull);
        pthread_mutex_unlock(&bufferMutex);

        // Print and log the data
        printf("sec: %ld nsec: %ld thread_id: %lu\n",
               tempData.timestamp.tv_sec,
               tempData.timestamp.tv_nsec,
               (unsigned long)tempData.thread_id);

        fprintf(fp, "sec: %ld nsec: %ld thread_id: %lu\n",
                tempData.timestamp.tv_sec,
                tempData.timestamp.tv_nsec,
                (unsigned long)tempData.thread_id);
    }

    fclose(fp);
    pthread_exit(NULL);
}

int main(void) {
    pthread_t inputTid;
    pthread_t outputTid;

    pthread_mutex_init(&bufferMutex, NULL);
    pthread_cond_init(&notFull, NULL);
    pthread_cond_init(&notEmpty, NULL);

    if (pthread_create(&inputTid, NULL, inputThread, NULL) != 0) {
        perror("Failed to create input thread");
        return 1;
    }

    if (pthread_create(&outputTid, NULL, outputThread, NULL) != 0) {
        perror("Failed to create output thread");
        return 1;
    }

    if (pthread_join(inputTid, NULL) != 0) {
        perror("Failed to join input thread");
        return 1;
    }

    if (pthread_join(outputTid, NULL) != 0) {
        perror("Failed to join output thread");
        return 1;
    }

    pthread_mutex_destroy(&bufferMutex);
    pthread_cond_destroy(&notFull);
    pthread_cond_destroy(&notEmpty);

    return 0;
}