#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/seqlock.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/ktime.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

MODULE_LICENSE("GPL");

#define NUM_UPDATERS 2
#define NUM_READERS 3

struct system_stats {
    seqlock_t lock;
    u64 interrupt_count;
    u64 packet_count;
    u64 memory_used;
    u64 last_update;
};

struct system_stats stats;
struct task_struct *updater_threads[NUM_UPDATERS];
struct task_struct *reader_threads[NUM_READERS];
bool stop_threads = false;

static int updater_thread_fn(void *data) {
    int updater_id = *(int *)data;
    
    while (!kthread_should_stop() && !stop_threads) {
        write_seqlock(&stats.lock);
        
        stats.interrupt_count += 1 + updater_id;
        stats.packet_count += 10 + (updater_id * 5);
        stats.memory_used = (stats.memory_used + 1024) % (1024 * 1024);
        stats.last_update = ktime_get_ns();
        
        write_sequnlock(&stats.lock);
        
        msleep(500 + (updater_id * 100));
    }
    return 0;
}

static int reader_thread_fn(void *data) {
    int reader_id = *(int *)data;
    unsigned int seq;
    u64 interrupts, packets, memory, timestamp;
    int retries;
    
    while (!kthread_should_stop() && !stop_threads) {
        retries = 0;
        
        do {
            seq = read_seqbegin(&stats.lock);
            interrupts = stats.interrupt_count;
            packets = stats.packet_count;
            memory = stats.memory_used;
            timestamp = stats.last_update;
            retries++;
        } while (read_seqretry(&stats.lock, seq));
        
        if (retries > 1) {
            printk(KERN_INFO "Reader %d: %d retries\n", reader_id, retries);
        }
        
        msleep(1000 + (reader_id * 300));
    }
    return 0;
}

static int stats_show_proc_show(struct seq_file *m, void *v) {
    unsigned int seq;
    u64 interrupts, packets, memory, timestamp;
    int retries = 0;
    
    do {
        seq = read_seqbegin(&stats.lock);
        interrupts = stats.interrupt_count;
        packets = stats.packet_count;
        memory = stats.memory_used;
        timestamp = stats.last_update;
        retries++;
    } while (read_seqretry(&stats.lock, seq));
    
    seq_printf(m, "Interrupt Count: %llu\n", interrupts);
    seq_printf(m, "Packet Count: %llu\n", packets);
    seq_printf(m, "Memory Used: %llu\n", memory);
    seq_printf(m, "Read retries: %d\n", retries);
    
    return 0;
}

static int stats_show_proc_open(struct inode *inode, struct file *file) {
    return single_open(file, stats_show_proc_show, NULL);
}

static const struct proc_ops stats_show_proc_fops = {
    .proc_open = stats_show_proc_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init stats_monitor_init(void) {
    int i;
    int updater_ids[NUM_UPDATERS];
    int reader_ids[NUM_READERS];
    
    printk(KERN_INFO "Stats Monitor Loading\n");
    
    seqlock_init(&stats.lock);
    stats.interrupt_count = 0;
    stats.packet_count = 0;
    stats.memory_used = 0;
    stats.last_update = ktime_get_ns();
    
    proc_create("system_stats", 0444, NULL, &stats_show_proc_fops);
    
    for (i = 0; i < NUM_UPDATERS; i++) {
        updater_ids[i] = i;
        updater_threads[i] = kthread_run(updater_thread_fn,
                                        &updater_ids[i],
                                        "updater%d", i);
        if (IS_ERR(updater_threads[i])) {
            printk(KERN_ERR "Failed updater %d\n", i);
        }
    }
    
    for (i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i;
        reader_threads[i] = kthread_run(reader_thread_fn,
                                       &reader_ids[i],
                                       "reader%d", i);
        if (IS_ERR(reader_threads[i])) {
            printk(KERN_ERR "Failed reader %d\n", i);
        }
    }
    
    printk(KERN_INFO "Check /proc/system_stats\n");
    return 0;
}

static void __exit stats_monitor_exit(void) {
    int i;
    
    printk(KERN_INFO "Stats Monitor Unloading\n");
    
    stop_threads = true;
    
    for (i = 0; i < NUM_UPDATERS; i++) {
        if (updater_threads[i]) {
            kthread_stop(updater_threads[i]);
        }
    }
    
    for (i = 0; i < NUM_READERS; i++) {
        if (reader_threads[i]) {
            kthread_stop(reader_threads[i]);
        }
    }
    
    remove_proc_entry("system_stats", NULL);
    
    printk(KERN_INFO "Intr: %llu, Pkts: %llu\n", 
           stats.interrupt_count, stats.packet_count);
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(stats_monitor_init);
module_exit(stats_monitor_exit);
