#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/elfnote-lto.h>
#include <linux/export-internal.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

#ifdef CONFIG_UNWINDER_ORC
#include <asm/orc_header.h>
ORC_HEADER;
#endif

BUILD_SALT;
BUILD_LTO_INFO;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x122c3a7e, "_printk" },
	{ 0x17de3d5, "nr_cpu_ids" },
	{ 0x9e683f75, "__cpu_possible_mask" },
	{ 0x53a1e8d9, "_find_next_bit" },
	{ 0x8bb6054c, "kernel_kobj" },
	{ 0x39977daa, "kobject_create_and_add" },
	{ 0x24783c2b, "sysfs_create_file_ns" },
	{ 0x1f337bd7, "kthread_create_on_node" },
	{ 0xf87c611c, "wake_up_process" },
	{ 0xc2673d19, "kobject_put" },
	{ 0x2ef1b23, "kthread_stop" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0x6228c21f, "smp_call_function_single" },
	{ 0x5a5a2271, "__cpu_online_mask" },
	{ 0xf9a482f9, "msleep" },
	{ 0x48d88a2c, "__SCT__preempt_schedule" },
	{ 0x54b1fac6, "__ubsan_handle_load_invalid_value" },
	{ 0x3c3ff9fd, "sprintf" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x44be8471, "pcpu_hot" },
	{ 0x15ba50a6, "jiffies" },
	{ 0xb19a5453, "__per_cpu_offset" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x87a21cb3, "__ubsan_handle_out_of_bounds" },
	{ 0xe2fd41e5, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "4A22CE05DE375A095E0E351");
