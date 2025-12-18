#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/atomic.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/kthread.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");
static atomic_t counter1 = ATOMIC_INIT(0);
static atomic_t counter2 = ATOMIC_INIT(0);
static atomic_t counter3 = ATOMIC_INIT(0);
static atomic_t total_ops = ATOMIC_INIT(0);

static struct task_struct *counter_thread;
static bool stop_thread = false;

static int counter_worker(void *data) {
    while (!kthread_should_stop() && !stop_thread) {
        atomic_inc(&counter1);
        
        if (atomic_read(&counter1) % 2 == 0) {
            atomic_inc(&counter2);
        }
        
        if (atomic_read(&counter1) % 3 == 0) {
            atomic_inc(&counter3);
        }
        
        atomic_inc(&total_ops);
        
        if (atomic_read(&total_ops) % 100 == 0) {
            printk(KERN_INFO "Atomic counters: C1=%d C2=%d C3=%d Ops=%d\n",
                   atomic_read(&counter1),
                   atomic_read(&counter2),
                   atomic_read(&counter3),
                   atomic_read(&total_ops));
        }
        
        msleep(100);
    }
    return 0;
}

static int atomic_stats_show(struct seq_file *m, void *v) {
    int c1 = atomic_read(&counter1);
    int c2 = atomic_read(&counter2);
    int c3 = atomic_read(&counter3);
    int total = atomic_read(&total_ops);
    

    seq_printf(m, "Counter 1: %d\n", c1);
    seq_printf(m, "Counter 2: %d\n", c2);
    seq_printf(m, "Counter 3: %d\n", c3);
    seq_printf(m, "Total Operations: %d\n\n", total);
    
    if (total > 0) {

        seq_printf(m, "Counter 1: %d\n", (c1 * 1000) / total);
        seq_printf(m, "Counter 2: %d\n", (c2 * 1000) / total);
        seq_printf(m, "Counter 3: %d\n", (c3 * 1000) / total);
    }
    
    return 0;
}

static int atomic_stats_open(struct inode *inode, struct file *file) {
    return single_open(file, atomic_stats_show, NULL);
}

static ssize_t atomic_stats_write(struct file *file, const char __user *buffer,
                                  size_t count, loff_t *ppos) {
    char cmd[20];
    
    if (count > sizeof(cmd) - 1) return -EINVAL;
    if (copy_from_user(cmd, buffer, count)) return -EFAULT;
    
    cmd[count] = '\0';
    
    if (strncmp(cmd, "reset", 5) == 0) {
        atomic_set(&counter1, 0);
        atomic_set(&counter2, 0);
        atomic_set(&counter3, 0);
        atomic_set(&total_ops, 0);
        printk(KERN_INFO "Counters reset\n");
    } else if (strncmp(cmd, "add1", 4) == 0) {
        atomic_inc(&counter1);
    } else if (strncmp(cmd, "add2", 4) == 0) {
        atomic_inc(&counter2);
    } else if (strncmp(cmd, "add3", 4) == 0) {
        atomic_inc(&counter3);
    }
    
    return count;
}

static const struct proc_ops atomic_stats_fops = {
    .proc_open = atomic_stats_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
    .proc_write = atomic_stats_write,
};

static int __init atomic_counter_init(void) {
    printk(KERN_INFO "Atomic Counter Module Loading\n");
    
    proc_create("atomic_stats", 0644, NULL, &atomic_stats_fops);
    
    counter_thread = kthread_run(counter_worker, NULL, "counter_worker");
    if (IS_ERR(counter_thread)) {
        printk(KERN_ERR "Failed to create thread\n");
        remove_proc_entry("atomic_stats", NULL);
        return PTR_ERR(counter_thread);
    }
    
    printk(KERN_INFO "Module loaded. Check /proc/atomic_stats\n");
    return 0;
}

static void __exit atomic_counter_exit(void) {
    printk(KERN_INFO "Atomic Counter Module Unloading\n");
    
    stop_thread = true;
    if (counter_thread && !IS_ERR(counter_thread)) {
        kthread_stop(counter_thread);
    }
    
    remove_proc_entry("atomic_stats", NULL);
    
    printk(KERN_INFO "Final: C1=%d C2=%d C3=%d Ops=%d\n",
           atomic_read(&counter1),
           atomic_read(&counter2),
           atomic_read(&counter3),
           atomic_read(&total_ops));
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(atomic_counter_init);
module_exit(atomic_counter_exit);
