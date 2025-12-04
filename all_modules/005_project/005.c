#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>
#include <linux/mutex.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/cdev.h>

#define DEVICE_NAME "vblock_device"
#define DEVICE_MAJOR 0  
#define STORAGE_SIZE 4096
#define REGION_SIZE 512
#define REGION_COUNT (STORAGE_SIZE / REGION_SIZE)

#define VBLOCK_LOCK_REGION _IOW('v', 1, int)
#define VBLOCK_UNLOCK_REGION _IOW('v', 2, int)
#define VBLOCK_READ_REGION _IOR('v', 3, char *)
#define VBLOCK_GET_INFO _IOR('v', 4, int *)
#define VBLOCK_ERASE_REGION _IOW('v', 5, int)

static int *region_lock_bitmap;
static int *user_keys;
static int key_count = 0;
static int mirror_enable = 0;

static DEFINE_MUTEX(region_lock);
static DEFINE_SEMAPHORE(read_semaphore);

static struct cdev vblock_cdev;
static dev_t vblock_dev;

static char *storage;
static char *mirror_storage;

static long vblock_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    int region;
    char *buf = NULL;
    int key;
    
    switch (cmd) {
        case VBLOCK_LOCK_REGION:
            if (get_user(region, (int __user *)arg))
                return -EFAULT;
            if (region < 0 || region >= REGION_COUNT)
                return -EINVAL;

            mutex_lock(&region_lock);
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
            region_lock_bitmap[region / 32] &= ~(1 << (region % 32));
            mutex_unlock(&region_lock);
            pr_info("Region %d unlocked\n", region);
            break;

        case VBLOCK_READ_REGION:
            buf = kmalloc(REGION_SIZE, GFP_KERNEL);
            if (!buf)
                return -ENOMEM;

            down(&read_semaphore);
            memcpy(buf, storage + (region * REGION_SIZE), REGION_SIZE);

            if (copy_to_user((char __user *)arg, buf, REGION_SIZE)) {
                kfree(buf);
                up(&read_semaphore);
                return -EFAULT;
            }

            kfree(buf);
            up(&read_semaphore);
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

static const struct file_operations vblock_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = vblock_ioctl,
};

static int __init vblock_init(void) {
    int ret;

    pr_info("VBlock Storage Driver Loaded\n");

    ret = alloc_chrdev_region(&vblock_dev, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("Failed to allocate device number\n");
        return ret;
    }

    cdev_init(&vblock_cdev, &vblock_fops);
    vblock_cdev.owner = THIS_MODULE;
    ret = cdev_add(&vblock_cdev, vblock_dev, 1);
    if (ret < 0) {
        pr_err("Failed to add character device\n");
        unregister_chrdev_region(vblock_dev, 1);
        return ret;
    }

    storage = kmalloc(STORAGE_SIZE, GFP_KERNEL);
    if (!storage) {
        pr_err("Failed to allocate storage\n");
        return -ENOMEM;
    }

    mirror_storage = kmalloc(STORAGE_SIZE, GFP_KERNEL);
    if (!mirror_storage) {
        kfree(storage);
        pr_err("Failed to allocate mirror storage\n");
        return -ENOMEM;
    }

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

static void __exit vblock_exit(void) {
    kfree(region_lock_bitmap);
    kfree(mirror_storage);
    kfree(storage);
    cdev_del(&vblock_cdev);
    unregister_chrdev_region(vblock_dev, 1);
    pr_info("VBlock Storage Driver Unloaded\n");
}

EXPORT_SYMBOL(vblock_backup_to_file);

int vblock_backup_to_file(const char *path) {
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


