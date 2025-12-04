#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

MODULE_LICENSE("GPL");

void real_func(void)
{
    pr_info("real_func called\n");
}

void alias_func(void) __attribute__((alias("real_func")));

static int __init my_init(void)
{
    alias_func();  // actually calls real_func
    return 0;
}

static void __exit my_exit(void)
{
    pr_info("Module exit\n");
}

module_init(my_init);
module_exit(my_exit);

