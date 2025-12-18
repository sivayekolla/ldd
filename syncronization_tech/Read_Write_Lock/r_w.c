
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/rwlock.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/list.h>

MODULE_LICENSE("GPL");

#define NUM_READERS 5
#define NUM_WRITERS 2
#define MAX_CONFIG_ENTRIES 10

struct config_entry {
    char key[32];
    char value[64];
    struct list_head list;
};

struct config_db {
    struct list_head entries;
    rwlock_t lock;
    int version;
};

struct config_db db;
struct task_struct *reader_threads[NUM_READERS];
struct task_struct *writer_threads[NUM_WRITERS];
bool stop_threads = false;

static void init_default_config(void) {
    int i;
    struct config_entry *entry;
    
    for (i = 0; i < 5; i++) {
        entry = kmalloc(sizeof(*entry), GFP_KERNEL);
        if (!entry) continue;
        
        snprintf(entry->key, sizeof(entry->key), "setting%d", i);
        snprintf(entry->value, sizeof(entry->value), "value%d", i * 10);
        list_add_tail(&entry->list, &db.entries);
    }
}

static int reader_thread_fn(void *data) {
    int reader_id = *(int *)data;
    struct config_entry *entry;
    int count;
    
    while (!kthread_should_stop() && !stop_threads) {
        count = 0;
        
        read_lock(&db.lock);
        
        printk(KERN_INFO "Reader %d reading config (v%d)...\n",
               reader_id, db.version);
        
        list_for_each_entry(entry, &db.entries, list) {
            count++;
            if (count <= 2) {
                printk(KERN_INFO "  %s = %s\n", entry->key, entry->value);
            }
        }
        
        read_unlock(&db.lock);
        
        printk(KERN_INFO "Reader %d: Read %d entries\n", reader_id, count);
        msleep(1000 + (reader_id * 200));
        
        if (reader_id == 0 && (jiffies % 100 == 0)) {
            printk(KERN_INFO "Reader 0: Database version %d\n", db.version);
        }
    }
    
    return 0;
}

static int writer_thread_fn(void *data) {
    int writer_id = *(int *)data;
    struct config_entry *entry, *temp;
    int write_count = 0;
    
    while (!kthread_should_stop() && !stop_threads) {
        write_lock(&db.lock);
        
        db.version++;
        write_count++;
        
        printk(KERN_INFO "Writer %d updating config to v%d...\n",
               writer_id, db.version);
        
        // Update existing entries
        list_for_each_entry(entry, &db.entries, list) {
            snprintf(entry->value, sizeof(entry->value), 
                    "v%d_w%d_%lu", db.version, writer_id, jiffies);
        }
        
        // Add new entry if under limit
        if (write_count % 3 == 0) {
            entry = kmalloc(sizeof(*entry), GFP_KERNEL);
            if (entry) {
                snprintf(entry->key, sizeof(entry->key), 
                        "new_setting_%d", write_count);
                snprintf(entry->value, sizeof(entry->value),
                        "writer%d_val", writer_id);
                list_add_tail(&entry->list, &db.entries);
                printk(KERN_INFO "Writer %d added new entry: %s\n",
                       writer_id, entry->key);
            }
        }
        

        if (write_count % 5 == 0 && !list_empty(&db.entries)) {
            entry = list_first_entry(&db.entries, struct config_entry, list);
            printk(KERN_INFO "Writer %d removing entry: %s\n",
                   writer_id, entry->key);
            list_del(&entry->list);
            kfree(entry);
        }
        
        write_unlock(&db.lock);
        
        printk(KERN_INFO "Writer %d: Update complete (v%d)\n",
               writer_id, db.version);
        
        msleep(2000 + (writer_id * 500)); // Writers update less frequently
    }
    
    return 0;
}

static int __init config_db_init(void) {
    int i;
    int reader_ids[NUM_READERS];
    int writer_ids[NUM_WRITERS];
    
    printk(KERN_INFO "Configuration Database Module Loading\n");
    
    INIT_LIST_HEAD(&db.entries);
    rwlock_init(&db.lock);
    db.version = 1;
    
    init_default_config();
    printk(KERN_INFO "Initialized with %d default entries\n", 5);
    
    for (i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i;
        reader_threads[i] = kthread_run(reader_thread_fn,
                                       &reader_ids[i],
                                       "reader%d", i);
        if (IS_ERR(reader_threads[i])) {
            printk(KERN_ERR "Failed to create reader thread %d: %ld\n",
                   i, PTR_ERR(reader_threads[i]));
            reader_threads[i] = NULL;
        } else {
            printk(KERN_INFO "Reader thread %d started\n", i);
        }
        msleep(100); 
    }
    
    for (i = 0; i < NUM_WRITERS; i++) {
        writer_ids[i] = i;
        writer_threads[i] = kthread_run(writer_thread_fn,
                                       &writer_ids[i],
                                       "writer%d", i);
        if (IS_ERR(writer_threads[i])) {
            printk(KERN_ERR "Failed to create writer thread %d: %ld\n",
                   i, PTR_ERR(writer_threads[i]));
            writer_threads[i] = NULL;
        } else {
            printk(KERN_INFO "Writer thread %d started\n", i);
        }
        msleep(200);
    }
    
    printk(KERN_INFO "Module loaded with %d readers and %d writers\n",
           NUM_READERS, NUM_WRITERS);
    
    return 0;
}

static void __exit config_db_exit(void) {
    int i;
    struct config_entry *entry, *temp;
    
    printk(KERN_INFO "Configuration Database Module Unloading\n");
    
    stop_threads = true;
    
    for (i = 0; i < NUM_READERS; i++) {
        if (reader_threads[i] && !IS_ERR(reader_threads[i])) {
            kthread_stop(reader_threads[i]);
            printk(KERN_INFO "Reader thread %d stopped\n", i);
        }
    }
    
    for (i = 0; i < NUM_WRITERS; i++) {
        if (writer_threads[i] && !IS_ERR(writer_threads[i])) {
            kthread_stop(writer_threads[i]);
            printk(KERN_INFO "Writer thread %d stopped\n", i);
        }
    }
    

    list_for_each_entry_safe(entry, temp, &db.entries, list) {
        list_del(&entry->list);
        kfree(entry);
    }
    
    printk(KERN_INFO "Final database version: %d\n", db.version);
    printk(KERN_INFO "Module unloaded\n");
}

module_init(config_db_init);
module_exit(config_db_exit);
