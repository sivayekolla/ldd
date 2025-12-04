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
	{ 0xfe990052, "gpio_free" },
	{ 0x122c3a7e, "_printk" },
	{ 0x656e4a6e, "snprintf" },
	{ 0x46b0be46, "single_open" },
	{ 0xc00e2b80, "seq_printf" },
	{ 0xc5b6f236, "queue_work_on" },
	{ 0x4a77885d, "platform_driver_unregister" },
	{ 0x9b511f39, "gpio_to_desc" },
	{ 0x859104e7, "gpiod_get_raw_value" },
	{ 0x47229b5c, "gpio_request" },
	{ 0x825c5e7a, "gpiod_direction_input" },
	{ 0xbbac351e, "gpiod_to_irq" },
	{ 0x92d5838e, "request_threaded_irq" },
	{ 0x49cd25ed, "alloc_workqueue" },
	{ 0x13f8a8ff, "device_create_file" },
	{ 0x2dbde678, "proc_create" },
	{ 0xfe15742c, "_dev_err" },
	{ 0xc1d9b323, "seq_read" },
	{ 0x7369f212, "seq_lseek" },
	{ 0x8e66928c, "single_release" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x23509fba, "__platform_driver_register" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x1244c16c, "device_remove_file" },
	{ 0x63cd0125, "remove_proc_entry" },
	{ 0x8c03d20c, "destroy_workqueue" },
	{ 0xc1514a3b, "free_irq" },
	{ 0xe2fd41e5, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Cmy_gpio_driver");
MODULE_ALIAS("of:N*T*Cmy_gpio_driverC*");

MODULE_INFO(srcversion, "17A461F51B9EF8BFD816A12");
