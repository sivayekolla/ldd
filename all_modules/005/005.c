#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/cdev.h>

#define DEVICE_NAME "vblock_device"
#define DEVICE_MAJOR 0  // Dynamically allocate a major number
#define STORAGE_SIZE 4096
#define REGION_SIZE 512
#define REGION_COUNT (STORAGE_SIZE / REGION_SIZE)

// IOCTL commands
#define VBLOCK_LOCK_REGION _IOW('v', 1, int)
#define VBLOCK_UNLOCK_REGION _IOW('v', 2, int)
#define VBLOCK_READ_REGION _IOR('v', 3, char *)
#define VBLOCK_GET_INFO _IOR('v', 4, int *)
#define VBLOCK_ERASE_REGION _IOW('v', 5, int)

// Region lock status (bitmask, 1 means locked, 0 means unlocked)
static int *region_lock_bitmap;  // Dynamically allocated bitmap for region locks

// Mutex for region lock/unlock and write operations
static DEFINE_MUTEX(region_lock);

// Character device struct
static struct cdev vblock_cdev;
static struct class *vblock_class = NULL;
static dev_t vblock_dev = 0;  // Dynamically allocated device number

// Storage simulation
static char *storage;
static char *mirror_storage;

// IOCTL functions
static long vblock_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    int region;
    char *buf = NULL;

    switch (cmd) {
        case VBLOCK_LOCK_REGION:
            if (get_user(region, (int __user *)arg))
                return -EFAULT;
            if (region < 0 || region >= REGION_COUNT)
                return -EINVAL;

            mutex_lock(&region_lock);
            // Lock the region by setting the bit in the bitmap
            region_lock_bitmap[region / 32] |= (1 << (region % 32));
            mutex_unlock(&region_lock);
            pr_info("Region %d locked\n", region);
            break;

        case VBLOCK_UNLOCK_REGION:
            if (get_user(region, (int __user *)arg))
                return -EFAULT;
            if (region < 0 || region >= REGION_COUNT)
                return -EINVAL;

            mutex_lock(&region_lock);
            // Unlock the region by clearing the bit in the bitmap
            region_lock_bitmap[region / 32] &= ~(1 << (region % 32));
            mutex_unlock(&region_lock);
            pr_info("Region %d unlocked\n", region);
            break;

        case VBLOCK_READ_REGION:
            buf = kmalloc(REGION_SIZE, GFP_KERNEL);
            if (!buf)
                return -ENOMEM;

            mutex_lock(&region_lock);
            memcpy(buf, storage + (region * REGION_SIZE), REGION_SIZE);

            if (copy_to_user((char __user *)arg, buf, REGION_SIZE)) {
                kfree(buf);
                mutex_unlock(&region_lock);
                return -EFAULT;
            }

            kfree(buf);
            mutex_unlock(&region_lock);
            break;

        case VBLOCK_GET_INFO:
            if (copy_to_user((int __user *)arg, region_lock_bitmap, REGION_COUNT * sizeof(int)))
                return -EFAULT;
            break;

        case VBLOCK_ERASE_REGION:
            if (get_user(region, (int __user *)arg))
                return -EFAULT;
            if (region < 0 || region >= REGION_COUNT)
                return -EINVAL;

            mutex_lock(&region_lock);
            memset(storage + (region * REGION_SIZE), 0, REGION_SIZE);
            mutex_unlock(&region_lock);
            pr_info("Region %d erased\n", region);
            break;

        default:
            return -EINVAL;
    }
    return 0;
}

// File operations
static const struct file_operations vblock_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = vblock_ioctl,
};

// Module initialization function
static int __init vblock_init(void)
{
    int ret;

    pr_info("VBlock Storage Driver Loaded\n");

    // Dynamically allocate major number
    ret = alloc_chrdev_region(&vblock_dev, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("Failed to allocate device number\n");
        return ret;
    }

    // Register character device
    cdev_init(&vblock_cdev, &vblock_fops);
    vblock_cdev.owner = THIS_MODULE;
    ret = cdev_add(&vblock_cdev, vblock_dev, 1);
    if (ret < 0) {
        pr_err("Failed to add character device\n");
        unregister_chrdev_region(vblock_dev, 1);
        return ret;
    }

    // Create device class
    vblock_class = class_create(THIS_MODULE, DEVICE_NAME);
    if (IS_ERR(vblock_class)) {
        pr_err("Failed to create class\n");
        cdev_del(&vblock_cdev);
        unregister_chrdev_region(vblock_dev, 1);
        return PTR_ERR(vblock_class);
    }

    // Create device node
    if (IS_ERR(device_create(vblock_class, NULL, vblock_dev, NULL, DEVICE_NAME))) {
        pr_err("Failed to create device node\n");
        class_destroy(vblock_class);
        cdev_del(&vblock_cdev);
        unregister_chrdev_region(vblock_dev, 1);
        return -1;
    }

    // Allocate storage memory
    storage = kmalloc(STORAGE_SIZE, GFP_KERNEL);
    if (!storage) {
        pr_err("Failed to allocate storage memory\n");
        return -ENOMEM;
    }
    memset(storage, 0, STORAGE_SIZE);

    // Allocate mirror storage (for backups, if needed)
    mirror_storage = kmalloc(STORAGE_SIZE, GFP_KERNEL);
    if (!mirror_storage) {
        kfree(storage);
        pr_err("Failed to allocate mirror storage\n");
        return -ENOMEM;
    }

    // Dynamically allocate region lock bitmap
    region_lock_bitmap = kzalloc(REGION_COUNT * sizeof(int), GFP_KERNEL);
    if (!region_lock_bitmap) {
        kfree(mirror_storage);
        kfree(storage);
        pr_err("Failed to allocate region lock bitmap\n");
        return -ENOMEM;
    }

    pr_info("VBlock Storage Driver Initialized\n");
    return 0;
}

// Module exit function
static void __exit vblock_exit(void)
{
    // Clean up memory
    kfree(region_lock_bitmap);
    kfree(mirror_storage);
    kfree(storage);

    // Destroy device and class
    device_destroy(vblock_class, vblock_dev);
    class_destroy(vblock_class);

    // Unregister the character device
    cdev_del(&vblock_cdev);
    unregister_chrdev_region(vblock_dev, 1);

    pr_info("VBlock Storage Driver Unloaded\n");
}

// Backup function
int vblock_backup_to_file(const char *path)
{
    struct file *f;
    loff_t pos = 0;
    int ret;

    f = filp_open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (IS_ERR(f)) {
        pr_err("Failed to open file for backup\n");
        return PTR_ERR(f);
    }

    ret = kernel_write(f, storage, STORAGE_SIZE, &pos);
    if (ret < 0) {
        pr_err("Failed to write to file\n");
    }

    filp_close(f, NULL);
    return ret;
}

module_init(vblock_init);
module_exit(vblock_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A Simulated 4KB Block Storage Driver");

