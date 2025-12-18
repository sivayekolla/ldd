#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/semaphore.h>
#include <linux/rwlock.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>

MODULE_LICENSE("GPL");

#define MAX_PRINTERS 3
#define MAX_JOBS 10
#define NUM_USERS 4

struct print_job {
    char document[32];
    int pages;
    int priority;
    struct list_head list;
};

struct printer {
    int id;
    bool busy;
    char name[20];
    struct semaphore sem;
};

struct print_queue {
    struct list_head jobs;
    rwlock_t lock;
    int job_count;
    struct semaphore printer_sem;
    struct printer printers[MAX_PRINTERS];
};

static struct print_queue queue;
static struct task_struct *user_threads[NUM_USERS];
static bool stop_threads = false;

static void init_printers(void) {
    int i;
    
    for (i = 0; i < MAX_PRINTERS; i++) {
        queue.printers[i].id = i;
        queue.printers[i].busy = false;
        snprintf(queue.printers[i].name, sizeof(queue.printers[i].name),
                "Printer-%d", i);
        sema_init(&queue.printers[i].sem, 1);
    }
}

static int user_thread_fn(void *data) {
    int user_id = *(int *)data;
    struct print_job *job;
    int i;
    
    for (i = 0; i < 5 && !kthread_should_stop() && !stop_threads; i++) {
        job = kmalloc(sizeof(*job), GFP_KERNEL);
        if (!job) continue;
        
        snprintf(job->document, sizeof(job->document),
                "User%d_Doc%d.txt", user_id, i);
        job->pages = 1 + (user_id * 2) + (i % 5);
        job->priority = i % 3;
        
        write_lock(&queue.lock);
        list_add_tail(&job->list, &queue.jobs);
        queue.job_count++;
        write_unlock(&queue.lock);
        
        printk(KERN_INFO "User %d submitted: %s (%d pages, priority %d)\n",
               user_id, job->document, job->pages, job->priority);
        
        if (down_interruptible(&queue.printer_sem)) {
            kfree(job);
            break;
        }
        
        int printer_id = -1;
        for (int p = 0; p < MAX_PRINTERS; p++) {
            if (down_trylock(&queue.printers[p].sem) == 0) {
                printer_id = p;
                break;
            }
        }
        
        if (printer_id >= 0) {
            queue.printers[printer_id].busy = true;
            printk(KERN_INFO "  Printing on %s: %s\n",
                   queue.printers[printer_id].name, job->document);
            
            msleep(job->pages * 100);
            
            write_lock(&queue.lock);
            list_del(&job->list);
            queue.job_count--;
            write_unlock(&queue.lock);
            
            printk(KERN_INFO "  Finished: %s on %s\n",
                   job->document, queue.printers[printer_id].name);
            
            queue.printers[printer_id].busy = false;
            up(&queue.printers[printer_id].sem);
        }
        
        up(&queue.printer_sem);
        kfree(job);
        
        msleep(1000 + (user_id * 500));
    }
    
    return 0;
}

static int monitor_thread_fn(void *data) {
    struct print_job *job;
    int printer_id;
    
    while (!kthread_should_stop() && !stop_threads) {
        read_lock(&queue.lock);
        

        printk(KERN_INFO "Jobs in queue: %d\n", queue.job_count);
        
        list_for_each_entry(job, &queue.jobs, list) {
            printk(KERN_INFO "  %s (%d pages, priority %d)\n",
                   job->document, job->pages, job->priority);
        }
        
        read_unlock(&queue.lock);
        

        for (printer_id = 0; printer_id < MAX_PRINTERS; printer_id++) {
            if (down_trylock(&queue.printers[printer_id].sem) == 0) {
                printk(KERN_INFO "  %s: IDLE\n",
                       queue.printers[printer_id].name);
                up(&queue.printers[printer_id].sem);
            } else {
                printk(KERN_INFO "  %s: BUSY\n",
                       queue.printers[printer_id].name);
            }
        }
        
        msleep(3000);
    }
    
    return 0;
}

static int print_queue_show(struct seq_file *m, void *v) {
    struct print_job *job;
    int printer_id;
    int available = 0;
    


    
    read_lock(&queue.lock);
    seq_printf(m, "Jobs in Queue: %d\n\n", queue.job_count);
    
    list_for_each_entry(job, &queue.jobs, list) {
        seq_printf(m, "  %-20s %3d pages  Priority: %d\n",
                   job->document, job->pages, job->priority);
    }
    
    read_unlock(&queue.lock);
    
    seq_puts(m, "\nPrinter Status:\n");
    for (printer_id = 0; printer_id < MAX_PRINTERS; printer_id++) {
        if (down_trylock(&queue.printers[printer_id].sem) == 0) {
            seq_printf(m, "  %s: IDLE\n", queue.printers[printer_id].name);
            up(&queue.printers[printer_id].sem);
            available++;
        } else {
            seq_printf(m, "  %s: BUSY\n", queue.printers[printer_id].name);
        }
    }
    
    seq_printf(m, "\nAvailable printers: %d\n", available);
    
    return 0;
}

static int print_queue_open(struct inode *inode, struct file *file) {
    return single_open(file, print_queue_show, NULL);
}

static const struct proc_ops print_queue_fops = {
    .proc_open = print_queue_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static struct task_struct *monitor_thread;

static int __init print_queue_init(void) {
    int i;
    int user_ids[NUM_USERS];
    
    printk(KERN_INFO "Print Queue Manager Module Loading\n");
    
    INIT_LIST_HEAD(&queue.jobs);
    rwlock_init(&queue.lock);
    queue.job_count = 0;
    sema_init(&queue.printer_sem, MAX_PRINTERS);
    
    init_printers();
    
    proc_create("print_queue", 0444, NULL, &print_queue_fops);
    
    for (i = 0; i < NUM_USERS; i++) {
        user_ids[i] = i;
        user_threads[i] = kthread_run(user_thread_fn,
                                     &user_ids[i],
                                     "print_user%d", i);
        if (IS_ERR(user_threads[i])) {
            printk(KERN_ERR "Failed to create user thread %d\n", i);
        }
    }
    
    monitor_thread = kthread_run(monitor_thread_fn, NULL, "queue_monitor");
    if (IS_ERR(monitor_thread)) {
        printk(KERN_ERR "Failed to create monitor thread\n");
    }
    
    printk(KERN_INFO "Module loaded. Check /proc/print_queue\n");
    return 0;
}

static void __exit print_queue_exit(void) {
    struct print_job *job, *next;
    int i;
    
    printk(KERN_INFO "Print Queue Manager Module Unloading\n");
    
    stop_threads = true;
    
    for (i = 0; i < NUM_USERS; i++) {
        if (user_threads[i]) {
            kthread_stop(user_threads[i]);
        }
    }
    
    if (monitor_thread) {
        kthread_stop(monitor_thread);
    }
    
    remove_proc_entry("print_queue", NULL);
    
    write_lock(&queue.lock);
    list_for_each_entry_safe(job, next, &queue.jobs, list) {
        list_del(&job->list);
        kfree(job);
    }
    write_unlock(&queue.lock);
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(print_queue_init);
module_exit(print_queue_exit);
