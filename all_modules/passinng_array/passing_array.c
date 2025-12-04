#include <linux/module.h>
#include<linux/kernel.h>
#include<linux/moduleparam.h>

MODULE_LICENSE("GPL");
int array[5];
static int count =0;
module_param_array(array,int,&count,S_IWUSR|S_IRUSR);

static int __init test(void)
{
	//int i=0;
	printk("%d",count);
	printk("pass array elememnts");
	for(int i=0;i<5;i++)
	{
		printk("%d\n",array[i]);
	}
	return 0;
}
static void __exit out(void)
{
		printk(KERN_DEBUG"unloaded");
}
module_init(test);
module_exit(out);
