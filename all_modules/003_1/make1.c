#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/ioctl.h>
#include <linux/slab.h>
#include <linux/string.h>

#define SIZE 100
#define GPS_IOCTL_CLEAR_HISTORY _IO('G', 1)

// GPS coordinate structure using integers for latitude, longitude, and altitude
struct gps_coordinate {
    int x;  // Latitude (scaled by 1000, for example)
    int y;  // Longitude (scaled by 1000)
    int z;  // Altitude (scaled by 1000)
};

// Global variables for GPS data history
static struct gps_coordinate gps_history[SIZE];
static int gps_history_index = 0;
static DEFINE_MUTEX(gps_history_mutex);

// Module parameters using integers (scaled values)
static int initial_x = 0;  // Latitude (e.g., 12345 means 12.345)
module_param(initial_x, int, 0644);
static int initial_y = 0;  // Longitude (e.g., 67890 means 67.890)
module_param(initial_y, int, 0644);
static int initial_z = 0;  // Altitude (e.g., 1000 means 1.000 km)
module_param(initial_z, int, 0644);

// Flattened array to store waypoints (5 x 3 integers)
static int waypoints[15];  // 5 waypoints with 3 coordinates each (15 values)
module_param_array(waypoints, int, NULL, 0644);

// Function to push GPS data into history
void gps_push_data(struct gps_coordinate *coord)
{
    mutex_lock(&gps_history_mutex);
    gps_history[gps_history_index] = *coord;
    gps_history_index = (gps_history_index + 1) % SIZE; // Wrap around if history exceeds SIZE
    mutex_unlock(&gps_history_mutex);
}
EXPORT_SYMBOL(gps_push_data);

// Read function to fetch GPS data
static ssize_t gps_read(struct file *file, char __user *buf, size_t count, loff_t *pos)
{
    int i;
    // Use unsigned casting to avoid signed/unsigned mismatch in `min`
    int num_coordinates = min(count / sizeof(struct gps_coordinate), (size_t)gps_history_index);

    if (num_coordinates == 0) {
        return 0;
    }

    mutex_lock(&gps_history_mutex);

    for (i = 0; i < num_coordinates; i++) {
        if (copy_to_user(buf + i * sizeof(struct gps_coordinate),
                         &gps_history[gps_history_index - num_coordinates + i],
                         sizeof(struct gps_coordinate))) {
            mutex_unlock(&gps_history_mutex);
            return -EFAULT;
        }
    }

    mutex_unlock(&gps_history_mutex);
    return num_coordinates * sizeof(struct gps_coordinate);
}

// IOCTL function to clear GPS history
static long gps_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    switch (cmd) {
        case GPS_IOCTL_CLEAR_HISTORY:
            mutex_lock(&gps_history_mutex);
            gps_history_index = 0;
            memset(gps_history, 0, sizeof(gps_history));
            mutex_unlock(&gps_history_mutex);
            return 0;
        default:
            return -EINVAL;
    }
}

// File operations struct
static const struct file_operations gps_fops = {
    .owner = THIS_MODULE,
    .read = gps_read,
    .unlocked_ioctl = gps_ioctl,
};

// Initialization function for the module
static int __init gps_init(void)
{
    int i;
    struct gps_coordinate coord;

    // Set initial coordinates from module parameters
    coord.x = initial_x;  // Latitude (scaled value)
    coord.y = initial_y;  // Longitude (scaled value)
    coord.z = initial_z;  // Altitude (scaled value)
    gps_push_data(&coord);

    // Initialize waypoints from the flattened array
    for (i = 0; i < 5; i++) {
        coord.x = waypoints[i * 3];   // Get x from array (scaled value)
        coord.y = waypoints[i * 3 + 1]; // Get y from array (scaled value)
        coord.z = waypoints[i * 3 + 2]; // Get z from array (scaled value)
        gps_push_data(&coord);
    }

    // Register the character device
    if (register_chrdev(0, "gps_driver", &gps_fops) < 0) {
        pr_err("Failed to register GPS driver\n");
        return -1;
    }

    pr_info("GPS Driver initialized\n");
    return 0;
}

// Exit function for the module
static void __exit gps_exit(void)
{
    unregister_chrdev(0, "gps_driver");
    pr_info("GPS Driver exited\n");
}

module_init(gps_init);
module_exit(gps_exit);

MODULE_LICENSE("GPL");

