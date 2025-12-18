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
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x87a21cb3, "__ubsan_handle_out_of_bounds" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x46b0be46, "single_open" },
	{ 0x76b8104b, "seq_puts" },
	{ 0xfe8c61f0, "_raw_read_lock" },
	{ 0xc00e2b80, "seq_printf" },
	{ 0xdd4d55b6, "_raw_read_unlock" },
	{ 0xe9ffc063, "down_trylock" },
	{ 0xcf2a6966, "up" },
	{ 0x2ef1b23, "kthread_stop" },
	{ 0x63cd0125, "remove_proc_entry" },
	{ 0xe68efe41, "_raw_write_lock" },
	{ 0x37a0cba, "kfree" },
	{ 0x40235c98, "_raw_write_unlock" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0xf9a482f9, "msleep" },
	{ 0x54b1fac6, "__ubsan_handle_load_invalid_value" },
	{ 0x4c03a563, "random_kmalloc_seed" },
	{ 0x8da0819, "kmalloc_caches" },
	{ 0xd0c3484c, "kmalloc_trace" },
	{ 0x6bd0e573, "down_interruptible" },
	{ 0xc1d9b323, "seq_read" },
	{ 0x7369f212, "seq_lseek" },
	{ 0x8e66928c, "single_release" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x122c3a7e, "_printk" },
	{ 0x656e4a6e, "snprintf" },
	{ 0x2dbde678, "proc_create" },
	{ 0x1f337bd7, "kthread_create_on_node" },
	{ 0xf87c611c, "wake_up_process" },
	{ 0xe2fd41e5, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "1D2CDBA425FE4A112A557F6");
