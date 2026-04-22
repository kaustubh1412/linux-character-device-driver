#ifndef SIM_IOCTL_H
#define SIM_IOCTL_H

#include <linux/ioctl.h>

// Define a magic number for our specific device
#define SIM_MAGIC 'S'

// Define the data structure for hardware configuration
typedef struct {
    unsigned int buffer_size;
    unsigned int baud_rate;
    unsigned int interrupts_enabled;
} sim_hw_config_t;

// Define the data structure for polling hardware stats
typedef struct {
    unsigned long bytes_read;
    unsigned long bytes_written;
    unsigned int hardware_status; // 0: OK, 1: Error
} sim_hw_stats_t;

// IOCTL Commands
#define SIM_IOC_SET_CONFIG  _IOW(SIM_MAGIC, 1, sim_hw_config_t)
#define SIM_IOC_GET_STATS   _IOR(SIM_MAGIC, 2, sim_hw_stats_t)
#define SIM_IOC_RESET_HW    _IO(SIM_MAGIC, 3)

#endif // SIM_IOCTL_H
