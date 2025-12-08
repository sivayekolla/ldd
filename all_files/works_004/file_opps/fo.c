#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
 
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mounika");
MODULE_DESCRIPTION("Example driver showing file operations registration");
 
#define BUF_SIZE 128
 
static dev_t dev_num;           // will store major/minor
static struct cdev my_cdev;     // char device structure
static char kernel_buffer[BUF_SIZE] = "Hello from kernel!\n";
 
/* ---------- File Operations ---------- */
 
static int my_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydev: opened\n");
    return 0;
}
 
static int my_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydev: closed\n");
    return 0;
}
 
static ssize_t my_read(struct file *file, char __user *user_buf, size_t count, loff_t *offset)
{
    size_t len = strlen(kernel_buffer);
 
    if (*offset >= len)
        return 0;   // no more data
 
    if (count > len - *offset)
        count = len - *offset;
 
    if (copy_to_user(user_buf, kernel_buffer + *offset, count))
        return -EFAULT;
 
    *offset += count;
    printk(KERN_INFO "mydev: read %zu bytes\n", count);
    return count;
}
 
static ssize_t my_write(struct file *file, const char __user *user_buf, size_t count, loff_t *offset)
{
    if (count >= BUF_SIZE)
        count = BUF_SIZE - 1;
 
    if (copy_from_user(kernel_buffer, user_buf, count))
        return -EFAULT;
 
    kernel_buffer[count] = '\0';  // null terminate
 
    printk(KERN_INFO "mydev: wrote %zu bytes\n", count);
    return count;
}
 
/* ---------- Register File Operations Structure ---------- */
 
static struct file_operations fops =
{
    .owner = THIS_MODULE,
    .open = my_open,
    .read = my_read,
    .write = my_write,
    .release = my_release,
};
 
/* ---------- Module Init ---------- */
 
static int __init mydriver_init(void)
{
    int ret;
 
    // allocate major/minor dynamically
    ret = alloc_chrdev_region(&dev_num, 0, 1, "fileops_dev");
    if (ret < 0) {
        printk(KERN_ERR "Failed to allocate device number\n");
        return ret;
    }
 
    printk(KERN_INFO "Registered Major=%d Minor=%d\n", MAJOR(dev_num), MINOR(dev_num));
 
    // init and add cdev
    cdev_init(&my_cdev, &fops);
    ret = cdev_add(&my_cdev, dev_num, 1);
 
    if (ret < 0) {
        unregister_chrdev_region(dev_num, 1);
        printk(KERN_ERR "Failed to add cdev\n");
        return ret;
    }
 
    printk(KERN_INFO "Driver loaded successfully\n");
    return 0;
}
 
/* ---------- Module Exit ---------- */
 
static void __exit mydriver_exit(void)
{
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "Driver unloaded\n");
}
 
module_init(mydriver_init);
module_exit(mydriver_exit);
