#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>

MODULE_LICENSE("GPL");

// Forward declaration
static void __exit addr_demo_exit(void);

static int __init addr_demo_init(void)
{
    void *ptr1, *ptr2;
    int stack_var;
    
    ptr1 = kmalloc(256, GFP_KERNEL);
    ptr2 = kmalloc(512, GFP_KERNEL);
    
    if (!ptr1 || !ptr2) {
        kfree(ptr1);
        kfree(ptr2);
        return -ENOMEM;
    }
    
    stack_var = 42;
    
 
    pr_info("   ptr1 (%%p)  : %p\n", ptr1);
    pr_info("   ptr1 (%%px) : %px\n", ptr1);
    pr_info("   ptr1 (%%pK) : %pK\n", ptr1);
    
    pr_info("\n   ptr2 (%%p)  : %p\n", ptr2);
    pr_info("   ptr2 (%%px) : %px\n", ptr2);
    pr_info("   ptr2 (%%pK) : %pK\n", ptr2);
    

    pr_info("   &stack_var : %p\n", &stack_var);
    pr_info("   value      : %d\n", stack_var);
    

    pr_info("   %%p  : %p\n", NULL);
    pr_info("   %%px : %px\n", NULL);
    pr_info("   %%pK : %pK\n", NULL);
    

    pr_info("   init: %p\n", addr_demo_init);
    pr_info("   exit: %p\n", addr_demo_exit);
    

    
    kfree(ptr1);
    kfree(ptr2);
    return 0;
}

static void __exit addr_demo_exit(void)
{
    pr_info("Address demo unloaded\n");
}

module_init(addr_demo_init);
module_exit(addr_demo_exit);
