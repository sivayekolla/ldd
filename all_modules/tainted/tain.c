#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

//MODULE_LICENSE("Proprietary");   // This will taint the kernel
MODULE_AUTHOR("Siva");
MODULE_DESCRIPTION("Tainted kernel example module");

static int __init vm_init(void)
{
    printk(KERN_INFO "Tainted kernel module loaded.\n");
    return 0;
}

static void __exit vm_exit(void)
{
    printk(KERN_INFO "Tainted kernel module unloaded.\n");
}

module_init(vm_init);
module_exit(vm_exit);
