#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("You");
MODULE_DESCRIPTION("Kernel module that only does something on exit");

static int __init empty_init(void)
{
    /* Module loads silently */
    return 0;
}

static void __exit only_exit(void)
{
    printk(KERN_INFO "Module is being unloaded (EXIT function called)\n");
}

//module_init(empty_init);
module_exit(only_exit);

