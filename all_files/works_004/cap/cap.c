#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/cred.h>
#include <linux/capability.h>
#include <linux/ioctl.h>
 
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mounika");
MODULE_DESCRIPTION("Driver Example Using CAP_SYS_MODULE");
 
#define DEVICE_NAME "cap_mod_dev"
#define IOCTL_PRIV_OP _IO('m', 1) // privileged operation
 
static dev_t dev_num;
static struct cdev my_cdev;
static char kernel_buffer[128] = "Initial data\n";
 
/* ---------- File Operations ---------- */
static int my_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "cap_mod_dev: device opened\n");
    return 0;
}
 
static int my_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "cap_mod_dev: device closed\n");
    return 0;
}
 
static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
    size_t len = strlen(kernel_buffer);
 
    if (*offset >= len)
        return 0;
 
    if (count > len - *offset)
        count = len - *offset;
 
    if (copy_to_user(buf, kernel_buffer + *offset, count))
        return -EFAULT;
 
    *offset += count;
    return count;
}
 
static ssize_t my_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
{
    if (count >= sizeof(kernel_buffer))
        count = sizeof(kernel_buffer) - 1;
 
    if (copy_from_user(kernel_buffer, buf, count))
        return -EFAULT;
 
    kernel_buffer[count] = '\0';
    printk(KERN_INFO "cap_mod_dev: buffer updated\n");
    return count;
}
 
/* ---------- IOCTL ---------- */
static long my_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    if (cmd == IOCTL_PRIV_OP) {
 
        /* Check CAP_SYS_MODULE */
        if (!capable(CAP_SYS_MODULE)) {
            printk(KERN_WARNING "cap_mod_dev: operation denied, requires CAP_SYS_MODULE\n");
            return -EPERM;
        }
 
        printk(KERN_INFO "cap_mod_dev: privileged operation performed\n");
        return 0;
    }
 
    return -EINVAL;
}
 
/* ---------- File Operations Structure ---------- */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release,
    .read = my_read,
    .write = my_write,
    .unlocked_ioctl = my_ioctl,
};
 
/* ---------- Module Init/Exit ---------- */
static int __init cap_mod_init(void)
{
    int ret;
 
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0)
        return ret;
 
    cdev_init(&my_cdev, &fops);
    ret = cdev_add(&my_cdev, dev_num, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev_num, 1);
        return ret;
    }
 
    printk(KERN_INFO "cap_mod_dev loaded: Major=%d Minor=%d\n",
           MAJOR(dev_num), MINOR(dev_num));
 
    return 0;
}
 
static void __exit cap_mod_exit(void)
{
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "cap_mod_dev unloaded\n");
}
 
module_init(cap_mod_init);
module_exit(cap_mod_exit);
