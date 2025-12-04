#include <linux/kernel.h>
#include <linux/module.h>

// Prototype for the function
void hello_1(void);

void hello_1(void) {
    printk(KERN_INFO "Hello from hello_1.c!\n");
}

MODULE_LICENSE("GPL");  // This should be outside of any function

