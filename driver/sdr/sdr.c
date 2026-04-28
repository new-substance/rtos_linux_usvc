#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/ktime.h>
#include <linux/random.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <asm/unaligned.h>
#include <net/mac80211.h>
#include <linux/ioctl.h>
#include <linux/device.h>
#include <linux/cdev.h>

#include "amp_ipc_export.h"

#define SDR_BH_NAME "sdr_bh"
#define SDR_MAX_VIF 4
#define SDR_NUM_TXQ 4
#define SDR_TXQ_RECOVER_MS 2
#define SDR_TXQ_BACKPRESSURE_THRESHOLD 16
#define SDR_RX_NOTIFY_BUDGET 64
#define SDR_LEGACY_PHY_HDR_LEN 16
/* Marker convention for later alignment steps:
 * - IOCTL_CTRL: statement/value is controlled by ioctl path in sdr_ori.
 * - HW_PLACEHOLDER: original statement touched HW register/API and is replaced by DO_NOTHING().
 */
#define DO_NOTHING() \
	do               \
	{                \
	} while (0)

#define LEN_CONFIG_REG 8
#define LEN_PHY_HEADER 16
#define LEN_PHY_CRC 4

#define MAX_PHY_TX_SN 2047
#define SDR_DEFAULT_MODULATE_MODE 3

#define IOCTL_CMD_READ 0
#define IOCTL_CMD_MCS 1
#define IOCTL_CMD_RANDTYPE 2
#define IOCTL_CMD_GAIN 3
#define IOCTL_CMD_ATTEN 4
#define IOCTL_CMD_PKTLEN 5
#define IOCTL_CMD_CENTERFREQ 6
#define IOCTL_CMD_STS_CORRALATION 8
#define IOCTL_CMD_STS_ENERGY 9
#define IOCTL_CMD_STS_LENGTH 10
#define IOCTL_CMD_RSSI_OFFSET 11
#define IOCTL_CMD_SET_IPADDR_FROM_TOP 14
#define IOCTL_CMD_FREQOFFSET 15
#define IOCTL_CMD_AM_SET 16
#define IOCTL_CMD_SEND_DATA_TEST 17
#define IOCTL_CMD_BEACON_WORK_VALID 18
#define IOCTL_CMD_READ_RX_TX_PKT_TEST 19
#define IOCTL_CMD_READ_SPI_REG 20
#define IOCTL_CMD_FPGA_NEED_WAIT_ACK 21
#define IOCTL_CMD_READ_RSSI 22
#define IOCTL_CMD_SET_MAX_RETRANS 23
#define IOCTL_CMD_MANUAL_SET_QUEUE 24
#define IOCTRL_CMD_SET_SIFS 25
#define IOCTRL_CMD_SET_WAVE_TYPE 27

static const u8 sdr_rate_map_legacy[16] = {
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	6,
	4,
	2,
	0,
	7,
	5,
	3,
	1,
};

static struct ieee80211_rate sdr_rates_2ghz[] = {
	{.bitrate = 10, .hw_value = 0, .flags = 0},
	{.bitrate = 20, .hw_value = 1, .flags = 0},
	{.bitrate = 55, .hw_value = 2, .flags = 0},
	{.bitrate = 110, .hw_value = 3, .flags = 0},
	{.bitrate = 60, .hw_value = 4, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 90, .hw_value = 5, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 120, .hw_value = 6, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 180, .hw_value = 7, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 240, .hw_value = 8, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 360, .hw_value = 9, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 480, .hw_value = 10, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 540, .hw_value = 11, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
};

static struct ieee80211_rate sdr_rates_5ghz[] = {
	{.bitrate = 10, .hw_value = 0, .flags = 0},
	{.bitrate = 20, .hw_value = 1, .flags = 0},
	{.bitrate = 55, .hw_value = 2, .flags = 0},
	{.bitrate = 110, .hw_value = 3, .flags = 0},
	{.bitrate = 60, .hw_value = 4, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 90, .hw_value = 5, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 120, .hw_value = 6, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 180, .hw_value = 7, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 240, .hw_value = 8, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 360, .hw_value = 9, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 480, .hw_value = 10, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
	{.bitrate = 540, .hw_value = 11, .flags = IEEE80211_RATE_MANDATORY_G | IEEE80211_RATE_ERP_G},
};

static const u8 wifi_rate_table_mapping[24] = {0, 0, 0, 0, 0, 0, 0, 0, 10, 8, 6, 4, 11, 9, 7, 5, 0, 1, 2, 3, 4, 5, 6, 7};
static const u8 wifi_mcs_table_11b_force_up[16] = {11, 11, 11, 11, 11, 15, 10, 14, 9, 13, 8, 12, 0, 0, 0, 0};
static const u8 wifi_mcs_table[9] = {0, 11, 15, 10, 14, 9, 13, 8, 12};
static const u8 wifi_mcs_table_ht40m[9] = {0, 0, 1, 2, 3, 4, 5, 6, 7};
static const u16 wifi_n_dbps_table[16] = {24, 24, 24, 24, 24, 36, 48, 72, 96, 144, 192, 216, 0, 0, 0, 0};

static const struct ieee80211_iface_limit sdr_if_limits[] = {
	{.max = 2048, .types = BIT(NL80211_IFTYPE_STATION)},
	{.max = 4,
	 .types =
#ifdef CONFIG_MAC80211_MESH
		 BIT(NL80211_IFTYPE_MESH_POINT) |
#endif
		 BIT(NL80211_IFTYPE_AP)},
};

static const struct ieee80211_iface_combination sdr_if_comb = {
	.limits = sdr_if_limits,
	.n_limits = ARRAY_SIZE(sdr_if_limits),
	.max_interfaces = 2048,
	.num_different_channels = 1,
	.radar_detect_widths = BIT(NL80211_CHAN_WIDTH_20_NOHT) |
						   BIT(NL80211_CHAN_WIDTH_20) |
						   BIT(NL80211_CHAN_WIDTH_40) |
						   BIT(NL80211_CHAN_WIDTH_80),
};

#define CHAN2G(_ch, _freq, _flags) { \
	.band = NL80211_BAND_2GHZ,       \
	.hw_value = (_ch),               \
	.center_freq = (_freq),          \
	.flags = (_flags),               \
	.max_antenna_gain = 0,           \
	.max_power = 0,                  \
}

#define CHAN5G(_ch, _freq, _flags) { \
	.band = NL80211_BAND_5GHZ,       \
	.hw_value = (_ch),               \
	.center_freq = (_freq),          \
	.flags = (_flags),               \
	.max_antenna_gain = 0,           \
	.max_power = 0,                  \
}

static struct ieee80211_channel sdr_channels_2ghz[] = {
	CHAN2G(1, 2412, 0),
	CHAN2G(2, 2417, 0),
	CHAN2G(3, 2422, 0),
	CHAN2G(4, 2427, 0),
	CHAN2G(5, 2432, 0),
	CHAN2G(6, 2437, 0),
	CHAN2G(7, 2442, 0),
	CHAN2G(8, 2447, 0),
	CHAN2G(9, 2452, 0),
	CHAN2G(10, 2457, 0),
	CHAN2G(11, 2462, 0),
	CHAN2G(12, 2467, 0),
	CHAN2G(13, 2472, 0),
	CHAN2G(14, 2484, 0),
};

static struct ieee80211_channel sdr_channels_5ghz[] = {
	CHAN5G(36, 5180, 0),
	CHAN5G(40, 5200, 0),
	CHAN5G(44, 5220, 0),
	CHAN5G(48, 5240, 0),
	CHAN5G(52, 5260, IEEE80211_CHAN_RADAR),
	CHAN5G(56, 5280, IEEE80211_CHAN_RADAR),
	CHAN5G(60, 5300, IEEE80211_CHAN_RADAR),
	CHAN5G(64, 5320, IEEE80211_CHAN_RADAR),
};

struct sdr_vif
{
	int idx;
	struct ieee80211_hw *hw;
	struct delayed_work beacon_work;
	bool enable_beacon;
};
//test_xyb
struct selfnet_ring {
	struct selfnet_buffer_descriptor *bds;
    u32 bd_wr_idx;
	u32 bd_rd_idx;
	int stop_flag; //-1:no stop    >=:stop due to queueX full
    // u32 reserved;
} __packed;

#define MAX_NUM_SW_QUEUE 6
struct sdr_priv
{
	struct ieee80211_hw *hw;
	struct ieee80211_vif *vif[SDR_MAX_VIF];
	struct delayed_work txq_recover_work;
	spinlock_t lock;
	bool started;
	bool txq_stopped[SDR_NUM_TXQ];
	u32 txq_fail_budget[SDR_NUM_TXQ];
	u16 phy_tx_sn[SDR_NUM_TXQ];
	u16 seqno;
	int modulate_mode;		 /* MANUAL CTRL */
	int atten_db;			 /* MANUAL CTRL */
	int frame_length;		 /* MANUAL CTRL */
	int freq_offset;		 /* MANUAL CTRL */
	int rssi_half_db_offset; /* MANUAL CTRL */
	u16 user_set_sifs_time;	 /* MANUAL CTRL */
	u32 wave_type_global;	 /* MANUAL CTRL */
	u8 manual_set_queue;	 /* MANUAL CTRL */
	u8 fpga_tx_pkt_need_ack; /* MANUAL CTRL */
	u8 set_max_retrans;		 /* MANUAL CTRL */
	bool send_beacon_flag;	 /* MANUAL CTRL */
	u32 am_cfg;				 /* MANUAL CTRL */
	bool rfkill_off;
	bool use_short_slot;
	u8 band_cfg;
	struct ieee80211_supported_band band_2ghz;
	struct ieee80211_supported_band band_5ghz;
        struct sk_buff *tx_skbs[256];
	struct selfnet_ring tx_ring[MAX_NUM_SW_QUEUE];
};

static char *selfnet_device_name = "selfnet_device";
static int minor_num = 0;




struct selfnet_chrdev
{
	int num_devices;		 // The number of devices
	unsigned int minor_num;	 // The minor number of the device
	dev_t dev_num;			 // The device number of the device
	char *chrdev_name;		 // The name of the character device
	struct device *device;	 // Device structure for the char device
	struct class *dev_class; // The device class for the chardevice
	struct cdev chrdev;		 // The character device structure
} selfnet_chr_dev;
struct selfnet_chrdev *selfnet_chrpriv = &(selfnet_chr_dev);

static void sdr_ipc_tx_done_notify(void *arg, int blk_idx)
{
    struct ieee80211_hw *hw = arg;
    struct sdr_priv *priv = hw->priv;
    struct sk_buff *skb;
    unsigned long flags;

    if (blk_idx < 0) return;

    spin_lock_irqsave(&priv->lock, flags);
    skb = priv->tx_skbs[blk_idx % 256];
    priv->tx_skbs[blk_idx % 256] = NULL;
    spin_unlock_irqrestore(&priv->lock, flags);

    if (skb) {
        sdr_tx_complete(hw, skb, true);
    }
    amp_ipc_tx_release(blk_idx);
}


static void sdr_tx(struct ieee80211_hw *hw, struct ieee80211_tx_control *control, struct sk_buff *skb);

static u32 read_spi_register; /* IOCTL_CTRL */

static long sdr_ioctl_ctrl(struct sdr_priv *priv, unsigned int cmd, unsigned long arg)
{
	switch (cmd)
	{
	case IOCTL_CMD_READ:
		/* IOCTL_CTRL */
		return 0;
	case IOCTL_CMD_MCS:
		/* IOCTL_CTRL */
		priv->modulate_mode = (int)arg;
		return 0;
	case IOCTL_CMD_RANDTYPE:
		/* IOCTL_CTRL */
		return 0;
	case IOCTL_CMD_GAIN:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_ATTEN:
		/* IOCTL_CTRL */
		priv->atten_db = ((int)arg) * 1000;
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_CENTERFREQ:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_PKTLEN:
		/* IOCTL_CTRL */
		priv->frame_length = (int)arg;
		return 0;
	case IOCTL_CMD_FREQOFFSET:
		/* IOCTL_CTRL */
		priv->freq_offset = (int)arg;
		return 0;
	case IOCTL_CMD_STS_CORRALATION:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_STS_ENERGY:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_STS_LENGTH:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_RSSI_OFFSET:
		/* IOCTL_CTRL */
		priv->rssi_half_db_offset = 245;
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_AM_SET:
		/* IOCTL_CTRL */
		priv->am_cfg = (u32)arg;
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_SEND_DATA_TEST:
		/* IOCTL_CTRL */
		return 0;
	case IOCTL_CMD_BEACON_WORK_VALID:
		/* IOCTL_CTRL */
		priv->send_beacon_flag = !!arg;
		return 0;
	case IOCTL_CMD_READ_RX_TX_PKT_TEST:
		/* IOCTL_CTRL */
		return 0;
	case IOCTL_CMD_READ_SPI_REG:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		read_spi_register = (u32)arg;
		return 0;
	case IOCTL_CMD_FPGA_NEED_WAIT_ACK:
		/* IOCTL_CTRL */
		priv->fpga_tx_pkt_need_ack = (u8)arg;
		return 0;
	case IOCTL_CMD_READ_RSSI:
		/* IOCTL_CTRL */
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTL_CMD_SET_MAX_RETRANS:
		/* IOCTL_CTRL */
		priv->set_max_retrans = (u8)arg;
		return 0;
	case IOCTL_CMD_MANUAL_SET_QUEUE:
		/* IOCTL_CTRL */
		priv->manual_set_queue = (u8)arg;
		return 0;
	case IOCTRL_CMD_SET_SIFS:
		/* IOCTL_CTRL */
		priv->user_set_sifs_time = (u16)arg;
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		return 0;
	case IOCTRL_CMD_SET_WAVE_TYPE:
		/* IOCTL_CTRL */
		priv->wave_type_global = (u32)arg;
		return 0;
	default:
		return -EINVAL;
	}
}

static int sdr_ctrl_open(struct inode *inode, struct file *file)
{
	(void)inode;
	(void)file;
	return 0;
}

static ssize_t sdr_ctrl_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	struct sdr_priv *priv = file->private_data;
	u8 data_len_buf[20] = {0};

	if (!priv)
		return -ENODEV;

	return sizeof(data_len_buf);
}

static ssize_t sdr_ctrl_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	struct sdr_priv *priv = file->private_data;
	struct
	{
		u32 reg;
		u32 value;
	} cmd_buf;

	if (!priv)
		return -ENODEV;
	if (count < sizeof(cmd_buf))
		return -EINVAL;
	if (copy_from_user(&cmd_buf, buf, sizeof(cmd_buf)))
		return -EFAULT;

	/* IOCTL_CTRL */
	read_spi_register = cmd_buf.reg;
	/* HW_PLACEHOLDER */
	DO_NOTHING();
	/* IOCTL_CTRL */
	priv->am_cfg = cmd_buf.value;

	if (ppos)
		*ppos += sizeof(cmd_buf);
	return sizeof(cmd_buf);
}

static long sdr_ctrl_unlocked_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct sdr_priv *priv = file->private_data;

	if (!priv)
		return -ENODEV;
	return sdr_ioctl_ctrl(priv, cmd, arg);
}

static const struct file_operations sdr_ctrl_fops = {
	.owner = THIS_MODULE,
	.open = sdr_ctrl_open,
	.read = sdr_ctrl_read,
	.write = sdr_ctrl_write,
	.unlocked_ioctl = sdr_ctrl_unlocked_ioctl,
};

int selfnet_chrdev_init(struct selfnet_chrdev *dev)
{
	int rc;
	printk(KERN_ERR "this is selfnet_chrdev_init.\n");

	rc = alloc_chrdev_region(&dev->dev_num, dev->minor_num, dev->num_devices,
							 dev->chrdev_name);
	if (rc < 0)
	{
		printk("Unable to allocate character device region.\n");
		goto ret;
	}

	dev->dev_class = class_create(THIS_MODULE, dev->chrdev_name);
	if (IS_ERR(dev->dev_class))
	{
		printk("Unable to create a device class.\n");
		rc = PTR_ERR(dev->dev_class);
		goto free_chrdev_region;
	}

	dev->device = device_create(dev->dev_class, NULL, dev->dev_num, NULL,
								dev->chrdev_name);
	if (IS_ERR(dev->device))
	{
		printk("Unable to create a device.\n");
		rc = PTR_ERR(dev->device);
		goto class_cleanup;
	}

	cdev_init(&dev->chrdev, &sdr_ctrl_fops);
	rc = cdev_add(&dev->chrdev, dev->dev_num, dev->num_devices);
	if (rc < 0)
	{
		printk("Unable to add a character device.\n");
		goto device_cleanup;
	}
	return 0;

device_cleanup:
	device_destroy(dev->dev_class, dev->dev_num);
class_cleanup:
	class_destroy(dev->dev_class);
free_chrdev_region:
	unregister_chrdev_region(dev->dev_num, dev->num_devices);
ret:
	return rc;
}

static void selfnet_chrdev_deinit(struct selfnet_chrdev *dev)
{
	cdev_del(&dev->chrdev);
	device_destroy(dev->dev_class, dev->dev_num);
	class_destroy(dev->dev_class);
	unregister_chrdev_region(dev->dev_num, dev->num_devices);
}

static u64 sdr_read_hw_tsf_placeholder(void)
{
	DO_NOTHING();
	return 0;
}

static u64 sdr_get_tsf(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
	(void)hw;
	(void)vif;
	return sdr_read_hw_tsf_placeholder();
}

static void sdr_set_tsf(struct ieee80211_hw *hw, struct ieee80211_vif *vif, u64 tsf)
{
	(void)hw;
	(void)vif;
	(void)tsf;
	/* HW_PLACEHOLDER */
	DO_NOTHING();
}

static void sdr_reset_tsf(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
	(void)hw;
	(void)vif;
	/* HW_PLACEHOLDER */
	DO_NOTHING();
}

static int sdr_set_rts_threshold(struct ieee80211_hw *hw, u32 value)
{
	(void)hw;
	(void)value;
	return 0;
}

static u32 sdr_gen_parity(u32 value)
{
	value ^= value >> 1;
	value ^= value >> 2;
	value = (value & 0x11111111U) * 0x11111111U;
	return (value >> 28) & 1;
}

static u32 sdr_u32_turn_around(u32 v)
{
	return ((v & 0x000000FFU) << 24) |
		   ((v & 0x0000FF00U) << 8) |
		   ((v & 0x00FF0000U) >> 8) |
		   ((v & 0xFF000000U) >> 24);
}

static u32 sdr_calc_phy_header_manual(u8 modulate_mode, u32 len, u8 *bytes)
{
	u8 sig_rate;
	u8 len_2to0;
	u8 len_10to3;
	u8 len_msb;
	u8 b0;
	u8 b1;
	u8 b2;
	u8 header_parity;

	if (modulate_mode >= ARRAY_SIZE(wifi_mcs_table))
		modulate_mode = SDR_DEFAULT_MODULATE_MODE;

	sig_rate = wifi_mcs_table[modulate_mode];
	len_2to0 = len & 0x07;
	len_10to3 = (len >> 3) & 0xFF;
	len_msb = (len >> 11) & 0x01;
	b0 = sig_rate | (len_2to0 << 5);
	b1 = len_10to3;
	header_parity = sdr_gen_parity((len_msb << 16) | (b1 << 8) | b0);
	b2 = (len_msb | (header_parity << 1));

	memset(bytes + LEN_CONFIG_REG, 0, LEN_PHY_HEADER);
	bytes[LEN_CONFIG_REG + 0] = b0;
	bytes[LEN_CONFIG_REG + 1] = b1;
	bytes[LEN_CONFIG_REG + 2] = b2;

	return sig_rate;
}

static u32 sdr_calc_phy_header_manual_ht40m(u8 modulate_mode, u32 len, u8 *bytes)
{
	u8 sig_rate;
	u8 b0;
	u8 b1;
	u8 b2;

	if (modulate_mode >= ARRAY_SIZE(wifi_mcs_table_ht40m))
		modulate_mode = SDR_DEFAULT_MODULATE_MODE;

	sig_rate = wifi_mcs_table_ht40m[modulate_mode];
	b0 = sig_rate | (1 << 7);
	b1 = len & 0xff;
	b2 = (len >> 8) & 0xff;

	memset(bytes + LEN_CONFIG_REG, 0, LEN_PHY_HEADER);
	bytes[LEN_CONFIG_REG + 0] = b0;
	bytes[LEN_CONFIG_REG + 1] = b1;
	bytes[LEN_CONFIG_REG + 2] = b2;

	return sig_rate;
}

static int sdr_calc_n_ofdm(int mpdu_len, int n_dbps)
{
	int num_bit;
	int num_ofdm_sym;

	num_bit = 22 + mpdu_len * 8;
	num_ofdm_sym = (num_bit / n_dbps) + ((num_bit % n_dbps) != 0);
	return num_ofdm_sym;
}

static void sdr_prepare_config_reg(u32 rts_cts_reg_config, u32 dma_reg_config, u8 *bytes)
{
	memset(bytes, 0, LEN_CONFIG_REG);
	memcpy(bytes, &dma_reg_config, sizeof(dma_reg_config));
	memcpy(bytes + 4, &rts_cts_reg_config, sizeof(rts_cts_reg_config));
}

static bool sdr_vif_can_beacon(enum nl80211_iftype iftype)
{
	return iftype == NL80211_IFTYPE_AP ||
	       iftype == NL80211_IFTYPE_ADHOC ||
	       iftype == NL80211_IFTYPE_MESH_POINT;
}

static void sdr_beacon_work(struct work_struct *work)
{
	struct sdr_vif *vif_priv = container_of(work, struct sdr_vif, beacon_work.work);
	struct ieee80211_vif *vif = container_of((void *)vif_priv, struct ieee80211_vif, drv_priv);
	struct ieee80211_hw *hw = vif_priv->hw;
	struct sdr_priv *priv;
	struct ieee80211_mgmt *mgmt;
	struct sk_buff *skb;
	u64 tsf;

	if (!hw)
		return;

	priv = hw->priv;
	if (!sdr_vif_can_beacon(vif->type))
		return;

	if (!vif_priv->enable_beacon || !priv->send_beacon_flag)
		return;

	if (!vif->bss_conf.beacon_int)
		return;

	if (ieee80211_queue_stopped(hw, 0))
		goto resched;

	skb = ieee80211_beacon_get(hw, vif);
	if (!skb)
		goto resched;

	mgmt = (struct ieee80211_mgmt *)skb->data;
	tsf = sdr_get_tsf(hw, vif); // TODO
	mgmt->u.beacon.timestamp = cpu_to_le64(tsf);
	skb_set_queue_mapping(skb, 0);
	sdr_tx(hw, NULL, skb);

resched:
	schedule_delayed_work(&vif_priv->beacon_work, usecs_to_jiffies(1024 * vif->bss_conf.beacon_int));
}

static void sdr_try_wake_queues(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;
	unsigned long irq_flags;
	int q;

	spin_lock_irqsave(&priv->lock, irq_flags);
	for (q = 0; q < SDR_NUM_TXQ; q++)
	{
		if (!priv->txq_stopped[q])
			continue;
		if (priv->txq_fail_budget[q] > 0)
			priv->txq_fail_budget[q]--;
		if (priv->txq_fail_budget[q] == 0)
		{
			priv->txq_stopped[q] = false;
			ieee80211_wake_queue(hw, q);
		}
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);
}

static void sdr_txq_recover_workfn(struct work_struct *work)
{
	struct sdr_priv *priv = container_of(to_delayed_work(work), struct sdr_priv, txq_recover_work);
	struct ieee80211_hw *hw = priv->hw;
	int q;
	bool has_pending;

	if (!hw)
		return;

	sdr_try_wake_queues(hw);

	has_pending = false;
	for (q = 0; q < SDR_NUM_TXQ; q++)
	{
		if (priv->txq_stopped[q])
		{
			has_pending = true;
			break;
		}
	}

	if (has_pending)
		schedule_delayed_work(&priv->txq_recover_work, msecs_to_jiffies(SDR_TXQ_RECOVER_MS));
}

static void sdr_fill_default_rx_status(struct ieee80211_hw *hw, struct ieee80211_rx_status *rxs)
{
	memset(rxs, 0, sizeof(*rxs));
	rxs->encoding = RX_ENC_LEGACY;
	rxs->bw = RATE_INFO_BW_20;
	rxs->signal = -45;
	rxs->rate_idx = 0;
	if (hw->conf.chandef.chan)
	{
		rxs->freq = hw->conf.chandef.chan->center_freq;
		rxs->band = hw->conf.chandef.chan->band;
	}
	else
	{
		rxs->freq = 2412;
		rxs->band = NL80211_BAND_2GHZ;
	}
}

static bool sdr_parse_legacy_hdr(struct ieee80211_hw *hw, u8 *buf, u32 total_len,
								 struct ieee80211_rx_status *rxs, u32 *payload_offset,
								 u32 *payload_len)
{
	struct sdr_priv *priv = hw->priv;
	u16 mpdu_len;
	u16 raw_rate;
	u16 rssi_val;
	u8 fcs_sn;
	u8 rate_idx;
	bool is_ht;
	u32 tsft_low;
	u32 tsft_high;
	s8 signal;

	if (total_len < SDR_LEGACY_PHY_HDR_LEN + 14)
		return false;

	mpdu_len = get_unaligned_le16(buf + 12);
	raw_rate = get_unaligned_le16(buf + 14);
	if (mpdu_len < 14)
		return false;
	if (SDR_LEGACY_PHY_HDR_LEN + mpdu_len > total_len)
		return false;

	rate_idx = raw_rate & 0x1f;
	if (rate_idx < 8 || rate_idx > 23)
		return false;
	is_ht = (rate_idx > 15);

	rssi_val = get_unaligned_le16(buf + 8);
	rssi_val >>= 1;
	if ((rssi_val + 128) < priv->rssi_half_db_offset)
		signal = -128;
	else
		signal = rssi_val - priv->rssi_half_db_offset;

	tsft_low = get_unaligned_le32(buf + 0);
	tsft_high = get_unaligned_le32(buf + 4);
	fcs_sn = buf[SDR_LEGACY_PHY_HDR_LEN + mpdu_len - 1];

	memset(rxs, 0, sizeof(*rxs));
	rxs->antenna = 0;
	rxs->encoding = (is_ht ? RX_ENC_HT : RX_ENC_LEGACY);
	rxs->bw = (is_ht ? RATE_INFO_BW_40 : RATE_INFO_BW_20);
	rxs->rate_idx = wifi_rate_table_mapping[rate_idx];
	rxs->signal = signal;
	rxs->mactime = ((u64)tsft_low) | (((u64)tsft_high) << 32);
	rxs->flag |= RX_FLAG_MACTIME_START;
	if ((fcs_sn & 0x80) == 0)
		rxs->flag |= RX_FLAG_FAILED_FCS_CRC;

	if (hw->conf.chandef.chan)
	{
		rxs->freq = hw->conf.chandef.chan->center_freq;
		rxs->band = hw->conf.chandef.chan->band;
	}
	else
	{
		rxs->freq = 2412;
		rxs->band = NL80211_BAND_2GHZ;
	}

	*payload_offset = SDR_LEGACY_PHY_HDR_LEN;
	*payload_len = mpdu_len;
	return true;
}

static void sdr_ipc_rx_notify(void *arg)
{
	struct ieee80211_hw *hw = arg;
	struct sdr_priv *priv = hw->priv;
	amp_ipc_blk_t blk;
	int budget = SDR_RX_NOTIFY_BUDGET;

	while (budget-- > 0)
	{
		u8 *buf;
		u32 total_len;
		u32 actual_len;
		u32 payload_offset;
		u32 payload_len;
		struct sk_buff *skb;
		struct ieee80211_rx_status rxs;
		bool parsed;

		blk = amp_ipc_rx_dequeue();
		if (blk == AMP_IPC_INVALID_BLK)
			break;

		total_len = amp_ipc_rx_get_len(blk);
		if (total_len == 0 || total_len > 8192)
		{
			amp_ipc_rx_release(blk);
			continue;
		}

		skb = dev_alloc_skb(total_len);
		if (!skb)
		{
			amp_ipc_rx_release(blk);
			continue;
		}

		buf = skb_put(skb, total_len);
		if (amp_ipc_rx_copyout(blk, buf, total_len, &actual_len) < 0 || actual_len != total_len)
		{
			dev_kfree_skb_any(skb);
			amp_ipc_rx_release(blk);
			continue;
		}
		amp_ipc_rx_release(blk);

		parsed = sdr_parse_legacy_hdr(hw, buf, total_len, &rxs, &payload_offset, &payload_len);
		if (parsed)
		{
			u16 frame_control;
			u8 *mac_frame;
			u8 *src_ip_addr_hdr;
			u8 *dest_ip_addr_hdr;
			u32 dest_ip_addr_temp;
			u16 eth_type;

			mac_frame = buf + payload_offset;
			frame_control = get_unaligned_le16(mac_frame);
			if (payload_len >= (sizeof(struct ieee80211_hdr) + 34))
			{
				src_ip_addr_hdr = mac_frame + sizeof(struct ieee80211_hdr) + 14;
				dest_ip_addr_hdr = src_ip_addr_hdr + 4;
				dest_ip_addr_temp = sdr_u32_turn_around(get_unaligned_le32(dest_ip_addr_hdr));
				eth_type = get_unaligned_le16(src_ip_addr_hdr - 14);
			}

			skb_pull(skb, payload_offset);
			skb_trim(skb, payload_len);
		}
		else
		{
			sdr_fill_default_rx_status(hw, &rxs);
		}

		memcpy(IEEE80211_SKB_RXCB(skb), &rxs, sizeof(rxs));
		ieee80211_rx_irqsafe(hw, skb);
	}
}

static void sdr_tx_complete(struct ieee80211_hw *hw, struct sk_buff *skb, bool acked)
{
	struct ieee80211_tx_info *info;

	info = IEEE80211_SKB_CB(skb);
	ieee80211_tx_info_clear_status(info);
	info->status.rates[0].count = 1;
	info->status.rates[1].idx = -1;
	if (acked)
		info->flags |= IEEE80211_TX_STAT_ACK;
	ieee80211_tx_status_irqsafe(hw, skb);
}

static void sdr_mark_queue_backpressure(struct ieee80211_hw *hw, int qidx)
{
	struct sdr_priv *priv = hw->priv;
	unsigned long irq_flags;

	spin_lock_irqsave(&priv->lock, irq_flags);
	if (!priv->txq_stopped[qidx])
	{
		priv->txq_stopped[qidx] = true;
		priv->txq_fail_budget[qidx] = SDR_TXQ_BACKPRESSURE_THRESHOLD;
		ieee80211_stop_queue(hw, qidx);
		schedule_delayed_work(&priv->txq_recover_work, msecs_to_jiffies(SDR_TXQ_RECOVER_MS));
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);
}

static void sdr_ipc_tx_done_notify(void *arg, int blk_idx)
{
    struct ieee80211_hw *hw = arg;
    struct sdr_priv *priv = hw->priv;
    struct sk_buff *skb;
    unsigned long flags;

    if (blk_idx < 0) return;

    spin_lock_irqsave(&priv->lock, flags);
    skb = priv->tx_skbs[blk_idx % 256];
    priv->tx_skbs[blk_idx % 256] = NULL;
    spin_unlock_irqrestore(&priv->lock, flags);

    if (skb) {
        sdr_tx_complete(hw, skb, true);
    }
    amp_ipc_tx_release(blk_idx);
}


static void sdr_tx(struct ieee80211_hw *hw, struct ieee80211_tx_control *control, struct sk_buff *skb)
{
	amp_ipc_blk_t blk;
	int ret;
	int qidx;
	u32 len_mac_pdu;
	u32 len_phy_packet;
	u32 num_phy_header_mac_symbol;
	u32 num_dma_byte;
	u32 num_byte_pad;
	u32 rts_cts_reg;
	u32 dma_reg;
	u16 cts_duration;
	u16 ack_duration;
	u16 sifs;
	u16 traffic_pkt_duration;
	u16 rc_flags;
	u8 cts_rate_hw_value;
	u8 cts_rate_signal_value;
	u8 rts_cts_select;
	u8 cts_use_traffic_rate;
	bool use_cts_protect;
	bool use_rts_cts;
	bool use_ht_rate;
	u8 retry_limit_hw_value;
	u8 rate_hw_value;
	u8 queue_idx;
	u8 modulate_mode;
	u8 rate_signal_value;
	u8 pkt_need_ack;
	u8 send_wave_type;
	u16 frame_control;
	u32 src_ip_addr_temp;
	u8 *src_ip_addr_hdr;
	struct ieee80211_tx_info *info;
	const struct ieee80211_rate *tx_rate;
	struct ieee80211_hdr *hdr;
	struct sk_buff *skb_new;
	struct sdr_priv *priv = hw->priv;

	struct selfnet_ring *ring = NULL;

	(void)control;

	if (!priv->started || !amp_ipc_is_ready())
	{
		ieee80211_free_txskb(hw, skb);
		return;
	}

	/* IOCTL_CTRL */
	if (!priv->send_beacon_flag) // unused
	{
		ieee80211_free_txskb(hw, skb);
		return;
	}

	if (skb->data_len > 0)
	{
		ieee80211_free_txskb(hw, skb);
		return;
	}

	len_mac_pdu = skb->len;
	len_phy_packet = len_mac_pdu + LEN_PHY_HEADER + LEN_CONFIG_REG;
	num_phy_header_mac_symbol = DIV_ROUND_UP(len_phy_packet, 8);
	num_dma_byte = num_phy_header_mac_symbol * 8;
	num_byte_pad = num_dma_byte - len_phy_packet;

	info = IEEE80211_SKB_CB(skb);
	hdr = (struct ieee80211_hdr *)skb->data;
	frame_control = le16_to_cpu(hdr->frame_control);
	src_ip_addr_temp = 0;
	src_ip_addr_hdr = ((u8 *)hdr + sizeof(struct ieee80211_hdr) + 12);
	if (len_mac_pdu >= (sizeof(struct ieee80211_hdr) + 16))
		src_ip_addr_temp = sdr_u32_turn_around(get_unaligned_le32(src_ip_addr_hdr));
	tx_rate = ieee80211_get_tx_rate(hw, info);
	rate_hw_value = 4;
	if (tx_rate)
		rate_hw_value = tx_rate->hw_value;
	/* IOCTL_CTRL */
	modulate_mode = priv->modulate_mode;
	if (modulate_mode >= ARRAY_SIZE(wifi_mcs_table))
		modulate_mode = SDR_DEFAULT_MODULATE_MODE;

	if (skb_headroom(skb) < (LEN_CONFIG_REG + LEN_PHY_HEADER))
	{
		skb_new = skb_realloc_headroom(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		if (!skb_new)
		{
			ieee80211_free_txskb(hw, skb);
			return;
		}
		if (skb->sk)
			skb_set_owner_w(skb_new, skb->sk);
		dev_kfree_skb_any(skb);
		skb = skb_new;
		info = IEEE80211_SKB_CB(skb);
		hdr = (struct ieee80211_hdr *)skb->data;
	}

	skb_push(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
	rate_signal_value = sdr_calc_phy_header_manual(modulate_mode, len_mac_pdu + LEN_PHY_CRC, skb->data);

	retry_limit_hw_value = 0;
	/* IOCTL_CTRL */
	if (priv->set_max_retrans > 0)
		/* IOCTL_CTRL */
		retry_limit_hw_value = priv->set_max_retrans & 0xF;
	else if (info->control.rates[0].count > 0)
		retry_limit_hw_value = (info->control.rates[0].count - 1) & 0xF;
	pkt_need_ack = (info->flags & IEEE80211_TX_CTL_NO_ACK) ? 0 : 1;
	/* IOCTL_CTRL */
	if (priv->fpga_tx_pkt_need_ack == 0)
		pkt_need_ack = 0;

	qidx = skb_get_queue_mapping(skb);
	if (qidx < 0 || qidx >= SDR_NUM_TXQ)
		qidx = 0;
	/* IOCTL_CTRL */
	if (priv->manual_set_queue > 0 && priv->manual_set_queue <= SDR_NUM_TXQ)
		/* IOCTL_CTRL */
		qidx = priv->manual_set_queue - 1;
	if (frame_control == 0x0080)
	{
		queue_idx = 6;
	}
	else
	{
		queue_idx = qidx + 1;
	}

	if((queue_idx>=1) && (queue_idx <=5) || (queue_idx ==6)){
		ring = &(priv->tx_ring[queue_idx-1]);
	}else{
		printk("queue idx is error!!!\r\n");
		
	}

	if (info->flags & IEEE80211_TX_CTL_ASSIGN_SEQ)
	{
		if (info->flags & IEEE80211_TX_CTL_FIRST_FRAGMENT)
			priv->seqno += 0x10;
		hdr->seq_ctrl &= cpu_to_le16(IEEE80211_SCTL_FRAG);
		hdr->seq_ctrl |= cpu_to_le16(priv->seqno);
	}
	/* IOCTL_CTRL */
	send_wave_type = ((frame_control == 0x0080) ? 0 : (priv->wave_type_global & 0x1));
	if (send_wave_type == 0)
		rate_signal_value = sdr_calc_phy_header_manual(modulate_mode, len_mac_pdu + LEN_PHY_CRC, skb->data);
	else
		rate_signal_value = sdr_calc_phy_header_manual_ht40m(modulate_mode, len_mac_pdu + LEN_PHY_CRC, skb->data);

	rc_flags = info->control.rates[0].flags;
	use_cts_protect = ((rc_flags & IEEE80211_TX_RC_USE_CTS_PROTECT) != 0);
	use_rts_cts = ((rc_flags & IEEE80211_TX_RC_USE_RTS_CTS) != 0);
	use_ht_rate = ((rc_flags & IEEE80211_TX_RC_MCS) != 0);

	rts_cts_select = 0;
	cts_use_traffic_rate = 0;
	cts_duration = 0;
	cts_rate_hw_value = 4;
	cts_rate_signal_value = wifi_mcs_table_11b_force_up[cts_rate_hw_value];

	if (use_cts_protect)
	{
		const struct ieee80211_rate *cts_rate = ieee80211_get_rts_cts_rate(hw, info);

		rts_cts_select = 1;
		if (cts_rate)
			cts_rate_hw_value = cts_rate->hw_value;
		// if (cts_rate_hw_value < ARRAY_SIZE(wifi_mcs_table_11b_force_up))
		// 	cts_rate_signal_value = wifi_mcs_table_11b_force_up[cts_rate_hw_value];
		cts_duration = le16_to_cpu(ieee80211_ctstoself_duration(hw, info->control.vif, len_mac_pdu, info));
	}
	// else if (use_rts_cts)
	// {
	// 	rts_cts_select = 2;
	// 	// 这里需要selfnet config配合
	// 	sifs = (hw->conf.chandef.chan && hw->conf.chandef.chan->center_freq < 2500) ? 10 : 16;
	// 	ack_duration = (pkt_need_ack ? 44 : 0);
	// 	if (rate_hw_value < ARRAY_SIZE(wifi_n_dbps_table) && wifi_n_dbps_table[rate_hw_value] > 0)
	// 		traffic_pkt_duration = 20 + 4 * sdr_calc_n_ofdm(len_mac_pdu, wifi_n_dbps_table[rate_hw_value]);
	// 	else
	// 		traffic_pkt_duration = 20;
	// 	cts_duration = traffic_pkt_duration + sifs + pkt_need_ack * (sifs + ack_duration);
	// }

	rts_cts_reg = (((rts_cts_select & 0x3) << 30) |
				   ((cts_use_traffic_rate & 0x1) << 29) |
				   ((send_wave_type & 0x1) << 24) |
				   ((cts_duration & 0xFFFF) << 8) |
				   ((cts_rate_signal_value & 0xF) << 4) |
				   (rate_signal_value & 0xF));
	dma_reg = (((((priv->phy_tx_sn[qidx] << 3) | queue_idx) << 18) |
				((retry_limit_hw_value & 0xF) << 14) |
				((pkt_need_ack & 0x1) << 13) |
				(num_phy_header_mac_symbol & 0x1FFF)));
	sdr_prepare_config_reg(rts_cts_reg, dma_reg, skb->data);

	if (num_byte_pad > 0)
	{
		if (skb_tailroom(skb) < num_byte_pad)
		{
			skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
			ieee80211_free_txskb(hw, skb);
			return;
		}
		memset(skb_put(skb, num_byte_pad), 0, num_byte_pad);
	}
//test_xyb
	// 【修改点 3】：登记�?selfnet_ring 存根中，等待裸机回传状�?    // =========================================================
	// u16 seq_no = 0;

    // ring->bds[ring->bd_wr_idx].num_dma_byte = num_dma_byte;
    // ring->bds[ring->bd_wr_idx].sn = priv->phy_tx_sn[queue_idx-1];
    // ring->bds[ring->bd_wr_idx].skb_linked = skb; // 关键：把 skb 扣留在这�?    // ring->bds[ring->bd_wr_idx].seq_no = 0xffff;
    
    // ring->bd_wr_idx = ((ring->bd_wr_idx + 1) & (32 - 1));

	// priv->phy_tx_sn[qidx] = (priv->phy_tx_sn[qidx] + 1) & MAX_PHY_TX_SN;

//test_xyb
	blk = amp_ipc_tx_alloc(0);
	if (blk == AMP_IPC_INVALID_BLK)
	{
		sdr_mark_queue_backpressure(hw, qidx);
		skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		ieee80211_free_txskb(hw, skb);
		return;
	}

	ret = amp_ipc_tx_copyin(blk, skb->data, skb->len);
	if (ret < 0)
	{
		amp_ipc_tx_release(blk);
		skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		ieee80211_free_txskb(hw, skb);
		return;
	}

	ret = amp_ipc_tx_submit(blk);
	if (ret < 0)
	{
		if (ret != -EIO)
			amp_ipc_tx_release(blk);
		if (ret == -ENOSPC)
			sdr_mark_queue_backpressure(hw, qidx);
		skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		if (ret == -EIO)
			sdr_tx_complete(hw, skb, true);
		else
			ieee80211_free_txskb(hw, skb);
		return;
	}

	skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
	sdr_tx_complete(hw, skb, true);
}

static int sdr_start(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;
	int ret;

	if (!amp_ipc_is_ready())
		return -ENODEV;

	ret = amp_ipc_register_rx_notify(sdr_ipc_rx_notify, hw);
        if (ret < 0) return ret;
        ret = amp_ipc_register_tx_done_notify(sdr_ipc_tx_done_notify, hw);
	if (ret < 0)
		return ret;

	priv->started = true;
	return 0;
}

static void sdr_stop(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;
	int i;

	priv->started = false;
	amp_ipc_register_rx_notify(NULL, NULL);
        amp_ipc_register_tx_done_notify(NULL, NULL);
	for (i = 0; i < SDR_MAX_VIF; i++)
	{
		if (priv->vif[i])
		{
			struct sdr_vif *vif_priv = (struct sdr_vif *)&priv->vif[i]->drv_priv;
			cancel_delayed_work_sync(&vif_priv->beacon_work);
		}
		priv->vif[i] = NULL;
	}
	cancel_delayed_work_sync(&priv->txq_recover_work);
}

static int sdr_add_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
	struct sdr_priv *priv = hw->priv;
	struct sdr_vif *vif_priv = (struct sdr_vif *)&vif->drv_priv;
	unsigned long irq_flags;
	int i;

	pr_info("SDR_DEBUG: sdr_add_interface");

	switch (vif->type)
	{
	case NL80211_IFTYPE_AP:
	case NL80211_IFTYPE_STATION:
	case NL80211_IFTYPE_ADHOC:
	case NL80211_IFTYPE_MONITOR:
	case NL80211_IFTYPE_MESH_POINT:
		break;
	default:
		return -EOPNOTSUPP;
	}

	spin_lock_irqsave(&priv->lock, irq_flags);
	for (i = 0; i < SDR_MAX_VIF; i++)
	{
		if (priv->vif[i] == NULL)
		{
			priv->vif[i] = vif;
			vif_priv->idx = i;
			vif_priv->hw = hw;
			vif_priv->enable_beacon = false;
			INIT_DELAYED_WORK(&vif_priv->beacon_work, sdr_beacon_work);
			spin_unlock_irqrestore(&priv->lock, irq_flags);
			return 0;
		}
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);

	return -ENOSPC;
}

static void sdr_remove_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
	struct sdr_priv *priv = hw->priv;
	struct sdr_vif *vif_priv = (struct sdr_vif *)&vif->drv_priv;
	unsigned long irq_flags;

	if (vif_priv->idx < 0 || vif_priv->idx >= SDR_MAX_VIF)
		return;

	cancel_delayed_work_sync(&vif_priv->beacon_work);
	vif_priv->enable_beacon = false;

	spin_lock_irqsave(&priv->lock, irq_flags);
	if (priv->vif[vif_priv->idx] == vif)
		priv->vif[vif_priv->idx] = NULL;
	spin_unlock_irqrestore(&priv->lock, irq_flags);
}

static void sdr_bss_info_changed(struct ieee80211_hw *hw,
								 struct ieee80211_vif *vif,
								 struct ieee80211_bss_conf *info,
								 u32 changed)
{
	struct sdr_priv *priv = hw->priv;
	struct sdr_vif *vif_priv = (struct sdr_vif *)&vif->drv_priv;

	if (changed & BSS_CHANGED_BSSID)
	{
		/* HW_PLACEHOLDER */
		DO_NOTHING();
		/* HW_PLACEHOLDER */
		DO_NOTHING();
	}

	if (changed & (BSS_CHANGED_ERP_SLOT | BSS_CHANGED_ERP_PREAMBLE))
	{
		if (priv->use_short_slot != info->use_short_slot)
		{
			priv->use_short_slot = info->use_short_slot;
			/* HW_PLACEHOLDER */
			DO_NOTHING();
		}
	}

	if (changed & BSS_CHANGED_BEACON_ENABLED)
	{
		if (sdr_vif_can_beacon(vif->type)) {
			vif_priv->enable_beacon = info->enable_beacon;
			priv->send_beacon_flag = info->enable_beacon;
		} else {
			vif_priv->enable_beacon = false;
		}
	}

	if (changed & (BSS_CHANGED_BEACON_ENABLED | BSS_CHANGED_BEACON))
	{
		cancel_delayed_work_sync(&vif_priv->beacon_work);
		if (sdr_vif_can_beacon(vif->type) &&
			vif_priv->enable_beacon &&
			vif->bss_conf.beacon_int)
			schedule_work(&vif_priv->beacon_work.work);
	}
}

static int sdr_config(struct ieee80211_hw *hw, u32 changed)
{
	struct sdr_priv *priv = hw->priv;

	if (changed & IEEE80211_CONF_CHANGE_CHANNEL)
	{
		if (hw->conf.chandef.chan)
			priv->band_cfg = (u8)hw->conf.chandef.chan->band;
		DO_NOTHING();
	}

	return 0;
}

static int sdr_conf_tx(struct ieee80211_hw *hw, struct ieee80211_vif *vif, u16 queue,
					   const struct ieee80211_tx_queue_params *params)
{
	(void)hw;
	(void)vif;
	(void)queue;
	(void)params;
	return 0;
}

static u64 sdr_prepare_multicast(struct ieee80211_hw *hw,
								 struct netdev_hw_addr_list *mc_list)
{
	(void)hw;
	return netdev_hw_addr_list_count(mc_list);
}

static void sdr_configure_filter(struct ieee80211_hw *hw,
								 unsigned int changed_flags,
								 unsigned int *total_flags,
								 u64 multicast)
{
	(void)hw;
	(void)changed_flags;
	(void)multicast;
	if (total_flags)
		*total_flags &= (FIF_ALLMULTI | FIF_FCSFAIL | FIF_PLCPFAIL | FIF_BCN_PRBRESP_PROMISC |
						 FIF_CONTROL | FIF_OTHER_BSS | FIF_PSPOLL | FIF_PROBE_REQ);
	/* HW_PLACEHOLDER */
	DO_NOTHING();
}

void sdr_rfkill_poll(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;
	if (unlikely(true != priv->rfkill_off))
	{
		priv->rfkill_off = true;
		wiphy_rfkill_set_hw_state(hw->wiphy, false);
	}
}

static const struct ieee80211_ops sdr_ops = {
	.tx = sdr_tx,
	.start = sdr_start,
	.stop = sdr_stop,
	.add_interface = sdr_add_interface,
	.remove_interface = sdr_remove_interface,
	.config = sdr_config,
	.conf_tx = sdr_conf_tx,
	.prepare_multicast = sdr_prepare_multicast,
	.configure_filter = sdr_configure_filter,
	.get_tsf = sdr_get_tsf,
	.set_tsf = sdr_set_tsf,
	.reset_tsf = sdr_reset_tsf,
	.set_rts_threshold = sdr_set_rts_threshold,
	.bss_info_changed = sdr_bss_info_changed,
	.rfkill_poll = sdr_rfkill_poll};
/*
	1. 屏蔽WIFI频率调整.
	2. 射频信息变更的时候更�?*/
static void sdr_setup_bands(struct sdr_priv *priv)
{
	priv->band_2ghz.band = NL80211_BAND_2GHZ;
	priv->band_2ghz.channels = sdr_channels_2ghz;
	priv->band_2ghz.n_channels = ARRAY_SIZE(sdr_channels_2ghz);
	priv->band_2ghz.bitrates = sdr_rates_2ghz;
	priv->band_2ghz.n_bitrates = ARRAY_SIZE(sdr_rates_2ghz);
	priv->band_2ghz.ht_cap.ht_supported = true;
	priv->band_2ghz.ht_cap.cap |= NL80211_CHAN_HT40PLUS;
	priv->band_2ghz.ht_cap.cap |= IEEE80211_HT_CAP_SUP_WIDTH_20_40;
	memset(&priv->band_2ghz.ht_cap.mcs, 0, sizeof(priv->band_2ghz.ht_cap.mcs));
	priv->band_2ghz.ht_cap.mcs.rx_mask[0] = 0xff;
	priv->band_2ghz.ht_cap.mcs.tx_params = IEEE80211_HT_MCS_TX_DEFINED;

	priv->band_5ghz.band = NL80211_BAND_5GHZ;
	priv->band_5ghz.channels = sdr_channels_5ghz;
	priv->band_5ghz.n_channels = ARRAY_SIZE(sdr_channels_5ghz);
	priv->band_5ghz.bitrates = sdr_rates_5ghz;
	priv->band_5ghz.n_bitrates = ARRAY_SIZE(sdr_rates_5ghz);
	priv->band_5ghz.ht_cap.ht_supported = true;
	priv->band_5ghz.ht_cap.cap |= NL80211_CHAN_HT40PLUS;
	priv->band_5ghz.ht_cap.cap |= IEEE80211_HT_CAP_SUP_WIDTH_20_40;
	memset(&priv->band_5ghz.ht_cap.mcs, 0, sizeof(priv->band_5ghz.ht_cap.mcs));
	priv->band_5ghz.ht_cap.mcs.rx_mask[0] = 0xff;
	priv->band_5ghz.ht_cap.mcs.tx_params = IEEE80211_HT_MCS_TX_DEFINED;
}

static int sdr_probe(struct platform_device *pdev)
{
	struct ieee80211_hw *hw;
	struct sdr_priv *priv;
	u32 rand_val;
	u8 mac_addr[ETH_ALEN];
	int ret;

	selfnet_chrpriv->chrdev_name = selfnet_device_name;
	selfnet_chrpriv->minor_num = minor_num;
	selfnet_chrpriv->num_devices = 1;

	ret = selfnet_chrdev_init(selfnet_chrpriv);
	if (ret < 0)
	{
		printk("Initialize the character device for the module ERROR.!\n");
		return ret;
	}

	hw = ieee80211_alloc_hw(sizeof(*priv), &sdr_ops);
	if (!hw)
	{
		ret = -ENOMEM;
		goto err_chrdev;
	}

	priv = hw->priv;
	memset(priv, 0, sizeof(*priv));
	priv->hw = hw;
	priv->modulate_mode = 3;
	priv->atten_db = 30000;
	priv->frame_length = 364;
	priv->freq_offset = 0;
	priv->rssi_half_db_offset = 165;
	priv->user_set_sifs_time = 0;
	priv->wave_type_global = 0;
	priv->manual_set_queue = 0;
	priv->fpga_tx_pkt_need_ack = 1;
	priv->set_max_retrans = 5;
	priv->send_beacon_flag = true;
	priv->use_short_slot = false;
	priv->band_cfg = 0;
	spin_lock_init(&priv->lock);
	INIT_DELAYED_WORK(&priv->txq_recover_work, sdr_txq_recover_workfn);

	hw->max_rates = 1;
	hw->queues = SDR_NUM_TXQ;
	hw->vif_data_size = sizeof(struct sdr_vif);
	hw->wiphy->interface_modes = BIT(NL80211_IFTYPE_MONITOR) |
								 BIT(NL80211_IFTYPE_P2P_GO) |
								 BIT(NL80211_IFTYPE_P2P_CLIENT) |
								 BIT(NL80211_IFTYPE_AP) |
								 BIT(NL80211_IFTYPE_STATION) |
								 BIT(NL80211_IFTYPE_ADHOC) |
								 BIT(NL80211_IFTYPE_MESH_POINT) |
								 BIT(NL80211_IFTYPE_OCB);
	hw->wiphy->iface_combinations = &sdr_if_comb;
	hw->wiphy->n_iface_combinations = 1;
	hw->wiphy->available_antennas_tx = 1;
	hw->wiphy->available_antennas_rx = 1;
	hw->wiphy->bands[NL80211_BAND_2GHZ] = &priv->band_2ghz;
	hw->wiphy->bands[NL80211_BAND_5GHZ] = &priv->band_5ghz;
	hw->wiphy->regulatory_flags = (REGULATORY_STRICT_REG | REGULATORY_CUSTOM_REG);
	sdr_setup_bands(priv);
	SET_IEEE80211_DEV(hw, &pdev->dev);

	ieee80211_hw_set(hw, SUPPORTS_HT_CCK_RATES);
	ieee80211_hw_set(hw, RX_INCLUDES_FCS);
	ieee80211_hw_set(hw, BEACON_TX_STATUS);
	ieee80211_hw_set(hw, REPORTS_TX_ACK_STATUS);
	ieee80211_hw_set(hw, SIGNAL_DBM);
	wiphy_ext_feature_set(hw->wiphy, NL80211_EXT_FEATURE_CQM_RSSI_LIST);

	get_random_bytes(&rand_val, sizeof(rand_val));
	rand_val %= 250;
	mac_addr[0] = 0x66;
	mac_addr[1] = 0x55;
	mac_addr[2] = 0x44;
	mac_addr[3] = 0x33;
	mac_addr[4] = 0x22;
	mac_addr[5] = rand_val + 1;
	if (!is_valid_ether_addr(mac_addr))
		eth_random_addr(mac_addr);
	SET_IEEE80211_PERM_ADDR(hw, mac_addr);

	ret = ieee80211_register_hw(hw);
	if (ret < 0)
	{
		ieee80211_free_hw(hw);
		goto err_chrdev;
	}

	platform_set_drvdata(pdev, hw);

	/* rfkill */
	priv->rfkill_off = true;
	wiphy_rfkill_set_hw_state(hw->wiphy, !priv->rfkill_off);
	wiphy_rfkill_start_polling(hw->wiphy);

	dev_info(&pdev->dev, SDR_BH_NAME " amp wifi driver loaded\n");
	return 0;

err_chrdev:
	selfnet_chrdev_deinit(selfnet_chrpriv);
	return ret;
}

static int sdr_remove(struct platform_device *pdev)
{
	struct ieee80211_hw *hw = platform_get_drvdata(pdev);
	struct sdr_priv *priv;

	if (!hw)
		return 0;

	priv = hw->priv;
	wiphy_rfkill_stop_polling(hw->wiphy);
	cancel_delayed_work_sync(&priv->txq_recover_work);
	amp_ipc_register_rx_notify(NULL, NULL);
        amp_ipc_register_tx_done_notify(NULL, NULL);
	ieee80211_unregister_hw(hw);
	ieee80211_free_hw(hw);
	platform_set_drvdata(pdev, NULL);
	selfnet_chrdev_deinit(selfnet_chrpriv);
	return 0;
}

static const struct of_device_id sdr_of_match[] = {
	{.compatible = "xlnx,sdr-bh-1.0"},
	{}};
MODULE_DEVICE_TABLE(of, sdr_of_match);

static struct platform_driver sdr_platform_driver = {
	.probe = sdr_probe,
	.remove = sdr_remove,
	.driver = {
		.name = SDR_BH_NAME,
		.of_match_table = of_match_ptr(sdr_of_match),
	},
};

module_platform_driver(sdr_platform_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("selfnet");
MODULE_DESCRIPTION("SDR WiFi mac80211 IPC-only driver");



