
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/spinlock.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/circ_buf.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/jiffies.h>

MODULE_LICENSE("GPL");

#define BUFFER_SIZE 1024
#define NUM_SENSORS 3
#define NUM_PROCESSORS 2

struct sensor_buffer {
    struct circ_buf circ;
    spinlock_t lock;
    int overflow_count;
    char data[BUFFER_SIZE];
};

struct sensor_buffer buffer;
struct task_struct *sensor_threads[NUM_SENSORS];
struct task_struct *processor_threads[NUM_PROCESSORS];
bool stop_threads = false;


static int sensor_thread_fn(void *data) {
    int sensor_id = *(int *)data;
    char sensor_data[32];
    int len;
    unsigned long flags;
    
    while (!kthread_should_stop() && !stop_threads) {
        len = snprintf(sensor_data, sizeof(sensor_data),
                      "Sensor%d: %lu\n", sensor_id, jiffies);
        
        spin_lock_irqsave(&buffer.lock, flags);
        
        if (CIRC_SPACE(buffer.circ.head, buffer.circ.tail, BUFFER_SIZE) >= len) {
            int head = buffer.circ.head;
            int space_to_end = CIRC_SPACE_TO_END(buffer.circ.head, 
                                                 buffer.circ.tail, 
                                                 BUFFER_SIZE);
            
            if (len <= space_to_end) {
                memcpy(buffer.data + head, sensor_data, len);
            } else {
                int first_part = space_to_end;
                int second_part = len - space_to_end;
                memcpy(buffer.data + head, sensor_data, first_part);
                memcpy(buffer.data, sensor_data + first_part, second_part);
            }
            
            smp_wmb();
            buffer.circ.head = (head + len) & (BUFFER_SIZE - 1);
        } else {
            buffer.overflow_count++;
            if (buffer.overflow_count % 10 == 0) {
                printk(KERN_WARNING "Buffer overflow! Count: %d\n",
                       buffer.overflow_count);
            }
        }
        
        spin_unlock_irqrestore(&buffer.lock, flags);
        
        usleep_range(1000, 5000);
    }
    return 0;
}


static int processor_thread_fn(void *data) {
    int proc_id = *(int *)data;
    char read_buf[128];
    unsigned long flags;
    
    while (!kthread_should_stop() && !stop_threads) {
        spin_lock_irqsave(&buffer.lock, flags);
        
        int tail = buffer.circ.tail;
        int avail = CIRC_CNT(buffer.circ.head, buffer.circ.tail, BUFFER_SIZE);
        
        if (avail > 0) {
            int to_read = min(avail, (int)sizeof(read_buf) - 1);
            int contig = CIRC_CNT_TO_END(buffer.circ.head, 
                                        buffer.circ.tail, 
                                        BUFFER_SIZE);
            
            if (to_read <= contig) {
                memcpy(read_buf, buffer.data + tail, to_read);
            } else {
                int first_part = contig;
                int second_part = to_read - contig;
                memcpy(read_buf, buffer.data + tail, first_part);
                memcpy(read_buf + first_part, buffer.data, second_part);
            }
            
            read_buf[to_read] = '\0';
            smp_mb();
            buffer.circ.tail = (tail + to_read) & (BUFFER_SIZE - 1);
            
            spin_unlock_irqrestore(&buffer.lock, flags);
            
            if (proc_id == 0 && (jiffies % 20 == 0)) {
                printk(KERN_INFO "Processor%d: Processed %d bytes\n",
                       proc_id, to_read);
            }
        } else {
            spin_unlock_irqrestore(&buffer.lock, flags);
            usleep_range(100, 1000);
        }
        
        usleep_range(1000, 2000);
    }
    return 0;
}


static int buffer_status_proc_show(struct seq_file *m, void *v) {
    unsigned long flags;
    
    spin_lock_irqsave(&buffer.lock, flags);
    
    int avail = CIRC_CNT(buffer.circ.head, buffer.circ.tail, BUFFER_SIZE);
    int space = CIRC_SPACE(buffer.circ.head, buffer.circ.tail, BUFFER_SIZE);
    
    seq_printf(m, "Sensor Buffer Status\n");

    seq_printf(m, "Buffer Size: %d bytes\n", BUFFER_SIZE);
    seq_printf(m, "Available: %d bytes\n", avail);
    seq_printf(m, "Free Space: %d bytes\n", space);
    seq_printf(m, "Overflow Count: %d\n", buffer.overflow_count);
    seq_printf(m, "Head: %d, Tail: %d\n", buffer.circ.head, buffer.circ.tail);
    
    spin_unlock_irqrestore(&buffer.lock, flags);
    
    return 0;
}

static int buffer_status_proc_open(struct inode *inode, struct file *file) {
    return single_open(file, buffer_status_proc_show, NULL);
}

static const struct proc_ops buffer_status_proc_fops = {
    .proc_open = buffer_status_proc_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init sensor_buffer_init(void) {
    int i;
    int sensor_ids[NUM_SENSORS];
    int proc_ids[NUM_PROCESSORS];
    
    printk(KERN_INFO "Sensor Buffer Module Loading\n");
    
    buffer.circ.head = 0;
    buffer.circ.tail = 0;
    buffer.overflow_count = 0;
    spin_lock_init(&buffer.lock);
    memset(buffer.data, 0, BUFFER_SIZE);
    
    proc_create("sensor_buffer", 0444, NULL, &buffer_status_proc_fops);
    
    for (i = 0; i < NUM_SENSORS; i++) {
        sensor_ids[i] = i;
        sensor_threads[i] = kthread_run(sensor_thread_fn,
                                       &sensor_ids[i],
                                       "sensor%d", i);
        if (IS_ERR(sensor_threads[i])) {
            printk(KERN_ERR "Failed to create sensor thread %d: %ld\n", 
                   i, PTR_ERR(sensor_threads[i]));
            sensor_threads[i] = NULL;
        }
    }
    
    for (i = 0; i < NUM_PROCESSORS; i++) {
        proc_ids[i] = i;
        processor_threads[i] = kthread_run(processor_thread_fn,
                                          &proc_ids[i],
                                          "processor%d", i);
        if (IS_ERR(processor_threads[i])) {
            printk(KERN_ERR "Failed to create processor thread %d: %ld\n", 
                   i, PTR_ERR(processor_threads[i]));
            processor_threads[i] = NULL;
        }
    }
    
    printk(KERN_INFO "Module loaded. Check /proc/sensor_buffer\n");
    return 0;
}

static void __exit sensor_buffer_exit(void) {
    int i;
    
    printk(KERN_INFO "Sensor Buffer Module Unloading\n");
    
    stop_threads = true;
    
    for (i = 0; i < NUM_SENSORS; i++) {
        if (sensor_threads[i] && !IS_ERR(sensor_threads[i])) {
            kthread_stop(sensor_threads[i]);
        }
    }
    
    for (i = 0; i < NUM_PROCESSORS; i++) {
        if (processor_threads[i] && !IS_ERR(processor_threads[i])) {
            kthread_stop(processor_threads[i]);
        }
    }
    
    remove_proc_entry("sensor_buffer", NULL);
    
    printk(KERN_INFO "Final overflow count: %d\n", buffer.overflow_count);
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(sensor_buffer_init);
module_exit(sensor_buffer_exit);
