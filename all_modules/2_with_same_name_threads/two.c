#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Siva");
MODULE_DESCRIPTION("Launch two kernel threads with unique names");

#define NUM_THREADS 2

static struct task_struct *threads[NUM_THREADS];
static int thread_ids[NUM_THREADS];


static int thread_fn(void *data)
{
    int id = *(int *)data;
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
    int i;
    char name[16];

    printk(KERN_INFO "two_kthreads: module init\n");

    for (i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        snprintf(name, sizeof(name), "my_thread_%d", thread_ids[i]);

        threads[i] = kthread_create(thread_fn, &thread_ids[i], name);
        if (IS_ERR(threads[i])) {
            printk(KERN_ERR "Failed to create thread %d\n", i + 1);

            while (--i >= 0)
                kthread_stop(threads[i]);
            return PTR_ERR(threads[i]);
        }

        wake_up_process(threads[i]);
    }

    return 0;
}

static void __exit two_kthreads_exit(void)
{
    int i;
    printk(KERN_INFO "two_kthreads: module exit\n");

    for (i = 0; i < NUM_THREADS; i++) {
        if (threads[i])
            kthread_stop(threads[i]);
    }

    printk(KERN_INFO "two_kthreads: all threads stopped\n");
}

module_init(two_kthreads_init);
module_exit(two_kthreads_exit);

