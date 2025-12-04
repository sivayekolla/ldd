#include<linux/module.h>
#include<linux/init.h>
#include<linux/kernel.h>
static int a=10,b=20,sum;

module_param(a, int, S_IRUGO | S_IWUSR); // Permission to read and write by the user
module_param(b, int, S_IRUGO | S_IWUSR); // Same permission for b
module_param(sum, int, 0);
//dule_param(b,int,20);
//module_param(sum,int,0);

static int __init add(void)
{
//	int a=10,b=20,sum;
	sum=a+b;
	printk(KERN_INFO"kernal LOADED");
	printk(KERN_INFO"sum =%d\n",sum);
	return 0;
}
static void  __exit out(void)
{
	printk(KERN_INFO"UNLOADED");
}
module_init(add);
module_exit(out);
MODULE_LICENSE("GPL");
