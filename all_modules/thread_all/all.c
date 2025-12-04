#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Siva");
MODULE_DESCRIPTION("Kernel module example using kthread");


static struct task_struct *my_thread;


static int my_thread_fn(void *data)
{
    int count = 0;
    printk(KERN_INFO "kthread: thread started\n");


    while (!kthread_should_stop()){
        printk(KERN_INFO "kthread: running iteration %d\n", count++);
        ssleep(2); 
    }
    
    printk(KERN_INFO "kthread: thread stopping\n");
   return 0;
}

static int __init my_module_init(void)
{
    printk(KERN_INFO "kthread module init\n");


    my_thread = kthread_create(my_thread_fn, NULL, "my_kthread");
    if (IS_ERR(my_thread)) {
        printk(KERN_ERR "kthread: failed to create thread\n");
        return PTR_ERR(my_thread);
    }


    wake_up_process(my_thread);

    return 0;
}


static void __exit my_module_exit(void)
{
    printk(KERN_INFO "kthread module exit\n");


    if (my_thread) {
        kthread_stop(my_thread);
        printk(KERN_INFO "kthread: thread stopped\n");
    }
}


module_init(my_module_init);
module_exit(my_module_exit);

