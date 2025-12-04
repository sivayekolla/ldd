#include <linux/kernel.h>
#include <linux/module.h>

MODULE_LICENSE("GPL");

int add(int a, int b)
{
    printk(KERN_INFO "sum of %d + %d is %d\n", a, b, a + b);
    return a + b;
}
EXPORT_SYMBOL(add);

