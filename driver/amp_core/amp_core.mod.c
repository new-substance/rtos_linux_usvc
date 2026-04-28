#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__attribute__((section(".gnu.linkonce.this_module"))) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

static const struct modversion_info ____versions[]
__used
__attribute__((section("__versions"))) = {
	{ 0xe4c8a40b, __VMLINUX_SYMBOL_STR(module_layout) },
	{ 0x3ce4ca6f, __VMLINUX_SYMBOL_STR(disable_irq) },
	{ 0x3ebbc33a, __VMLINUX_SYMBOL_STR(cdev_del) },
	{ 0xcbc3f1f, __VMLINUX_SYMBOL_STR(kmalloc_caches) },
	{ 0x46b36462, __VMLINUX_SYMBOL_STR(cdev_init) },
	{ 0x9010ba2e, __VMLINUX_SYMBOL_STR(debugfs_create_dir) },
	{ 0x7d8699b, __VMLINUX_SYMBOL_STR(of_find_node_opts_by_path) },
	{ 0xbe81f4ce, __VMLINUX_SYMBOL_STR(single_open) },
	{ 0x64fd947a, __VMLINUX_SYMBOL_STR(napi_disable) },
	{ 0xf9d47b04, __VMLINUX_SYMBOL_STR(irq_of_parse_and_map) },
	{ 0x4f24a1fd, __VMLINUX_SYMBOL_STR(napi_schedule_prep) },
	{ 0xf78051dd, __VMLINUX_SYMBOL_STR(single_release) },
	{ 0xe1ee0605, __VMLINUX_SYMBOL_STR(seq_printf) },
	{ 0xbbd98e5, __VMLINUX_SYMBOL_STR(device_destroy) },
	{ 0x28cc25db, __VMLINUX_SYMBOL_STR(arm_copy_from_user) },
	{ 0x7485e15e, __VMLINUX_SYMBOL_STR(unregister_chrdev_region) },
	{ 0xd248a3bd, __VMLINUX_SYMBOL_STR(debugfs_create_file) },
	{ 0x81070486, __VMLINUX_SYMBOL_STR(debugfs_remove_recursive) },
	{ 0xcb68e29a, __VMLINUX_SYMBOL_STR(seq_read) },
	{ 0xf473d916, __VMLINUX_SYMBOL_STR(netif_napi_del) },
	{ 0xf4fa543b, __VMLINUX_SYMBOL_STR(arm_copy_to_user) },
	{ 0xfef78de4, __VMLINUX_SYMBOL_STR(__netdev_alloc_skb) },
	{ 0xfa2a45e, __VMLINUX_SYMBOL_STR(__memzero) },
	{ 0x27e1a049, __VMLINUX_SYMBOL_STR(printk) },
	{ 0x79c5a9f0, __VMLINUX_SYMBOL_STR(ioremap) },
	{ 0x88394d31, __VMLINUX_SYMBOL_STR(free_netdev) },
	{ 0xa1488114, __VMLINUX_SYMBOL_STR(register_netdev) },
	{ 0x362fd31a, __VMLINUX_SYMBOL_STR(netif_receive_skb) },
	{ 0x89254b2d, __VMLINUX_SYMBOL_STR(seq_putc) },
	{ 0x9e9fdd9d, __VMLINUX_SYMBOL_STR(memunmap) },
	{ 0xb2847cfe, __VMLINUX_SYMBOL_STR(device_create) },
	{ 0x11cd3b9f, __VMLINUX_SYMBOL_STR(netif_napi_add) },
	{ 0xd6b8e852, __VMLINUX_SYMBOL_STR(request_threaded_irq) },
	{ 0x4cbc763c, __VMLINUX_SYMBOL_STR(cdev_add) },
	{ 0xaf26042f, __VMLINUX_SYMBOL_STR(kmem_cache_alloc) },
	{ 0x2ef02d0b, __VMLINUX_SYMBOL_STR(__napi_schedule) },
	{ 0x15f1e993, __VMLINUX_SYMBOL_STR(napi_complete_done) },
	{ 0xfe0551e2, __VMLINUX_SYMBOL_STR(eth_type_trans) },
	{ 0xaeecf166, __VMLINUX_SYMBOL_STR(of_find_compatible_node) },
	{ 0xc65537d0, __VMLINUX_SYMBOL_STR(memremap) },
	{ 0x822137e2, __VMLINUX_SYMBOL_STR(arm_heavy_mb) },
	{ 0xd2f7ff6e, __VMLINUX_SYMBOL_STR(seq_lseek) },
	{ 0x37a0cba, __VMLINUX_SYMBOL_STR(kfree) },
	{ 0xa46f2f1b, __VMLINUX_SYMBOL_STR(kstrtouint) },
	{ 0x9d669763, __VMLINUX_SYMBOL_STR(memcpy) },
	{ 0xedc03953, __VMLINUX_SYMBOL_STR(iounmap) },
	{ 0x8b972ecd, __VMLINUX_SYMBOL_STR(class_destroy) },
	{ 0x2c7db649, __VMLINUX_SYMBOL_STR(irq_dispose_mapping) },
	{ 0x1f2d6b0b, __VMLINUX_SYMBOL_STR(unregister_netdev) },
	{ 0xefd6cf06, __VMLINUX_SYMBOL_STR(__aeabi_unwind_cpp_pr0) },
	{ 0x676bbc0f, __VMLINUX_SYMBOL_STR(_set_bit) },
	{ 0xdeec0ec9, __VMLINUX_SYMBOL_STR(of_address_to_resource) },
	{ 0xb6bf5a3b, __VMLINUX_SYMBOL_STR(consume_skb) },
	{ 0x49ebacbd, __VMLINUX_SYMBOL_STR(_clear_bit) },
	{ 0x547b4e76, __VMLINUX_SYMBOL_STR(skb_put) },
	{ 0x14951274, __VMLINUX_SYMBOL_STR(of_node_put) },
	{ 0x8044ba6a, __VMLINUX_SYMBOL_STR(__class_create) },
	{ 0x29537c9e, __VMLINUX_SYMBOL_STR(alloc_chrdev_region) },
	{ 0xc1514a3b, __VMLINUX_SYMBOL_STR(free_irq) },
	{ 0xf3d84f5a, __VMLINUX_SYMBOL_STR(alloc_etherdev_mqs) },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";

