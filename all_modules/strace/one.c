#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/printk.h>

void my_function(void)
{
    pr_info("Hello from my_function\n");
}

static int __init one_init(void)
{
    pr_info("Module loaded\n");
    my_function();
    return 0;
}

static void __exit one_exit(void)
{
    pr_info("Module unloaded\n");
}

module_init(one_init);
module_exit(one_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Siva");
MODULE_DESCRIPTION("Minimal kernel module example");

