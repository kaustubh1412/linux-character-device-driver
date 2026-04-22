#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <sys/ioctl.h>
#include "../include/sim_ioctl.h"

#define DEVICE_PATH "/dev/sim_hw_dev"
#define NUM_THREADS 4
#define ITERATIONS  1000

void* writer_thread(void* arg) {
    int fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) { perror("Failed to open device"); return NULL; }

    char msg[] = "Hardware Simulation Packet";
    for(int i = 0; i < ITERATIONS; i++) {
        write(fd, msg, strlen(msg));
    }
    close(fd);
    return NULL;
}

void* reader_thread(void* arg) {
    int fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) return NULL;

    char buffer[256];
    for(int i = 0; i < ITERATIONS; i++) {
        read(fd, buffer, sizeof(buffer));
    }
    close(fd);
    return NULL;
}

int main() {
    pthread_t writers[NUM_THREADS], readers[NUM_THREADS];
    int fd = open(DEVICE_PATH, O_RDWR);
    
    if (fd < 0) {
        printf("Error: Run 'sudo insmod src/sim_driver.ko' first.\n");
        return -1;
    }

    printf("Starting Multi-threaded Stress Test on %s...\n", DEVICE_PATH);

    // Spawn Threads
    for(int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&writers[i], NULL, writer_thread, NULL);
        pthread_create(&readers[i], NULL, reader_thread, NULL);
    }

    // Join Threads
    for(int i = 0; i < NUM_THREADS; i++) {
        pthread_join(writers[i], NULL);
        pthread_join(readers[i], NULL);
    }

    // IOCTL Hardware State Polling
    sim_hw_stats_t stats;
    if (ioctl(fd, SIM_IOC_GET_STATS, &stats) == 0) {
        printf("Stress Test Complete.\n");
        printf("Total Bytes Read: %lu\n", stats.bytes_read);
        printf("Total Bytes Written: %lu\n", stats.bytes_written);
    } else {
        perror("IOCTL Failed");
    }

    close(fd);
    return 0;
}
