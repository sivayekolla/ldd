#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
 
MODULE_LICENSE("GPL");
 
#define NUM_DEVICES 5
 
static dev_t dev_numbers[NUM_DEVICES];   // store major/minor for each device
 
static int __init my_init(void)
{
    int i, ret;
 
    for (i = 0; i < NUM_DEVICES; i++) {
 
        ret = alloc_chrdev_region(&dev_numbers[i], 0, 1, "loop_dev");
 
        if (ret < 0) {
            printk(KERN_ERR "Failed at index %d\n", i);
 
            // cleanup previously allocated device numbers
            while (--i >= 0)
                unregister_chrdev_region(dev_numbers[i], 1);
 
            return ret;
        }
 
        printk(KERN_INFO "Allocated [%d] ? Major=%d Minor=%d\n",
               i, MAJOR(dev_numbers[i]), MINOR(dev_numbers[i]));
    }
 
    printk(KERN_INFO "All device numbers allocated successfully\n");
    return 0;
}
 
static void __exit my_exit(void)
{
    int i;
 
    for (i = 0; i < NUM_DEVICES; i++)
        unregister_chrdev_region(dev_numbers[i], 1);
 
    printk(KERN_INFO "Device numbers freed\n");
}
 
module_init(my_init);
module_exit(my_exit);
