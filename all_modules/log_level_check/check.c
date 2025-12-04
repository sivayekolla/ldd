#include<linux/module.h>
#include<linux/kernel.h>

MODULE_LICENSE("GPL");

static void __init on (void)
{
	 printk(KERN_EMERG "emergency");
	 printk(KERN_ALERT "alert");
	 printk(KERN_CRIT "crit");
	 printk(KERN_ERR "error");
	 printk(KERN_WARNING "warning");
	 printk(KERN_NOTICE "notice");
	 printk(KERN_EMERG "emergency");

}
static void __exit off(void)
{
	printk("unloaded");
}

