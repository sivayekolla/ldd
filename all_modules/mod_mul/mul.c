#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>

static int a = 10, b = 20, mull;

module_param(a, int, S_IRUGO | S_IWUSR);
module_param(b, int, S_IRUGO | S_IWUSR);
module_param(mull, int, 0);

static int __init mul(void)
{
    mull = a * b;
    printk(KERN_INFO "Kernel loaded\n");
    printk(KERN_INFO "mul = %d\n", mull);
    return 0;
}

static void __exit out(void)
{
    printk(KERN_INFO "Kernel unloaded\n");
}

module_init(mul);
module_exit(out);

MODULE_LICENSE("GPL");   
