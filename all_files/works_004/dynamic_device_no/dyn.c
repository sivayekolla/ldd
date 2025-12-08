#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
 
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mounika");
MODULE_DESCRIPTION("Simple char driver with dynamic dev allocation");
 
static dev_t dev_number;          // holds major and minor
static struct cdev my_cdev;
 
static int my_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "Device opened\n");
    return 0;
}
 
static int my_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "Device closed\n");
    return 0;
}
 
static struct file_operations fops =
{
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release,
};
 
static int __init my_driver_init(void)
{
    int ret;
 
    // 1. Dynamically allocate device number
    ret = alloc_chrdev_region(&dev_number, 0, 1, "dyn_char_dev");
    if (ret < 0) {
        printk(KERN_ERR "Failed to allocate device number\n");
        return ret;
    }
 
    printk(KERN_INFO "Allocated Major = %d, Minor = %d\n",
           MAJOR(dev_number), MINOR(dev_number));
 
    // 2. Initialize cdev
    cdev_init(&my_cdev, &fops);
 
    // 3. Add cdev to kernel
    ret = cdev_add(&my_cdev, dev_number, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev_number, 1);
        printk(KERN_ERR "Failed to add cdev\n");
        return ret;
    }
 
    printk(KERN_INFO "Driver loaded successfully\n");
    return 0;
}
 
static void __exit my_driver_exit(void)
{
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_number, 1);
    printk(KERN_INFO "Driver unloaded\n");
}
 
module_init(my_driver_init);
module_exit(my_driver_exit);
