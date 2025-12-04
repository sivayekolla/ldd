#include<linux/kernel.h>
#include<linux/module.h>

static int __init value(void)
{
	printk(KERN_INFO"%u",num_online_cpus());
	return 0;
}
static void __exit out(void)
{}
MODULE_LICENSE("GPL");
module_init(value);
module_exit(out);
