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
	{ 0xeb127095, __VMLINUX_SYMBOL_STR(platform_driver_unregister) },
	{ 0xd9ff87c, __VMLINUX_SYMBOL_STR(__platform_driver_register) },
	{ 0x4fc5ea79, __VMLINUX_SYMBOL_STR(_dev_info) },
	{ 0x7bb78a31, __VMLINUX_SYMBOL_STR(wiphy_rfkill_start_polling) },
	{ 0x6f1d448d, __VMLINUX_SYMBOL_STR(ieee80211_register_hw) },
	{ 0x79aa04a2, __VMLINUX_SYMBOL_STR(get_random_bytes) },
	{ 0x7237603b, __VMLINUX_SYMBOL_STR(ieee80211_alloc_hw_nm) },
	{ 0xf7802486, __VMLINUX_SYMBOL_STR(__aeabi_uidivmod) },
	{ 0x4cbc763c, __VMLINUX_SYMBOL_STR(cdev_add) },
	{ 0x46b36462, __VMLINUX_SYMBOL_STR(cdev_init) },
	{ 0xb2847cfe, __VMLINUX_SYMBOL_STR(device_create) },
	{ 0x8044ba6a, __VMLINUX_SYMBOL_STR(__class_create) },
	{ 0x29537c9e, __VMLINUX_SYMBOL_STR(alloc_chrdev_region) },
	{ 0xf1969a8e, __VMLINUX_SYMBOL_STR(__usecs_to_jiffies) },
	{ 0x44f543ed, __VMLINUX_SYMBOL_STR(ieee80211_beacon_get_tim) },
	{ 0x9fc85412, __VMLINUX_SYMBOL_STR(ieee80211_queue_stopped) },
	{ 0xd50dd3a2, __VMLINUX_SYMBOL_STR(ieee80211_tx_status_irqsafe) },
	{ 0xf61424fd, __VMLINUX_SYMBOL_STR(ieee80211_ctstoself_duration) },
	{ 0xd0b90a7e, __VMLINUX_SYMBOL_STR(skb_push) },
	{ 0x3b05de4, __VMLINUX_SYMBOL_STR(skb_set_owner_w) },
	{ 0xd6c73491, __VMLINUX_SYMBOL_STR(skb_realloc_headroom) },
	{ 0xeb029d78, __VMLINUX_SYMBOL_STR(ieee80211_free_txskb) },
	{ 0x58d2273e, __VMLINUX_SYMBOL_STR(queue_delayed_work_on) },
	{ 0x4461a8f6, __VMLINUX_SYMBOL_STR(ieee80211_wake_queue) },
	{ 0x2d3385d3, __VMLINUX_SYMBOL_STR(system_wq) },
	{ 0xb2d48a2e, __VMLINUX_SYMBOL_STR(queue_work_on) },
	{ 0x2a58e5b3, __VMLINUX_SYMBOL_STR(ieee80211_rx_irqsafe) },
	{ 0x88a527ca, __VMLINUX_SYMBOL_STR(skb_trim) },
	{ 0x72e5a1f9, __VMLINUX_SYMBOL_STR(skb_pull) },
	{ 0x7518c5ff, __VMLINUX_SYMBOL_STR(__dev_kfree_skb_any) },
	{ 0x65f980e, __VMLINUX_SYMBOL_STR(amp_ipc_rx_copyout) },
	{ 0x547b4e76, __VMLINUX_SYMBOL_STR(skb_put) },
	{ 0xfef78de4, __VMLINUX_SYMBOL_STR(__netdev_alloc_skb) },
	{ 0x8f582d0d, __VMLINUX_SYMBOL_STR(amp_ipc_rx_release) },
	{ 0x38d3b255, __VMLINUX_SYMBOL_STR(amp_ipc_rx_get_len) },
	{ 0xf87f92e9, __VMLINUX_SYMBOL_STR(amp_ipc_rx_dequeue) },
	{ 0xea088759, __VMLINUX_SYMBOL_STR(amp_ipc_is_ready) },
	{ 0x6b06fdce, __VMLINUX_SYMBOL_STR(delayed_work_timer_fn) },
	{ 0x5ee52022, __VMLINUX_SYMBOL_STR(init_timer_key) },
	{ 0x27e1a049, __VMLINUX_SYMBOL_STR(printk) },
	{ 0x2aa973fe, __VMLINUX_SYMBOL_STR(ieee80211_free_hw) },
	{ 0x4b911a2, __VMLINUX_SYMBOL_STR(ieee80211_unregister_hw) },
	{ 0x964b1585, __VMLINUX_SYMBOL_STR(wiphy_rfkill_stop_polling) },
	{ 0x7485e15e, __VMLINUX_SYMBOL_STR(unregister_chrdev_region) },
	{ 0x8b972ecd, __VMLINUX_SYMBOL_STR(class_destroy) },
	{ 0xbbd98e5, __VMLINUX_SYMBOL_STR(device_destroy) },
	{ 0x3ebbc33a, __VMLINUX_SYMBOL_STR(cdev_del) },
	{ 0x336b05d, __VMLINUX_SYMBOL_STR(amp_ipc_register_rx_notify) },
	{ 0x51d559d1, __VMLINUX_SYMBOL_STR(_raw_spin_unlock_irqrestore) },
	{ 0x598542b2, __VMLINUX_SYMBOL_STR(_raw_spin_lock_irqsave) },
	{ 0xfd792e2a, __VMLINUX_SYMBOL_STR(cancel_delayed_work_sync) },
	{ 0xd20694d5, __VMLINUX_SYMBOL_STR(wiphy_rfkill_set_hw_state) },
	{ 0x28cc25db, __VMLINUX_SYMBOL_STR(arm_copy_from_user) },
	{ 0xfa2a45e, __VMLINUX_SYMBOL_STR(__memzero) },
	{ 0xefd6cf06, __VMLINUX_SYMBOL_STR(__aeabi_unwind_cpp_pr0) },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=amp_core";

MODULE_ALIAS("of:N*T*Cxlnx,sdr-bh-1.0");
MODULE_ALIAS("of:N*T*Cxlnx,sdr-bh-1.0C*");
