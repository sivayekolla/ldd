#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>
#include <linux/cdev.h>
 
MODULE_LICENSE("GPL");
 
#define DEVICE_NAME "structdev"
#define IOCTL_SET_DATA _IOW('x', 1, struct mydata)
 
struct mydata {
    int value;     // only one member
};
 
static dev_t devno;
static struct cdev mycdev;
 
/* ioctl handler */
static long my_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct mydata temp;   // stack variable in kernel
 
    switch (cmd) {
 
        case IOCTL_SET_DATA:
            if (copy_from_user(&temp, (void __user *)arg, sizeof(temp)))
                return -EFAULT;
 
            printk(KERN_INFO "Received value = %d\n", temp.value);
            break;
 
        default:
            return -EINVAL;
    }
 
    return 0;
}
 
static struct file_operations fops = {
    .owner          = THIS_MODULE,
    .unlocked_ioctl = my_ioctl,
};
 
static int __init mod_init(void)
{
    alloc_chrdev_region(&devno, 0, 1, DEVICE_NAME);
    cdev_init(&mycdev, &fops);
    cdev_add(&mycdev, devno, 1);
 
    printk(KERN_INFO "Loaded: major=%d\n", MAJOR(devno));
    return 0;
}
 
static void __exit mod_exit(void)
{
    cdev_del(&mycdev);
    unregister_chrdev_region(devno, 1);
    printk(KERN_INFO "Unloaded.\n");
}
 
module_init(mod_init);
module_exit(mod_exit);
