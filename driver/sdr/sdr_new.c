#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/random.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <asm/unaligned.h>
#include <net/mac80211.h>
#include <linux/ioctl.h>
#include <linux/device.h>
#include <linux/cdev.h>

#include "amp_ipc_export.h"

#define SDR_BH_NAME "sdr_bh_new"
#define SDR_MAX_VIF 4
#define SDR_NUM_TXQ 4
#define SDR_TXQ_RECOVER_MS 2
#define SDR_TXQ_BACKPRESSURE_THRESHOLD 16
#define SDR_RX_NOTIFY_BUDGET 64
#define SDR_LEGACY_PHY_HDR_LEN 16

#define LEN_CONFIG_REG 8
#define LEN_PHY_HEADER 16
#define LEN_PHY_CRC 4

#define MAX_PHY_TX_SN 2047
#define SDR_DEFAULT_MODULATE_MODE 3

#define IOCTL_CMD_MCS 1
#define IOCTL_CMD_FPGA_NEED_WAIT_ACK 21
#define IOCTL_CMD_SET_MAX_RETRANS 23
#define IOCTL_CMD_MANUAL_SET_QUEUE 24

static const u8 wifi_rate_table_mapping[24] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	10, 8, 6, 4, 11, 9, 7, 5,
	0, 1, 2, 3, 4, 5, 6, 7,
};

static const u8 wifi_mcs_table_11b_force_up[16] = {
	11, 11, 11, 11, 11, 15, 10, 14,
	9, 13, 8, 12, 0, 0, 0, 0,
};

static const u8 wifi_mcs_table[9] = {0, 11, 15, 10, 14, 9, 13, 8, 12};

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

#define CHAN2G(_ch, _freq, _flags) { \
	.band = NL80211_BAND_2GHZ,       \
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

struct sdr_vif {
	int idx;
	struct ieee80211_hw *hw;
};

struct sdr_priv {
	struct ieee80211_hw *hw;
	struct ieee80211_vif *vif[SDR_MAX_VIF];
	struct delayed_work txq_recover_work;
	spinlock_t lock;
	bool started;
	bool txq_stopped[SDR_NUM_TXQ];
	u32 txq_fail_budget[SDR_NUM_TXQ];
	u16 phy_tx_sn[SDR_NUM_TXQ];
	u16 seqno;
	int modulate_mode;
	u8 manual_set_queue;
	u8 fpga_tx_pkt_need_ack;
	u8 set_max_retrans;
	bool rfkill_off;
	int rssi_half_db_offset;
	struct ieee80211_supported_band band_2ghz;
};

struct sdr_chrdev {
	int num_devices;
	unsigned int minor_num;
	dev_t dev_num;
	char *chrdev_name;
	struct device *device;
	struct class *dev_class;
	struct cdev chrdev;
};

static char *sdr_device_name = "selfnet_device_new";
static struct sdr_chrdev sdr_chr_dev;
static struct sdr_priv *g_sdr_priv;

static void sdr_tx(struct ieee80211_hw *hw,
			       struct ieee80211_tx_control *control,
			       struct sk_buff *skb);

static long sdr_ioctl_ctrl(struct sdr_priv *priv,
			   unsigned int cmd,
			   unsigned long arg)
{
	switch (cmd) {
	case IOCTL_CMD_MCS:
		priv->modulate_mode = (int)arg;
		return 0;
	case IOCTL_CMD_FPGA_NEED_WAIT_ACK:
		priv->fpga_tx_pkt_need_ack = (u8)arg;
		return 0;
	case IOCTL_CMD_SET_MAX_RETRANS:
		priv->set_max_retrans = (u8)arg;
		return 0;
	case IOCTL_CMD_MANUAL_SET_QUEUE:
		priv->manual_set_queue = (u8)arg;
		return 0;
	default:
		return -EINVAL;
	}
}

static int sdr_ctrl_open(struct inode *inode, struct file *file)
{
	(void)inode;
	file->private_data = g_sdr_priv;
	return 0;
}

static long sdr_ctrl_unlocked_ioctl(struct file *file,
					unsigned int cmd,
					unsigned long arg)
{
	struct sdr_priv *priv = file->private_data;

	if (!priv)
		return -ENODEV;
	return sdr_ioctl_ctrl(priv, cmd, arg);
}

static const struct file_operations sdr_ctrl_fops = {
	.owner = THIS_MODULE,
	.open = sdr_ctrl_open,
	.unlocked_ioctl = sdr_ctrl_unlocked_ioctl,
};

static int sdr_chrdev_init(struct sdr_chrdev *dev)
{
	int rc;

	rc = alloc_chrdev_region(&dev->dev_num, dev->minor_num, dev->num_devices,
				 dev->chrdev_name);
	if (rc < 0)
		return rc;

	dev->dev_class = class_create(THIS_MODULE, dev->chrdev_name);
	if (IS_ERR(dev->dev_class)) {
		rc = PTR_ERR(dev->dev_class);
		goto err_chrdev_region;
	}

	dev->device = device_create(dev->dev_class, NULL, dev->dev_num, NULL,
				    dev->chrdev_name);
	if (IS_ERR(dev->device)) {
		rc = PTR_ERR(dev->device);
		goto err_class;
	}

	cdev_init(&dev->chrdev, &sdr_ctrl_fops);
	rc = cdev_add(&dev->chrdev, dev->dev_num, dev->num_devices);
	if (rc < 0)
		goto err_device;

	return 0;

err_device:
	device_destroy(dev->dev_class, dev->dev_num);
err_class:
	class_destroy(dev->dev_class);
err_chrdev_region:
	unregister_chrdev_region(dev->dev_num, dev->num_devices);
	return rc;
}

static void sdr_chrdev_deinit(struct sdr_chrdev *dev)
{
	cdev_del(&dev->chrdev);
	device_destroy(dev->dev_class, dev->dev_num);
	class_destroy(dev->dev_class);
	unregister_chrdev_region(dev->dev_num, dev->num_devices);
}

static u32 sdr_gen_parity(u32 value)
{
	value ^= value >> 1;
	value ^= value >> 2;
	value = (value & 0x11111111U) * 0x11111111U;
	return (value >> 28) & 1;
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

static void sdr_prepare_config_reg(u32 rts_cts_reg_config,
				       u32 dma_reg_config,
				       u8 *bytes)
{
	memset(bytes, 0, LEN_CONFIG_REG);
	memcpy(bytes, &dma_reg_config, sizeof(dma_reg_config));
	memcpy(bytes + 4, &rts_cts_reg_config, sizeof(rts_cts_reg_config));
}

static void sdr_try_wake_queues(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;
	unsigned long irq_flags;
	int q;

	spin_lock_irqsave(&priv->lock, irq_flags);
	for (q = 0; q < SDR_NUM_TXQ; q++) {
		if (!priv->txq_stopped[q])
			continue;
		if (priv->txq_fail_budget[q] > 0)
			priv->txq_fail_budget[q]--;
		if (priv->txq_fail_budget[q] == 0) {
			priv->txq_stopped[q] = false;
			ieee80211_wake_queue(hw, q);
		}
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);
}

static void sdr_txq_recover_workfn(struct work_struct *work)
{
	struct sdr_priv *priv =
		container_of(to_delayed_work(work), struct sdr_priv, txq_recover_work);
	struct ieee80211_hw *hw = priv->hw;
	bool has_pending = false;
	int q;

	if (!hw)
		return;

	sdr_try_wake_queues(hw);

	for (q = 0; q < SDR_NUM_TXQ; q++) {
		if (priv->txq_stopped[q]) {
			has_pending = true;
			break;
		}
	}

	if (has_pending)
		schedule_delayed_work(&priv->txq_recover_work,
				      msecs_to_jiffies(SDR_TXQ_RECOVER_MS));
}

static void sdr_fill_default_rx_status(struct ieee80211_hw *hw,
					   struct ieee80211_rx_status *rxs)
{
	memset(rxs, 0, sizeof(*rxs));
	rxs->encoding = RX_ENC_LEGACY;
	rxs->bw = RATE_INFO_BW_20;
	rxs->signal = -45;
	rxs->rate_idx = 0;
	if (hw->conf.chandef.chan) {
		rxs->freq = hw->conf.chandef.chan->center_freq;
		rxs->band = hw->conf.chandef.chan->band;
	} else {
		rxs->freq = 2412;
		rxs->band = NL80211_BAND_2GHZ;
	}
}

static bool sdr_parse_legacy_hdr(struct ieee80211_hw *hw, u8 *buf,
				     u32 total_len,
				     struct ieee80211_rx_status *rxs,
				     u32 *payload_offset,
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
	rxs->bw = RATE_INFO_BW_20;
	rxs->rate_idx = wifi_rate_table_mapping[rate_idx];
	rxs->signal = signal;
	rxs->mactime = ((u64)tsft_low) | (((u64)tsft_high) << 32);
	rxs->flag |= RX_FLAG_MACTIME_START;
	if ((fcs_sn & 0x80) == 0)
		rxs->flag |= RX_FLAG_FAILED_FCS_CRC;

	if (hw->conf.chandef.chan) {
		rxs->freq = hw->conf.chandef.chan->center_freq;
		rxs->band = hw->conf.chandef.chan->band;
	} else {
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
	amp_ipc_blk_t blk;
	int budget = SDR_RX_NOTIFY_BUDGET;

	while (budget-- > 0) {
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
		if (total_len == 0 || total_len > 8192) {
			amp_ipc_rx_release(blk);
			continue;
		}

		skb = dev_alloc_skb(total_len);
		if (!skb) {
			amp_ipc_rx_release(blk);
			continue;
		}

		buf = skb_put(skb, total_len);
		if (amp_ipc_rx_copyout(blk, buf, total_len, &actual_len) < 0 ||
		    actual_len != total_len) {
			dev_kfree_skb_any(skb);
			amp_ipc_rx_release(blk);
			continue;
		}
		amp_ipc_rx_release(blk);

		parsed = sdr_parse_legacy_hdr(hw, buf, total_len, &rxs,
						 &payload_offset, &payload_len);
		if (parsed) {
			skb_pull(skb, payload_offset);
			skb_trim(skb, payload_len);
		} else {
			sdr_fill_default_rx_status(hw, &rxs);
		}

		memcpy(IEEE80211_SKB_RXCB(skb), &rxs, sizeof(rxs));
		ieee80211_rx_irqsafe(hw, skb);
	}
}

static void sdr_tx_complete(struct ieee80211_hw *hw,
				struct sk_buff *skb,
				bool acked)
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
	if (!priv->txq_stopped[qidx]) {
		priv->txq_stopped[qidx] = true;
		priv->txq_fail_budget[qidx] = SDR_TXQ_BACKPRESSURE_THRESHOLD;
		ieee80211_stop_queue(hw, qidx);
		schedule_delayed_work(&priv->txq_recover_work,
				      msecs_to_jiffies(SDR_TXQ_RECOVER_MS));
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);
}

static void sdr_tx(struct ieee80211_hw *hw,
			       struct ieee80211_tx_control *control,
			       struct sk_buff *skb)
{
	struct sdr_priv *priv = hw->priv;
	struct ieee80211_tx_info *info;
	struct ieee80211_hdr *hdr;
	struct sk_buff *skb_new;
	amp_ipc_blk_t blk;
	u32 len_mac_pdu;
	u32 len_phy_packet;
	u32 num_phy_header_mac_symbol;
	u32 num_dma_byte;
	u32 num_byte_pad;
	u32 rts_cts_reg;
	u32 dma_reg;
	u16 frame_control;
	u16 cts_duration;
	u16 rc_flags;
	u8 retry_limit_hw_value;
	u8 rate_signal_value;
	u8 pkt_need_ack;
	u8 qidx;
	u8 queue_idx;
	u8 modulate_mode;
	u8 rts_cts_select;
	u8 cts_use_traffic_rate;
	u8 cts_rate_hw_value;
	u8 cts_rate_signal_value;
	bool use_cts_protect;
	int ret;

	(void)control;

	if (!priv->started || !amp_ipc_is_ready()) {
		ieee80211_free_txskb(hw, skb);
		return;
	}

	if (skb->data_len > 0) {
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

	modulate_mode = priv->modulate_mode;
	if (modulate_mode >= ARRAY_SIZE(wifi_mcs_table))
		modulate_mode = SDR_DEFAULT_MODULATE_MODE;

	if (skb_headroom(skb) < (LEN_CONFIG_REG + LEN_PHY_HEADER)) {
		skb_new = skb_realloc_headroom(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		if (!skb_new) {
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
	rate_signal_value = sdr_calc_phy_header_manual(modulate_mode,
						   len_mac_pdu + LEN_PHY_CRC,
						   skb->data);

	retry_limit_hw_value = priv->set_max_retrans & 0xF;
	pkt_need_ack = (info->flags & IEEE80211_TX_CTL_NO_ACK) ? 0 : 1;
	if (priv->fpga_tx_pkt_need_ack == 0)
		pkt_need_ack = 0;

	qidx = skb_get_queue_mapping(skb);
	if (qidx >= SDR_NUM_TXQ)
		qidx = 0;
	if (priv->manual_set_queue > 0 && priv->manual_set_queue <= SDR_NUM_TXQ)
		qidx = priv->manual_set_queue - 1;

	if (frame_control == 0x0080)
		queue_idx = 6;
	else
		queue_idx = qidx + 1;

	if (info->flags & IEEE80211_TX_CTL_ASSIGN_SEQ) {
		if (info->flags & IEEE80211_TX_CTL_FIRST_FRAGMENT)
			priv->seqno += 0x10;
		hdr->seq_ctrl &= cpu_to_le16(IEEE80211_SCTL_FRAG);
		hdr->seq_ctrl |= cpu_to_le16(priv->seqno);
	}

	rc_flags = info->control.rates[0].flags;
	use_cts_protect = ((rc_flags & IEEE80211_TX_RC_USE_CTS_PROTECT) != 0);
	rts_cts_select = 0;
	cts_use_traffic_rate = 0;
	cts_duration = 0;
	cts_rate_hw_value = 4;
	cts_rate_signal_value = wifi_mcs_table_11b_force_up[cts_rate_hw_value];

	if (use_cts_protect) {
		const struct ieee80211_rate *cts_rate;

		cts_rate = ieee80211_get_rts_cts_rate(hw, info);
		rts_cts_select = 1;
		if (cts_rate)
			cts_rate_hw_value = cts_rate->hw_value;
		cts_duration = le16_to_cpu(ieee80211_ctstoself_duration(hw,
							      info->control.vif,
							      len_mac_pdu,
							      info));
	}

	rts_cts_reg = (((rts_cts_select & 0x3) << 30) |
		       ((cts_use_traffic_rate & 0x1) << 29) |
		       ((0 & 0x1) << 24) |
		       ((cts_duration & 0xFFFF) << 8) |
		       ((cts_rate_signal_value & 0xF) << 4) |
		       (rate_signal_value & 0xF));
	dma_reg = (((((priv->phy_tx_sn[qidx] << 3) | queue_idx) << 18) |
		    ((retry_limit_hw_value & 0xF) << 14) |
		    ((pkt_need_ack & 0x1) << 13) |
		    (num_phy_header_mac_symbol & 0x1FFF)));

	sdr_prepare_config_reg(rts_cts_reg, dma_reg, skb->data);

	if (num_byte_pad > 0) {
		if (skb_tailroom(skb) < num_byte_pad) {
			skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
			ieee80211_free_txskb(hw, skb);
			return;
		}
		memset(skb_put(skb, num_byte_pad), 0, num_byte_pad);
	}

	priv->phy_tx_sn[qidx] = (priv->phy_tx_sn[qidx] + 1) & MAX_PHY_TX_SN;

	blk = amp_ipc_tx_alloc(0);
	if (blk == AMP_IPC_INVALID_BLK) {
		sdr_mark_queue_backpressure(hw, qidx);
		skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		ieee80211_free_txskb(hw, skb);
		return;
	}

	ret = amp_ipc_tx_copyin(blk, skb->data, skb->len);
	if (ret < 0) {
		amp_ipc_tx_release(blk);
		skb_pull(skb, LEN_CONFIG_REG + LEN_PHY_HEADER);
		ieee80211_free_txskb(hw, skb);
		return;
	}

	ret = amp_ipc_tx_submit(blk);
	if (ret < 0) {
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
	for (i = 0; i < SDR_MAX_VIF; i++)
		priv->vif[i] = NULL;
	cancel_delayed_work_sync(&priv->txq_recover_work);
}

static int sdr_add_interface(struct ieee80211_hw *hw, struct ieee80211_vif *vif)
{
	struct sdr_priv *priv = hw->priv;
	struct sdr_vif *vif_priv = (struct sdr_vif *)&vif->drv_priv;
	unsigned long irq_flags;
	int i;

	switch (vif->type) {
	case NL80211_IFTYPE_STATION:
	case NL80211_IFTYPE_MONITOR:
		break;
	default:
		return -EOPNOTSUPP;
	}

	spin_lock_irqsave(&priv->lock, irq_flags);
	for (i = 0; i < SDR_MAX_VIF; i++) {
		if (priv->vif[i] == NULL) {
			priv->vif[i] = vif;
			vif_priv->idx = i;
			vif_priv->hw = hw;
			spin_unlock_irqrestore(&priv->lock, irq_flags);
			return 0;
		}
	}
	spin_unlock_irqrestore(&priv->lock, irq_flags);

	return -ENOSPC;
}

static void sdr_remove_interface(struct ieee80211_hw *hw,
				     struct ieee80211_vif *vif)
{
	struct sdr_priv *priv = hw->priv;
	struct sdr_vif *vif_priv = (struct sdr_vif *)&vif->drv_priv;
	unsigned long irq_flags;

	if (vif_priv->idx < 0 || vif_priv->idx >= SDR_MAX_VIF)
		return;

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
	(void)hw;
	(void)vif;
	(void)info;
	(void)changed;
}

static int sdr_config(struct ieee80211_hw *hw, u32 changed)
{
	(void)hw;
	(void)changed;
	return 0;
}

static int sdr_conf_tx(struct ieee80211_hw *hw,
			   struct ieee80211_vif *vif,
			   u16 queue,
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
		*total_flags &= (FIF_ALLMULTI | FIF_FCSFAIL | FIF_PLCPFAIL |
				 FIF_BCN_PRBRESP_PROMISC | FIF_CONTROL |
				 FIF_OTHER_BSS | FIF_PSPOLL | FIF_PROBE_REQ);
}

static void sdr_rfkill_poll(struct ieee80211_hw *hw)
{
	struct sdr_priv *priv = hw->priv;

	if (unlikely(true != priv->rfkill_off)) {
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
	.bss_info_changed = sdr_bss_info_changed,
	.rfkill_poll = sdr_rfkill_poll,
};

static void sdr_setup_bands(struct sdr_priv *priv)
{
	priv->band_2ghz.band = NL80211_BAND_2GHZ;
	priv->band_2ghz.channels = sdr_channels_2ghz;
	priv->band_2ghz.n_channels = ARRAY_SIZE(sdr_channels_2ghz);
	priv->band_2ghz.bitrates = sdr_rates_2ghz;
	priv->band_2ghz.n_bitrates = ARRAY_SIZE(sdr_rates_2ghz);
	priv->band_2ghz.ht_cap.ht_supported = true;
	memset(&priv->band_2ghz.ht_cap.mcs, 0, sizeof(priv->band_2ghz.ht_cap.mcs));
	priv->band_2ghz.ht_cap.mcs.rx_mask[0] = 0xff;
	priv->band_2ghz.ht_cap.mcs.tx_params = IEEE80211_HT_MCS_TX_DEFINED;
}

static int sdr_probe(struct platform_device *pdev)
{
	struct ieee80211_hw *hw;
	struct sdr_priv *priv;
	u32 rand_val;
	u8 mac_addr[ETH_ALEN];
	int ret;

	sdr_chr_dev.chrdev_name = sdr_device_name;
	sdr_chr_dev.minor_num = 0;
	sdr_chr_dev.num_devices = 1;

	ret = sdr_chrdev_init(&sdr_chr_dev);
	if (ret < 0)
		return ret;

	hw = ieee80211_alloc_hw(sizeof(*priv), &sdr_ops);
	if (!hw) {
		ret = -ENOMEM;
		goto err_chrdev;
	}

	priv = hw->priv;
	memset(priv, 0, sizeof(*priv));
	priv->hw = hw;
	priv->modulate_mode = SDR_DEFAULT_MODULATE_MODE;
	priv->manual_set_queue = 0;
	priv->fpga_tx_pkt_need_ack = 1;
	priv->set_max_retrans = 5;
	priv->rfkill_off = true;
	priv->rssi_half_db_offset = 165;
	spin_lock_init(&priv->lock);
	INIT_DELAYED_WORK(&priv->txq_recover_work, sdr_txq_recover_workfn);
	g_sdr_priv = priv;

	hw->max_rates = 1;
	hw->queues = SDR_NUM_TXQ;
	hw->vif_data_size = sizeof(struct sdr_vif);
	hw->wiphy->interface_modes = BIT(NL80211_IFTYPE_STATION) |
				     BIT(NL80211_IFTYPE_MONITOR);
	hw->wiphy->available_antennas_tx = 1;
	hw->wiphy->available_antennas_rx = 1;
	hw->wiphy->bands[NL80211_BAND_2GHZ] = &priv->band_2ghz;
	hw->wiphy->regulatory_flags = (REGULATORY_STRICT_REG | REGULATORY_CUSTOM_REG);
	sdr_setup_bands(priv);
	SET_IEEE80211_DEV(hw, &pdev->dev);

	ieee80211_hw_set(hw, SUPPORTS_HT_CCK_RATES);
	ieee80211_hw_set(hw, RX_INCLUDES_FCS);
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
	if (ret < 0) {
		ieee80211_free_hw(hw);
		goto err_chrdev;
	}

	platform_set_drvdata(pdev, hw);
	wiphy_rfkill_set_hw_state(hw->wiphy, !priv->rfkill_off);
	wiphy_rfkill_start_polling(hw->wiphy);

	dev_info(&pdev->dev, SDR_BH_NAME " STA softmac loaded\n");
	return 0;

err_chrdev:
	g_sdr_priv = NULL;
	sdr_chrdev_deinit(&sdr_chr_dev);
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
	ieee80211_unregister_hw(hw);
	ieee80211_free_hw(hw);
	platform_set_drvdata(pdev, NULL);
	g_sdr_priv = NULL;
	sdr_chrdev_deinit(&sdr_chr_dev);
	return 0;
}

static const struct of_device_id sdr_of_match[] = {
	{ .compatible = "xlnx,sdr-bh-1.0" },
	{}
};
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
MODULE_DESCRIPTION("SDR STA softmac driver over AMP IPC");
