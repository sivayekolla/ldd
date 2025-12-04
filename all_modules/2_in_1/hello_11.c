#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

// Declare the functions from hello_1.c and hello_2.c
extern void hello_1(void);
extern void func(void);

static int __init hello_init(void)
{
    printk(KERN_INFO "Hello, Kernel! Module loaded.\n");

    // Call the functions from hello_1.c and hello_2.c
    hello_1();
    func();

    return 0;
}

static void __exit hello_exit(void)
{
    printk(KERN_INFO "Goodbye, Kernel! Module unloaded.\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("Simple Hello World Kernel Module with Multiple Source Files");


