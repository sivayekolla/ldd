#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/delay.h>

static struct task_struct *thread;


static int thread_fn(void *data)
{
    while (!kthread_should_stop()) {
        printk(KERN_ALERT "[KTHREAD_TIMER] tick\n");
        msleep(2000);
    }
    return 0;
}


static int __init kthread_timer_init(void)
{
    printk(KERN_ALERT "[KTHREAD_TIMER] module loaded\n");

    thread = kthread_run(thread_fn, NULL, "timer_thread");
    if (IS_ERR(thread)) {
        printk(KERN_ERR "[KTHREAD_TIMER] failed to create thread\n");
        return PTR_ERR(thread);
    }

    return 0;
}


static void __exit kthread_timer_exit(void)
{
    if (thread) {
        kthread_stop(thread);
    }

    printk(KERN_ALERT "[KTHREAD_TIMER] module unloaded\n");
}

module_init(kthread_timer_init);
module_exit(kthread_timer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shiva");
MODULE_DESCRIPTION("Kernel thread based timer");

