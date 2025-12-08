#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
 
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mounika");
MODULE_DESCRIPTION("Example Linux Misc Driver");
 
#define BUF_SIZE 128
static char kernel_buffer[BUF_SIZE] = "Hello from misc driver!\n";
 
/* ---------- File Operations ---------- */
 
static ssize_t misc_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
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
 
static ssize_t misc_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
{
    if (count >= BUF_SIZE)
        count = BUF_SIZE - 1;
 
    if (copy_from_user(kernel_buffer, buf, count))
        return -EFAULT;
 
    kernel_buffer[count] = '\0';
    printk(KERN_INFO "misc_driver: kernel_buffer updated\n");
    return count;
}
 
static int misc_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "misc_driver: device opened\n");
    return 0;
}
 
static int misc_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "misc_driver: device closed\n");
    return 0;
}
 
/* ---------- File Operations Structure ---------- */
static const struct file_operations misc_fops = {
    .owner = THIS_MODULE,
    .read = misc_read,
    .write = misc_write,
    .open = misc_open,
    .release = misc_release,
};
 
/* ---------- Misc Device ---------- */
static struct miscdevice misc_dev = {
    .minor = MISC_DYNAMIC_MINOR,   // automatically assigned
    .name = "my_misc_device",
    .fops = &misc_fops,
    .mode = 0666,                  // device node permissions
};
 
/* ---------- Module Init/Exit ---------- */
static int __init misc_driver_init(void)
{
    int ret;
 
    ret = misc_register(&misc_dev);
    if (ret) {
        printk(KERN_ERR "Failed to register misc device\n");
        return ret;
    }
 
    printk(KERN_INFO "misc_driver loaded, device /dev/%s\n", misc_dev.name);
    return 0;
}
 
static void __exit misc_driver_exit(void)
{
    misc_deregister(&misc_dev);
    printk(KERN_INFO "misc_driver unloaded\n");
}
 
module_init(misc_driver_init);
module_exit(misc_driver_exit);
