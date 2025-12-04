#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>

static int num = 5, factorial = 1;

module_param(num, int, S_IRUGO | S_IWUSR);
module_param(factorial, int, 0);

static int __init factorial_init(void)
{
    int i = 1;
    
    while (i <= num) {
        factorial *= i;  // Multiply factorial by i
        i++;  // Increment i
    }

    printk(KERN_INFO "Kernel loaded\n");
    printk(KERN_INFO "Factorial of %d = %d\n", num, factorial);
    return 0;
}

static void __exit factorial_exit(void)
{
    printk(KERN_INFO "Kernel unloaded\n");
}

module_init(factorial_init);
module_exit(factorial_exit);

MODULE_LICENSE("GPL");

