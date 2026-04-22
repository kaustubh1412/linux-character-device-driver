#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/device.h>
#include <linux/slab.h>
#include "../include/sim_ioctl.h"

#define DEVICE_NAME "sim_hw_dev"
#define CLASS_NAME  "sim_class"
#define MAX_BUFFER  4096

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("High-Speed Simulated Hardware Character Driver");

// Device State Structure
struct sim_dev {
    char *data_buffer;
    size_t data_size;
    struct mutex rw_mutex;       // Mutex for blocking operations (read/write)
    spinlock_t stat_lock;        // Spinlock for atomic stat updates
    sim_hw_stats_t stats;
    struct cdev cdev;
};

static int major_number;
static struct class* sim_class  = NULL;
static struct device* sim_device = NULL;
static struct sim_dev *sim_hw = NULL;

// --- File Operations ---

static int dev_open(struct inode *inodep, struct file *filep) {
    filep->private_data = sim_hw; // Pass device state to file descriptor
    pr_info("SimDev: Device opened\n");
    return 0;
}

static ssize_t dev_read(struct file *filep, char __user *buffer, size_t len, loff_t *offset) {
    struct sim_dev *dev = filep->private_data;
    ssize_t bytes_to_read;

    // Mutex used because copy_to_user can sleep (page fault)
    if (mutex_lock_interruptible(&dev->rw_mutex)) return -ERESTARTSYS;

    bytes_to_read = min((size_t)(dev->data_size - *offset), len);
    if (bytes_to_read == 0) {
        mutex_unlock(&dev->rw_mutex);
        return 0; // EOF
    }

    if (copy_to_user(buffer, dev->data_buffer + *offset, bytes_to_read)) {
        mutex_unlock(&dev->rw_mutex);
        return -EFAULT;
    }

    *offset += bytes_to_read;

    // Spinlock for fast, atomic updates to hardware stats
    spin_lock(&dev->stat_lock);
    dev->stats.bytes_read += bytes_to_read;
    spin_unlock(&dev->stat_lock);

    mutex_unlock(&dev->rw_mutex);
    return bytes_to_read;
}

static ssize_t dev_write(struct file *filep, const char __user *buffer, size_t len, loff_t *offset) {
    struct sim_dev *dev = filep->private_data;
    ssize_t bytes_to_write;

    if (mutex_lock_interruptible(&dev->rw_mutex)) return -ERESTARTSYS;

    bytes_to_write = min((size_t)MAX_BUFFER, len);

    if (copy_from_user(dev->data_buffer, buffer, bytes_to_write)) {
        mutex_unlock(&dev->rw_mutex);
        return -EFAULT;
    }

    dev->data_size = bytes_to_write;

    spin_lock(&dev->stat_lock);
    dev->stats.bytes_written += bytes_to_write;
    spin_unlock(&dev->stat_lock);

    mutex_unlock(&dev->rw_mutex);
    return bytes_to_write;
}

static long dev_ioctl(struct file *filep, unsigned int cmd, unsigned long arg) {
    struct sim_dev *dev = filep->private_data;
    sim_hw_config_t config;
    sim_hw_stats_t local_stats;

    switch(cmd) {
        case SIM_IOC_SET_CONFIG:
            if (copy_from_user(&config, (sim_hw_config_t *)arg, sizeof(sim_hw_config_t)))
                return -EFAULT;
            pr_info("SimDev: Configured with Baud Rate %d\n", config.baud_rate);
            break;

        case SIM_IOC_GET_STATS:
            spin_lock(&dev->stat_lock);
            local_stats = dev->stats; // Atomic copy
            spin_unlock(&dev->stat_lock);
            
            if (copy_to_user((sim_hw_stats_t *)arg, &local_stats, sizeof(sim_hw_stats_t)))
                return -EFAULT;
            break;

        case SIM_IOC_RESET_HW:
            spin_lock(&dev->stat_lock);
            dev->stats.bytes_read = 0;
            dev->stats.bytes_written = 0;
            spin_unlock(&dev->stat_lock);
            pr_info("SimDev: Hardware stats reset\n");
            break;

        default:
            return -ENOTTY;
    }
    return 0;
}

static int dev_release(struct inode *inodep, struct file *filep) {
    pr_info("SimDev: Device successfully closed\n");
    return 0;
}

static struct file_operations fops = {
    .open = dev_open,
    .read = dev_read,
    .write = dev_write,
    .unlocked_ioctl = dev_ioctl,
    .release = dev_release,
};

// --- Module Initialization ---

static int __init sim_driver_init(void) {
    int ret;
    dev_t dev_num;

    // Allocate Device State
    sim_hw = kzalloc(sizeof(struct sim_dev), GFP_KERNEL);
    if (!sim_hw) return -ENOMEM;

    sim_hw->data_buffer = kzalloc(MAX_BUFFER, GFP_KERNEL);
    mutex_init(&sim_hw->rw_mutex);
    spin_lock_init(&sim_hw->stat_lock);

    // Register Device Class & Number
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    major_number = MAJOR(dev_num);
    
    cdev_init(&sim_hw->cdev, &fops);
    cdev_add(&sim_hw->cdev, dev_num, 1);

    sim_class = class_create(THIS_MODULE, CLASS_NAME);
    sim_device = device_create(sim_class, NULL, dev_num, NULL, DEVICE_NAME);

    pr_info("SimDev: Module loaded with Major Number %d\n", major_number);
    return 0;
}

static void __exit sim_driver_exit(void) {
    dev_t dev_num = MKDEV(major_number, 0);
    device_destroy(sim_class, dev_num);
    class_destroy(sim_class);
    cdev_del(&sim_hw->cdev);
    unregister_chrdev_region(dev_num, 1);
    
    kfree(sim_hw->data_buffer);
    kfree(sim_hw);
    pr_info("SimDev: Module unloaded\n");
}

module_init(sim_driver_init);
module_exit(sim_driver_exit);
