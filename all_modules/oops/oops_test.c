#include<linux/kernel.h>
#include<linux/module.h>

static int __init value(void)
{
	printk(KERN_INFO "kernal loaded");
	

	*(int *)0x12 = 'a';
	return 0;
}
static void __exit out(void)
{
	printk(KERN_INFO "kernel unloaded");

}

MODULE_LICENSE("GPL");
module_init(value);
module_exit(out);
