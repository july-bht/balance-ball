#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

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



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x92997ed8, "_printk" },
	{ 0xa65c6def, "alt_cb_patch_nops" },
	{ 0xe2964344, "__wake_up" },
	{ 0xad61169b, "gpiod_put" },
	{ 0x70d8adcb, "gpiod_get_index" },
	{ 0xbb260be5, "_dev_err" },
	{ 0x98d49a97, "gpiod_to_irq" },
	{ 0xc1514a3b, "free_irq" },
	{ 0xdbd4b560, "platform_driver_unregister" },
	{ 0x2faa3928, "device_destroy" },
	{ 0x09474a06, "class_destroy" },
	{ 0x6d86443f, "cdev_del" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x47c11e94, "cdev_init" },
	{ 0xee983164, "cdev_add" },
	{ 0xc1c92698, "class_create" },
	{ 0x8b433dbd, "device_create" },
	{ 0xdee352ff, "__platform_driver_register" },
	{ 0x92d5838e, "request_threaded_irq" },
	{ 0x77613bf4, "gpiod_get_value" },
	{ 0x656e4a6e, "snprintf" },
	{ 0x6cbbfc54, "__arch_copy_to_user" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0x01000e51, "schedule" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0x92540fbf, "finish_wait" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xdcb764ad, "memset" },
	{ 0x8c8569cb, "kstrtoint" },
	{ 0x12a4e128, "__arch_copy_from_user" },
	{ 0x1983ecbd, "gpiod_set_value" },
	{ 0x91d66ee9, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "FE7CB9AC48676C4DAE5C7A8");
