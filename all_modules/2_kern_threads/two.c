#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Siva");
MODULE_DESCRIPTION("Launch two kernel threads example");

static struct task_struct *thread1;
static struct task_struct *thread1;

// Thread function template
static int thread_fn(void *data)
{
    int id = *(int *)data; // Thread identifier
    int count = 0;

    printk(KERN_INFO "kthread %d: started\n", id);

    while (!kthread_should_stop()) {
        printk(KERN_INFO "kthread %d: running iteration %d\n", id, count++);
        ssleep(2);
    }

    printk(KERN_INFO "kthread %d: stopping\n", id);
    return 0;
}

static int __init two_kthreads_init(void)
{
    static int id1 = 1, id2 = 2;

    printk(KERN_INFO "two_kthreads: module init\n");

    // Create the first thread
    thread1 = kthread_create(thread_fn, &id1, "thread_1");
    if (IS_ERR(thread1)) {
        printk(KERN_ERR "Failed to create thread 1\n");
        return PTR_ERR(thread1);
    }
    wake_up_process(thread1);

    // Create the second thread
    thread2 = kthread_create(thread_fn, &id2, "thread_2");
    if (IS_ERR(thread2)) {
        printk(KERN_ERR "Failed to create thread 2\n");
        kthread_stop(thread1);
        return PTR_ERR(thread2);
    }
    wake_up_process(thread2);

    return 0;
}

static void __exit two_kthreads_exit(void)
{
    printk(KERN_INFO "two_kthreads: module exit\n");

    if (thread1)
        kthread_stop(thread1);
    if (thread2)
        kthread_stop(thread2);

    printk(KERN_INFO "two_kthreads: threads stopped\n");
}

module_init(two_kthreads_init);
module_exit(two_kthreads_exit);

