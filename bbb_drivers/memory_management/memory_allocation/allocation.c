#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>     
#include <linux/vmalloc.h>
#include <linux/string.h>
#include <linux/list.h>      

MODULE_LICENSE("GPL");

#define MAX_OBJECTS 10
#define INIT_SIZE 64
#define GROW_SIZE 128
#define MAX_SIZE 256


struct my_data {
    int id;
    char name[32];
    unsigned long timestamp;
    struct list_head list;
};


static struct kmem_cache *my_cache = NULL;


static void demo_basic_allocation(void)
{
    void *ptr1, *ptr2, *ptr3;
    

    

    ptr1 = kmalloc(INIT_SIZE, GFP_KERNEL);
    if (!ptr1) {
        pr_err("kmalloc 1 failed\n");
        return;
    }
    pr_info("1. kmalloc(%d) = %p\n", INIT_SIZE, ptr1);
    memset(ptr1, 0xAA, INIT_SIZE);
    

    ptr2 = kzalloc(INIT_SIZE, GFP_KERNEL);
    if (!ptr2) {
        pr_err("kzalloc failed\n");
        kfree(ptr1);
        return;
    }
    pr_info("2. kzalloc(%d) = %p (zeroed)\n", INIT_SIZE, ptr2);
    

    ptr3 = kmalloc(32, GFP_ATOMIC);
    if (!ptr3) {
        pr_err("GFP_ATOMIC kmalloc failed\n");
    } else {
        pr_info("3. GFP_ATOMIC kmalloc(32) = %p\n", ptr3);
        kfree(ptr3);
    }
    

    kfree(ptr1);
    kfree(ptr2);
}


static void demo_krealloc(void)
{
    void *ptr, *new_ptr;
    int *int_ptr;
    

    

    ptr = kmalloc(INIT_SIZE, GFP_KERNEL);
    if (!ptr) {
        pr_err("Initial kmalloc failed\n");
        return;
    }
    

    strcpy((char *)ptr, "Initial data");
    pr_info("1. Initial: %p, data: '%s'\n", ptr, (char *)ptr);
    

    new_ptr = krealloc(ptr, GROW_SIZE, GFP_KERNEL);
    if (!new_ptr) {
        pr_err("krealloc failed\n");
        kfree(ptr);
        return;
    }
    
    pr_info("2. After krealloc(%d): %p\n", GROW_SIZE, new_ptr);
    pr_info("   Data preserved: '%s'\n", (char *)new_ptr);
    

    strcat((char *)new_ptr, " + more data");
    pr_info("3. After append: '%s'\n", (char *)new_ptr);
    

    ptr = krealloc(new_ptr, 32, GFP_KERNEL);
    if (!ptr) {
        pr_err("krealloc shrink failed\n");
        kfree(new_ptr);
        return;
    }
    
    pr_info("4. After shrink krealloc(32): %p\n", ptr);
    pr_info("   Data truncated: '%.*s'\n", 31, (char *)ptr);
    

    int_ptr = kmalloc(5 * sizeof(int), GFP_KERNEL);
    if (int_ptr) {
        for (int i = 0; i < 5; i++)
            int_ptr[i] = i * 10;
        
        pr_info("5. Int array: [%d, %d, %d, %d, %d]\n", 
                int_ptr[0], int_ptr[1], int_ptr[2], int_ptr[3], int_ptr[4]);
        

        int_ptr = krealloc(int_ptr, 10 * sizeof(int), GFP_KERNEL);
        if (int_ptr) {
            for (int i = 5; i < 10; i++)
                int_ptr[i] = i * 10;
            

            pr_info("6. After krealloc: [%d, ..., %d]\n", int_ptr[0], int_ptr[9]);
            kfree(int_ptr);
        }
    }
    
    kfree(ptr);
}


static void demo_slab_cache(void)
{
    struct my_data *objects[MAX_OBJECTS];
    int i;
    

    

    my_cache = kmem_cache_create("my_data_cache", 
                                  sizeof(struct my_data),
                                  0, 
                                  SLAB_HWCACHE_ALIGN | SLAB_POISON,
                                  NULL); 
    
    if (!my_cache) {
        pr_err("Failed to create slab cache\n");
        return;
    }

    pr_info("   Object size: %zu bytes\n", sizeof(struct my_data));
    

    for (i = 0; i < MAX_OBJECTS; i++) {
        objects[i] = kmem_cache_alloc(my_cache, GFP_KERNEL);
        if (!objects[i]) {
            pr_err("Failed to allocate object %d\n", i);
            break;
        }
        

        objects[i]->id = i;
        snprintf(objects[i]->name, sizeof(objects[i]->name), "Object-%d", i);
        objects[i]->timestamp = jiffies;
        
        pr_info("2.%d Allocated: id=%d, name=%s\n", 
                i, objects[i]->id, objects[i]->name);
    }
    


    if (objects[0]) {
        pr_info("   First object: %s (id: %d)\n", 
                objects[0]->name, objects[0]->id);
    }
    


    for (i = 0; i < MAX_OBJECTS/2; i++) {
        if (objects[i]) {
            kmem_cache_free(my_cache, objects[i]);
            pr_info("   Freed object %d\n", i);
            objects[i] = NULL;
        }
    }
    


    for (i = MAX_OBJECTS/2; i < MAX_OBJECTS; i++) {
        if (!objects[i]) {
            objects[i] = kmem_cache_alloc(my_cache, GFP_KERNEL);
            if (objects[i]) {
                objects[i]->id = i * 100;
                pr_info("   Reallocated: id=%d at %p\n", 
                        objects[i]->id, objects[i]);
            }
        }
    }
    


    for (i = 0; i < MAX_OBJECTS; i++) {
        if (objects[i]) {
            kmem_cache_free(my_cache, objects[i]);
        }
    }
}


static void demo_array_allocation(void)
{
    int *int_array;
    char **str_array;
    int i;
    

    

    int_array = kmalloc_array(100, sizeof(int), GFP_KERNEL);
    if (!int_array) {
        pr_err("kmalloc_array failed\n");
        return;
    }
    
    for (i = 0; i < 100; i++)
        int_array[i] = i * 2;
    
    pr_info("1. kmalloc_array(100, sizeof(int)) = %p\n", int_array);
    pr_info("   Sample: [%d, %d, %d]\n", int_array[0], int_array[1], int_array[99]);
    

    str_array = kcalloc(5, sizeof(char *), GFP_KERNEL);
    if (!str_array) {
        pr_err("kcalloc failed\n");
        kfree(int_array);
        return;
    }
    

    for (i = 0; i < 5; i++) {
        str_array[i] = kasprintf(GFP_KERNEL, "String-%d", i);
        if (!str_array[i]) {
            pr_err("kasprintf failed for %d\n", i);
        }
    }
    
    pr_info("2. kcalloc(5, sizeof(char*)) = %p\n", str_array);
    for (i = 0; i < 5; i++) {
        if (str_array[i])
            pr_info("   str_array[%d] = %s\n", i, str_array[i]);
    }
    

    for (i = 0; i < 5; i++) {
        if (str_array[i])
            kfree(str_array[i]);
    }
    kfree(str_array);
    kfree(int_array);
}


static void demo_vmalloc(void)
{
    void *kmem, *vmem;
    int *large_array;
    

    

    vmem = vmalloc(1024 * 1024);  // 1MB
    if (!vmem) {
        pr_err("vmalloc failed\n");
        return;
    }
    pr_info("1. vmalloc(1MB) = %p\n", vmem);
    

    memset(vmem, 0xCC, 1024);
    pr_info("   Write test successful\n");
    

    kmem = kmalloc(4096, GFP_KERNEL);  
    if (!kmem) {
        pr_err("kmalloc failed\n");
        vfree(vmem);
        return;
    }
    pr_info("2. kmalloc(4KB) = %p (physically contiguous)\n", kmem);
    

    large_array = kmalloc(128 * 1024, GFP_KERNEL);  
    if (large_array) {
        pr_info("3. kmalloc(128KB) succeeded = %p\n", large_array);
        kfree(large_array);
    } else {
        pr_info("3. kmalloc(128KB) failed (no large contiguous memory)\n");
        pr_info("   Use vmalloc() for large allocations\n");
    }
    
    // Cleanup
    kfree(kmem);
    vfree(vmem);
}


static void demo_error_handling(void)
{
    void *ptr1 = NULL, *ptr2 = NULL, *ptr3 = NULL;
    

    

    ptr1 = kmalloc(100, GFP_KERNEL);
    if (!ptr1) {
        pr_err("ptr1 allocation failed\n");
        goto error;
    }
    
    ptr2 = kmalloc(200, GFP_KERNEL);
    if (!ptr2) {
        pr_err("ptr2 allocation failed\n");
        goto error;
    }
    
    ptr3 = kmalloc(300, GFP_KERNEL);
    if (!ptr3) {
        pr_err("ptr3 allocation failed\n");
        goto error;
    }
    
    pr_info("All allocations successful:\n");
    pr_info("  ptr1: %p\n", ptr1);
    pr_info("  ptr2: %p\n", ptr2);
    pr_info("  ptr3: %p\n", ptr3);
    

    pr_info("Memory successfully allocated and used\n");
    

    kfree(ptr3);
    kfree(ptr2);
    kfree(ptr1);
    return;
    
error:

    if (ptr3) kfree(ptr3);
    if (ptr2) kfree(ptr2);
    if (ptr1) kfree(ptr1);
    pr_info("Cleaned up after error\n");
}


static void demo_memory_stats(void)
{

    

    

    void *ptr = kmalloc(256, GFP_KERNEL);
    if (ptr) {
        pr_info("   Allocated 256 bytes at %p\n", ptr);
        

        memset(ptr, 0x55, 256);

        
        kfree(ptr);
        pr_info("   Memory freed\n");
    }
  
}

static int __init slab_demo_init(void)
{
    
    
    demo_basic_allocation();
    demo_krealloc();
    demo_slab_cache();
    demo_array_allocation();
    demo_vmalloc();
    demo_error_handling();
    demo_memory_stats();
    
    
    return 0;
}

static void __exit slab_demo_exit(void)
{
    // Destroy custom slab cache if created
    if (my_cache) {
        kmem_cache_destroy(my_cache);
        pr_info("Destroyed custom slab cache\n");
    }
    
    pr_info("Slab Demo Module Unloaded\n");
}

module_init(slab_demo_init);
module_exit(slab_demo_exit);
