#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
 
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mounika");
MODULE_DESCRIPTION("Example driver showing access_ok usage");
 
#define BUF_SIZE 128
 
static dev_t dev_num;
static struct cdev my_cdev;
static char kernel_buffer[BUF_SIZE] = "Initial Kernel Data\n";
 
/* ---------- File Operations ---------- */
 
static int my_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "file_access_ok: device opened\n");
    return 0;
}
 
static int my_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "file_access_ok: device closed\n");
    return 0;
}
 
/* ---------- Read ---------- */
static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
    size_t len = strlen(kernel_buffer);
 
    if (*offset >= len)
        return 0;
 
    if (count > len - *offset)
        count = len - *offset;
 
    /* Check if user pointer is valid for writing */
    if (!access_ok(buf, count)) {
        printk(KERN_WARNING "file_access_ok: invalid user pointer in read\n");
        return -EFAULT;
    }
 
    if (copy_to_user(buf, kernel_buffer + *offset, count))
        return -EFAULT;
 
    *offset += count;
    printk(KERN_INFO "file_access_ok: read %zu bytes\n", count);
    return count;
}
 
/* ---------- Write ---------- */
static ssize_t my_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
{
    if (count >= BUF_SIZE)
        count = BUF_SIZE - 1;
 
    /* Check if user pointer is valid for reading */
    if (!access_ok(buf, count)) {
        printk(KERN_WARNING "file_access_ok: invalid user pointer in write\n");
        return -EFAULT;
    }
 
    if (copy_from_user(kernel_buffer, buf, count))
        return -EFAULT;
 
    kernel_buffer[count] = '\0';
 
    printk(KERN_INFO "file_access_ok: wrote %zu bytes\n", count);
    return count;
}
 
/* ---------- File Operations Structure ---------- */
static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release,
    .read = my_read,
    .write = my_write,
};
 
/* ---------- Module Init/Exit ---------- */
static int __init access_ok_init(void)
{
    int ret;
 
    ret = alloc_chrdev_region(&dev_num, 0, 1, "file_access_ok");
    if (ret < 0) {
        printk(KERN_ERR "Failed to allocate dev number\n");
        return ret;
    }
 
    cdev_init(&my_cdev, &fops);
    ret = cdev_add(&my_cdev, dev_num, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev_num, 1);
        printk(KERN_ERR "Failed to add cdev\n");
        return ret;
    }
 
    printk(KERN_INFO "file_access_ok loaded: Major=%d Minor=%d\n",
           MAJOR(dev_num), MINOR(dev_num));
 
    return 0;
}
 
static void __exit access_ok_exit(void)
{
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "file_access_ok unloaded\n");
}
 
module_init(access_ok_init);
module_exit(access_ok_exit);
