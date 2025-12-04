#include <linux/module.h>  // Required for all kernel modules
#include <linux/kernel.h>  // Required for KERN_INFO
#include <linux/init.h>    // Required for the macros

// The init function - executed when the module is loaded
static int __init hello_world_init(void)
{
    printk(KERN_INFO "Hello, World!\n");  // Print to the kernel log
    return 0;  // Return 0 means successful initialization
}

// The exit function - executed when the module is unloaded
static void __exit hello_world_exit(void)
{
    printk(KERN_INFO "Goodbye, World!\n");  // Print to the kernel log
}

// Register the init and exit functions
module_init(hello_world_init);  // Register the init function
module_exit(hello_world_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple Hello World kernel module");
