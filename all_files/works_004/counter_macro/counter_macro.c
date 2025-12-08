#include <linux/kernel.h>
#include <linux/module.h>
#define UNIQUE_ID()  __COUNTER__
MODULE_LICENSE("GPL");
static int __init counter_test_init(void)
{
    printk(KERN_INFO "ID1 = %d\n", UNIQUE_ID());
    printk(KERN_INFO "ID2 = %d\n", UNIQUE_ID());
    printk(KERN_INFO "ID3 = %d\n", UNIQUE_ID());
    printk(KERN_INFO "ID4 = %d\n", UNIQUE_ID());
    return 0;
}
static void __exit counter_test_exit(void){
 
}
module_init(counter_test_init);
module_exit(counter_test_exit);
