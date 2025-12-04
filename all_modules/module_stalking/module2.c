#include <linux/module.h>
#include <linux/kernel.h>

MODULE_LICENSE("GPL");

extern int add(int a, int b);

static int __init add_1(void)
{
    int result = add(3, 5);
    printk(KERN_INFO "Result = %d\n", result);
    return 0;
}

static void __exit out(void)
{
    printk(KERN_INFO "Kernel module unloaded\n");
}

module_init(add_1);
module_exit(out);

