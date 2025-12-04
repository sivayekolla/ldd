#include<linux/kernel.h>
#include<linux/module.h>
#include<linux/init.h>
int count =1;
char * name="torcher";

module_param(count,int,0);
module_param(name,charp,S_IRUGO);

static int __init value(void)
{
	        printk(KERN_INFO "module loaded");
	printk(KERN_INFO "value: %d",count);
	for(int i=0;i<count;i++)
	{
		printk(KERN_INFO "the string is : %s",name);
	}
	return 0;
}
static void __exit end(void)
{
	printk(KERN_INFO "module unloaded");        
}
MODULE_LICENSE("GPL");
module_init(value);
module_exit(end);
