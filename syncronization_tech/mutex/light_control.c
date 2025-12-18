
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/mutex.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/sysfs.h>

MODULE_LICENSE("GPL");

#define NUM_LIGHTS 3
#define NUM_USERS 2

struct light_device {
    int id;
    int state; 
    int brightness;
    struct mutex lock;
    char name[20];
};

struct light_device lights[NUM_LIGHTS];
struct task_struct *user_threads[NUM_USERS];
bool stop_threads = false;


static int light_sysfs_ids[NUM_LIGHTS];


static int user_control_thread(void *data) {
    int user_id = *(int *)data;
    int i = 0;
    
    while (!kthread_should_stop() && !stop_threads) {
        int light_id = i % NUM_LIGHTS;
        
        mutex_lock(&lights[light_id].lock);
        

        if (lights[light_id].state) {
            lights[light_id].state = 0;
            lights[light_id].brightness = 0;
            printk(KERN_INFO "User %d turned OFF Light %s\n", 
                   user_id, lights[light_id].name);
        } else {
            lights[light_id].state = 1;
            lights[light_id].brightness = 100;
            printk(KERN_INFO "User %d turned ON Light %s\n", 
                   user_id, lights[light_id].name);
        }
        
        mutex_unlock(&lights[light_id].lock);
        
        msleep(1000); 
        i++;
    }
    return 0;
}


static ssize_t light_state_show(struct kobject *kobj, 
                               struct kobj_attribute *attr, 
                               char *buf) {
    int light_id = (int)attr->attr.name[5] - '0'; 
    
    if (light_id >= 0 && light_id < NUM_LIGHTS) {
        mutex_lock(&lights[light_id].lock);
        int state = lights[light_id].state;
        mutex_unlock(&lights[light_id].lock);
        
        return sprintf(buf, "%d\n", state);
    }
    return -EINVAL;
}


static ssize_t light_state_store(struct kobject *kobj,
                                struct kobj_attribute *attr,
                                const char *buf, size_t count) {
    int light_id = (int)attr->attr.name[5] - '0';
    int value;
    
    if (kstrtoint(buf, 10, &value) == 0) {
        if (light_id >= 0 && light_id < NUM_LIGHTS) {
            mutex_lock(&lights[light_id].lock);
            lights[light_id].state = (value != 0) ? 1 : 0;
            mutex_unlock(&lights[light_id].lock);
            
            printk(KERN_INFO "Light %s set to %d via sysfs\n",
                   lights[light_id].name, value);
            return count;
        }
    }
    return -EINVAL;
}


static struct kobject *light_kobj;
static struct kobj_attribute light_attrs[NUM_LIGHTS];
static const char *light_names[NUM_LIGHTS] = {
    "light0", "light1", "light2"
};

static int __init light_control_init(void) {
    int i;
    int user_ids[NUM_USERS];
    int ret;
    
    printk(KERN_INFO "Smart Light Control Module Loading\n");
    

    for (i = 0; i < NUM_LIGHTS; i++) {
        lights[i].id = i;
        lights[i].state = 0;
        lights[i].brightness = 0;
        mutex_init(&lights[i].lock);
        snprintf(lights[i].name, 20, "Light-%d", i);
    }
    

    light_kobj = kobject_create_and_add("lights", kernel_kobj);
    if (!light_kobj) {
        printk(KERN_ERR "Failed to create sysfs kobject\n");
        return -ENOMEM;
    }
    
    for (i = 0; i < NUM_LIGHTS; i++) {

        light_sysfs_ids[i] = i;
        
        sysfs_attr_init(&light_attrs[i].attr);
        light_attrs[i].attr.name = light_names[i];
        light_attrs[i].attr.mode = 0644;
        light_attrs[i].show = light_state_show;
        light_attrs[i].store = light_state_store;
        
        ret = sysfs_create_file(light_kobj, &light_attrs[i].attr);
        if (ret) {
            printk(KERN_ERR "Failed to create sysfs file for light %d: %d\n", i, ret);

            for (int j = 0; j < i; j++) {
                sysfs_remove_file(light_kobj, &light_attrs[j].attr);
            }
            kobject_put(light_kobj);
            return ret;
        }
    }
    

    for (i = 0; i < NUM_USERS; i++) {
        user_ids[i] = i;
        user_threads[i] = kthread_run(user_control_thread, 
                                      &user_ids[i], 
                                      "light_user%d", i);
        if (IS_ERR(user_threads[i])) {
            printk(KERN_ERR "Failed to create thread %d: %ld\n", i, PTR_ERR(user_threads[i]));
            user_threads[i] = NULL;
        }
    }
    
    printk(KERN_INFO "Module loaded. Control via /sys/kernel/lights/\n");
    return 0;
}

static void __exit light_control_exit(void) {
    int i;
    
    printk(KERN_INFO "Smart Light Control Module Unloading\n");
    
    stop_threads = true;
    

    for (i = 0; i < NUM_USERS; i++) {
        if (user_threads[i]) {
            kthread_stop(user_threads[i]);
        }
    }
    

    for (i = 0; i < NUM_LIGHTS; i++) {
        sysfs_remove_file(light_kobj, &light_attrs[i].attr);
        mutex_destroy(&lights[i].lock);
    }
    
    kobject_put(light_kobj);
    printk(KERN_INFO "Module unloaded\n");
}

module_init(light_control_init);
module_exit(light_control_exit);
