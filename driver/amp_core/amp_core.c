#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/kthread.h>
#include <linux/completion.h>
#include <linux/sched.h>
#include <linux/atomic.h>
#include <asm/outercache.h>

#ifdef CONFIG_DEBUG_FS
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#endif

#include "cmm_ocm.h"
#include "cmm_block.h"
#include "mb_constants.h"
#include "mailbox.h"
#include "../include/amp_ipc_export.h"

#define DRIVER_NAME "amp_core"
#define CHAR_DEV_NAME "amp_shm"

/*
 * 驱动描述�? */
struct amp_core_priv
{
    // 硬件资源
    struct amp_ocm_map *ocm;    // OCM 虚拟地址 (Uncached)
    void *ddr_base;             // DDR 池虚拟地址 (Cached, WB)
    phys_addr_t ddr_phys_base;  // DDR 池物理基地址
    void __iomem *mailbox_base; // Mailbox 基地址
    int mailbox_irq;            // Mailbox 中断�?
    // 字符设备相关
    dev_t dev_num;
    struct cdev cdev;
    struct class *cls;
    struct device *char_dev;

    // 网络设备相关
    struct net_device *ndev;
    struct napi_struct napi;

    // 统计与锁
    spinlock_t lock;

    // debugfs
    struct dentry *dbg_dir;
};

/* 全局指针，方�?ISR 或其他地方使�?(单例模式) */
static struct amp_core_priv *g_priv = NULL;

/* RX 到达通知回调（由外部模块�?sdr 通过 amp_ipc_register_rx_notify() 注册�?/
static void (*g_rx_notify_fn)(void *arg) = NULL;
static void *g_rx_notify_arg = NULL;`nstatic void (*g_tx_done_notify_fn)(void *arg, int blk_idx) = NULL;`nstatic void *g_tx_done_notify_arg = NULL;

////////////////////////////////
// block stack           //
////////////////////////////////
static int amp_blk_stack_pop(struct amp_blk_stack *blk_stack)
{
    atomic64_t *combined_index = (atomic64_t *)&blk_stack->combined_index;
    u64 old_combined, new_combined;
    u32 pos, counter, ret;
    if (blk_stack == NULL)
        return -EINVAL;

    do
    {
        old_combined = atomic64_read(combined_index);
        pos = GET_POS(old_combined);
        counter = GET_CTR(old_combined);

        if (pos == 0)
            return -EAGAIN;

        ret = blk_stack->stack[pos - 1];

        new_combined = COMBINED_VAL(pos - 1, counter + 1);

    } while (atomic64_cmpxchg(combined_index, old_combined, new_combined) != old_combined);

    return ret;
}

static int amp_blk_stack_push(struct amp_blk_stack *blk_stack, int blk_index)
{
    atomic64_t *combined_index = (atomic64_t *)&blk_stack->combined_index;
    u64 old_combined, new_combined;
    u32 pos, counter;
    if (blk_stack == NULL || blk_index == -1 || blk_index > blk_stack->capacity)
        return -EINVAL;

    do
    {
        old_combined = atomic64_read(combined_index);
        pos = GET_POS(old_combined);
        counter = GET_CTR(old_combined);

        if (pos >= blk_stack->capacity)
            return -ENOMEM;

        // 先把数据放进去（此时该位置是安全的，因为 pos 还没�?1，没人会来读这个位置�?        blk_stack->stack[pos] = blk_index;

        new_combined = COMBINED_VAL(pos + 1, counter + 1);

    } while (atomic64_cmpxchg(combined_index, old_combined, new_combined) != old_combined);

    return 0;
}

/**
 * @brief �?block stack 中原子地弹出一�?block 索引
 * @return block index on success, -1 on failure (stack empty)
 */
static ipc_block_handle_t raw_fetch_ipc_block(struct amp_blk_stack *bs)
{
    return amp_blk_stack_pop(bs);
}

/**
 * @brief 原子地将 block 索引推回 stack
 * @return 0 on success, -1 on failure (stack full)
 */
static int raw_free_ipc_block(struct amp_blk_stack *bs, ipc_block_handle_t index)
{
    if (index < 0 || index >= bs->capacity)
        return -1;

    return amp_blk_stack_push(bs, index);
}

/**
 * @brief �?block 索引映射为虚拟地址指针
 */
static void *map_blk_idx_to_ptr(ipc_block_handle_t index)
{
    struct amp_core_priv *priv = g_priv;
    if (!priv || index < 0 || index >= priv->ocm->blk_stack.capacity)
        return NULL;

    return (void *)((uintptr_t)priv->ddr_base + index * AMP_BLK_SZ);
}

/**
 * @brief 将虚拟地址指针映射�?block 索引
 */
static ipc_block_handle_t map_ptr_to_blk_idx(void *ptr)
{
    struct amp_core_priv *priv = g_priv;
    if (!priv || !ptr)
        return INVALID_BLOCK_HANDLE;

    return (ipc_block_handle_t)(((uintptr_t)ptr - (uintptr_t)priv->ddr_base) / priv->ocm->blk_stack.blk_size);
}

/**
 * @brief 获取 block header 指针
 */
static inline struct amp_blk_header *get_blk_header(ipc_block_handle_t index)
{
    return (struct amp_blk_header *)map_blk_idx_to_ptr(index);
}

/**
 * @brief 获取 block 数据区指针（基于 header 中的 offset�? */
static inline void *get_blk_data_ptr(ipc_block_handle_t index)
{
    struct amp_blk_header *hdr = get_blk_header(index);
    if (!hdr)
        return NULL;

    return (void *)((u8 *)hdr + hdr->offset);
}

/**
 * @brief 计算单个 block 的最大数据容�? */
static inline u32 get_blk_max_data_size(struct amp_blk_stack *bs)
{
    u32 data_offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
    return bs->blk_size - data_offset;
}

/**
 * @brief 验证 block �?magic number
 * @return 0 on valid, -1 on invalid
 */
static inline int validate_blk_magic(ipc_block_handle_t index)
{
    struct amp_blk_header *hdr = get_blk_header(index);
    if (!hdr)
        return -1;

    return (hdr->magic == BLOCK_MAGIC_NUMBER) ? 0 : -1;
}

/**
 * @brief 获取 block chain 的总数据长�? * @param head_index block chain �?head 索引
 * @return total data length in bytes
 */
static u32 ipc_block_get_total_len(ipc_block_handle_t head_index)
{
    struct amp_blk_header *hdr = get_blk_header(head_index);
    if (!hdr)
        return 0;

    return hdr->total_len;
}

/**
 * @brief 分配一个新�?block 并初始化�?chain head
 * @param bs block stack 指针
 * @param type block 类型
 * @param flags block 标志
 * @return block handle on success, INVALID_BLOCK_HANDLE on failure
 */
static ipc_block_handle_t fetch_ipc_block(struct amp_blk_stack *bs, u16 type, u16 flags)
{
    ipc_block_handle_t index;
    struct amp_blk_header *hdr;

    index = raw_fetch_ipc_block(bs);
    if (index < 0)
        return INVALID_BLOCK_HANDLE;

    if (validate_blk_magic(index) != 0)
    {
        // magic 损坏，尝试回�?block
        raw_free_ipc_block(bs, index);
        return INVALID_BLOCK_HANDLE;
    }

    hdr = get_blk_header(index);
    hdr->total_len = 0;
    hdr->current_offset = 0;
    hdr->data_len = 0;
    hdr->head_blk_index = index;
    hdr->next_blk_index = INVALID_BLOCK_HANDLE;
    hdr->offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
    hdr->flags = flags;
    hdr->type = type;
    hdr->owner_id = BLOCK_OWNER_CORE0;
    // magic 已存在，无需重新设置

    return index;
}

/**
 * @brief �?block chain 追加数据（自动扩展）
 * @param bs block stack 指针
 * @param head_index block chain �?head 索引
 * @param data 要追加的数据指针
 * @param length 数据长度
 * @return 0 on success, -1 on failure
 */
static int ipc_block_append_data(struct amp_blk_stack *bs, ipc_block_handle_t head_index,
                                 const void *data, u32 length)
{
    struct amp_blk_header *head_hdr;
    ipc_block_handle_t current_block;
    struct amp_blk_header *hdr;
    u32 remaining;
    const u8 *src;
    u32 max_data_size;
    ipc_block_handle_t new_index;
    struct amp_blk_header *new_hdr;
    u32 space_left;
    u32 to_copy;
    void *dst;

    if (!data || length == 0)
        return -1;

    if (validate_blk_magic(head_index) != 0)
        return -1;

    head_hdr = get_blk_header(head_index);
    current_block = head_index;
    hdr = head_hdr;

    while (hdr->next_blk_index != INVALID_BLOCK_HANDLE)
    {
        current_block = hdr->next_blk_index;
        hdr = get_blk_header(current_block);

        if (validate_blk_magic(current_block) != 0)
            return -1;
    }

    remaining = length;
    src = (const u8 *)data;
    max_data_size = get_blk_max_data_size(bs);

    while (remaining > 0)
    {
        space_left = max_data_size - hdr->data_len;

        if (space_left > 0)
        {
            to_copy = (remaining < space_left) ? remaining : space_left;
            dst = get_blk_data_ptr(current_block) + hdr->data_len;

            memcpy(dst, src, to_copy);

            hdr->data_len += to_copy;
            src += to_copy;
            remaining -= to_copy;
        }
        else
        {
            new_index = raw_fetch_ipc_block(bs);
            if (new_index < 0)
            {
                return -1;
            }

            if (validate_blk_magic(new_index) != 0)
            {
                raw_free_ipc_block(bs, new_index);
                return -1;
            }

            new_hdr = get_blk_header(new_index);
            new_hdr->total_len = 0;
            new_hdr->current_offset = 0;
            new_hdr->data_len = 0;
            new_hdr->head_blk_index = head_index;
            new_hdr->next_blk_index = INVALID_BLOCK_HANDLE;
            new_hdr->offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
            new_hdr->flags = head_hdr->flags;
            new_hdr->type = head_hdr->type;
            new_hdr->owner_id = BLOCK_OWNER_CORE0;

            hdr->next_blk_index = new_index;

            current_block = new_index;
            hdr = new_hdr;
        }
    }

    head_hdr->total_len += length;
    head_hdr->current_offset += length;

    return 0;
}

/**
 * @brief �?block chain 读取数据
 * @param head_index block chain �?head 索引
 * @param buf 目标缓冲�? * @param buf_size 缓冲区大�? * @param actual_len 实际读取的字节数（输出参数）
 * @return 实际读取的字节数 (>=0), -1 on error
 */
static int ipc_block_read_data(ipc_block_handle_t head_index, void *buf, u32 buf_size, u32 *actual_len)
{
    struct amp_blk_header *head_hdr;
    u32 total_len;
    u32 to_read;
    ipc_block_handle_t current_block;
    u8 *dst;
    u32 copied;
    struct amp_blk_header *hdr;
    void *src;
    u32 data_len;
    u32 remaining;
    u32 to_copy;

    if (!buf || !actual_len)
        return -1;

    if (validate_blk_magic(head_index) != 0)
    {
        *actual_len = 0;
        return -1;
    }

    head_hdr = get_blk_header(head_index);
    total_len = head_hdr->total_len;

    to_read = (total_len < buf_size) ? total_len : buf_size;

    current_block = head_index;
    dst = (u8 *)buf;
    copied = 0;

    while (current_block != INVALID_BLOCK_HANDLE && copied < to_read)
    {
        if (validate_blk_magic(current_block) != 0)
        {
            break;
        }

        hdr = get_blk_header(current_block);
        src = get_blk_data_ptr(current_block);
        data_len = hdr->data_len;

        remaining = to_read - copied;
        to_copy = (data_len < remaining) ? data_len : remaining;

        memcpy(dst, src, to_copy);

        dst += to_copy;
        copied += to_copy;

        current_block = hdr->next_blk_index;
    }

    *actual_len = copied;
    return copied;
}

static void amp_free_blk_chain(struct amp_core_priv *priv, int head_idx)
{
    int cur_idx = head_idx;
    while (cur_idx != -1 && cur_idx < priv->ocm->blk_stack.capacity)
    {
        struct amp_blk_header *header = map_blk_idx_to_ptr(cur_idx);
        int next_idx = header->next_blk_index;

        amp_blk_stack_push(&priv->ocm->blk_stack, cur_idx);

        cur_idx = next_idx;
    }
}

/**
 * @brief 释放整个 block chain
 * @param bs block stack 指针
 * @param head_index block chain �?head 索引
 * @return 0 on success, -1 on error
 */
static int free_ipc_block_chain(struct amp_blk_stack *bs, ipc_block_handle_t head_index)
{
    ipc_block_handle_t current_block;
    int freed_count;
    struct amp_blk_header *hdr;
    ipc_block_handle_t next;
    int ret;

    if (head_index < 0)
        return -1;

    current_block = head_index;
    freed_count = 0;

    while (current_block != INVALID_BLOCK_HANDLE)
    {
        hdr = get_blk_header(current_block);
        if (!hdr)
        {
            return -1;
        }

        next = hdr->next_blk_index;

        if (hdr->magic != BLOCK_MAGIC_NUMBER)
        {
            printk(KERN_WARNING "AMP: Corrupted block %d in chain, force freeing\n", current_block);
        }

        ret = raw_free_ipc_block(bs, current_block);
        if (ret != 0)
        {
            printk(KERN_WARNING "AMP: Failed to free block %d: %d\n", current_block, ret);
        }
        else
        {
            freed_count++;
        }

        current_block = next;

        // 检测环形链表（防止死循环）
        if (freed_count > bs->capacity)
        {
            return -1;
        }
    }

    return 0;
}

static int amp_blk_stack_init(struct amp_blk_stack *bs)
{
    int i;
    struct amp_blk_header *header;

    if (bs == NULL)
        return -1;

    bs->blk_size = AMP_BLK_SZ;
    bs->capacity = AMP_BLK_STACK_SZ;
    bs->combined_index = bs->blk_size;

    for (i = 0; i < bs->capacity; i++)
    {
        bs->stack[i] = i;
        header = get_blk_header(i);
        header->magic = BLOCK_MAGIC_NUMBER;
    }

    printk(KERN_INFO "AMP: block stack initialized, capacity %d\n", bs->capacity);

    return 0;
}

////////////////////////////////
// net ring           //
////////////////////////////////
static void amp_net_init_ring(struct amp_core_priv *priv)
{
    struct amp_net_ring *ring;
    int i;

    /* C0_net_ring: CORE1 -> CORE0 (RX) */
    ring = &priv->ocm->C0_net_ring;
    ring->head = 0;
    ring->tail = 0;
    ring->capacity = NUM_NBUF;
    for (i = 0; i < NUM_NBUF; i++)
        ring->pkts_idx[i] = i;

    /* C1_net_ring: CORE0 -> CORE1 (TX) */
    ring = &priv->ocm->C1_net_ring;
    ring->head = 0;
    ring->tail = 0;
    ring->capacity = NUM_NBUF;
    for (i = 0; i < NUM_NBUF; i++)
        ring->pkts_idx[i] = i;

    printk(KERN_INFO "AMP: Ring buffers initialized (C0+C1). capacity %d\n",
           NUM_NBUF);
}

////////////////////////////////
// netdev           //
////////////////////////////////
static int amp_net_rx_poll(struct napi_struct *napi, int budget)
{
    struct amp_core_priv *priv;
    struct amp_net_ring *ring;
    int work_done;
    u32 head, tail;
    int pkt_idx;
    struct amp_blk_header *header;
    u32 len;
    struct sk_buff *skb;
    u32 actual_len;
    int read_ret;
    u8 *dst;

    priv = container_of(napi, struct amp_core_priv, napi);
    ring = &priv->ocm->C0_net_ring;
    work_done = 0;

    head = ring->head;
    tail = ring->tail;
    rmb();

    while (head != tail && work_done < budget)
    {
        pkt_idx = ring->pkts_idx[tail];
        header = get_blk_header(pkt_idx);

        if (!header)
        {
            printk(KERN_WARNING "AMP: Invalid packet index %d\n", pkt_idx);
            priv->ndev->stats.rx_errors++;
            tail = QUICK_MOD(tail + 1, NUM_NBUF);
            work_done++;
            continue;
        }

        rmb();
        len = ipc_block_get_total_len(pkt_idx);

        // 检查长度和类型
        if (len <= ETH_HLEN || len > AMP_MAX_PKT_LEN)
        {
            printk(KERN_WARNING "AMP: Invalid packet length %u\n", len);
            priv->ndev->stats.rx_errors++;
            goto next_pkt;
        }

        if (header->type != AMP_MSG_TYPE_PKT)
        {
            printk(KERN_WARNING "AMP: Invalid block type %u in chain\n", header->type);
            priv->ndev->stats.rx_errors++;
            goto next_pkt;
        }

        // IP header 对齐
        skb = netdev_alloc_skb(priv->ndev, len + NET_IP_ALIGN);
        if (likely(skb))
        {
            skb_reserve(skb, NET_IP_ALIGN);
            dst = skb_put(skb, len);

            read_ret = ipc_block_read_data(pkt_idx, dst, len, &actual_len);

            if (read_ret < 0)
            {
                printk(KERN_WARNING "AMP: Failed to read packet data, block index %d\n", pkt_idx);
                dev_kfree_skb(skb);
                priv->ndev->stats.rx_errors++;
            }
            else if (actual_len != len)
            {
                printk(KERN_WARNING "AMP: Packet length mismatch: expected %u, got %u\n", len, actual_len);
                dev_kfree_skb(skb);
                priv->ndev->stats.rx_errors++;
            }
            else
            {
                skb->protocol = eth_type_trans(skb, priv->ndev);
                netif_receive_skb(skb);

                priv->ndev->stats.rx_packets++;
                priv->ndev->stats.rx_bytes += len;
            }
        }
        else
        {
            // SKB 分配失败
            priv->ndev->stats.rx_dropped++;
        }

    next_pkt:

        amp_free_blk_chain(priv, pkt_idx);
        tail = QUICK_MOD(tail + 1, NUM_NBUF);
        work_done++;
    }

    wmb();
    ring->tail = tail;

    if (work_done < budget)
    {
        if (napi_complete_done(napi, work_done))
        {
            u32 recheck_head = ring->head;

            if (recheck_head != tail)
            {
                napi_schedule(napi);
            }
        }
    }

    return work_done;
}

static int amp_net_open(struct net_device *ndev)
{
    struct amp_core_priv *priv = g_priv;
    napi_enable(&priv->napi);
    netif_start_queue(ndev);
    napi_schedule(&priv->napi);
    printk(KERN_INFO "AMP: Net device opened\n");
    return 0;
}

/* ifconfig down */
static int amp_net_stop(struct net_device *ndev)
{
    struct amp_core_priv *priv = g_priv;
    netif_stop_queue(ndev);
    napi_disable(&priv->napi);
    return 0;
}

static netdev_tx_t amp_net_start_xmit(struct sk_buff *skb, struct net_device *ndev)
{
    /* 暂时不考虑发送功�?*/
#if 0
    struct amp_core_priv *priv = netdev_priv(ndev);
    struct amp_packets_buf __iomem *ring = &priv->ocm->pkt_ring;
    u32 head, tail, next_head;
    u32 offset;

    // 1. 获取当前 Ring 指针
    // 注意：在正常架构中，Linux 只读 Head，只�?Tail�?    // 但在这个测试中，Linux 既充当消费�?RX)也充当生产�?TX/Core1)
    head = ioread32(&ring->head);
    tail = ioread32(&ring->tail);

    // 2. 检�?Ring 是否满了
    // 判满逻辑: (head + 1) % size == tail
    next_head = QUICK_MOD(head + 1, NUM_PBUF);
    if (next_head == tail)
    {
        // Ring 满了，通知内核停止队列，稍后重�?        netif_stop_queue(ndev);
        return NETDEV_TX_BUSY;
    }

    // 3. 获取当前 Head 对应�?DDR 偏移
    offset = ioread32(&ring->desc[head].offset);

    // 4. �?SKB 数据“发送”到 DDR (模拟 Core 1 �?DDR)
    // 注意：这里需要把数据写入 DDR，并 Flush Cache，让 NAPI 里的 Invalidate 能读�?    if (skb->len <= PACKET_BUFFER_SIZE)
    {
        memcpy(priv->ddr_base + offset, skb->data, skb->len);

        // Flush Cache (DMA_TO_DEVICE): 确保数据�?Cache 刷入 DDR
        dma_sync_single_for_device(ndev->dev.parent,
                                   priv->ddr_phys_base + offset,
                                   skb->len, DMA_TO_DEVICE);
    }

    // 5. 更新描述符长�?    iowrite32(skb->len, &ring->desc[head].size);

    // 6. 内存屏障：确保数据和描述符写完后，再更新 Head
    wmb();

    // 7. 更新 Head (模拟 Core 1 更新 Head)
    iowrite32(next_head, &ring->head);

    // 8. 触发 NAPI (模拟中断)
    // 正常情况�?PL �?ISR 信号，ISR �?napi_schedule�?    // 这里我们直接手动调度�?    napi_schedule(&priv->napi);
#endif
    // 9. 统计后释�?SKB
    ndev->stats.tx_packets++;
    ndev->stats.tx_bytes += skb->len;
    dev_kfree_skb(skb);

    return NETDEV_TX_OK;
}

static const struct net_device_ops amp_net_ops = {
    .ndo_open = amp_net_open,
    .ndo_stop = amp_net_stop,
    .ndo_start_xmit = amp_net_start_xmit,
    // .ndo_set_mac_address ... 可以后续添加
};

////////////////////////////////
// mailbox functions           //
////////////////////////////////

static int is_mailbox_full(void)
{
    int status = ioread32(g_priv->mailbox_base + MB_OFF_CORE1_STATUS);
    return status & 0x2;
}

static int is_mailbox_empty(void)
{
    int status = ioread32(g_priv->mailbox_base + MB_OFF_CORE0_STATUS);
    return status & 0x1;
}

static int mailbox_push(struct mailbox_event *mb_ev)
{
    if (is_mailbox_full())
        return -1;

    iowrite32(mb_ev->val_l, g_priv->mailbox_base + MB_OFF_CORE1_VAL_L);
    iowrite32(mb_ev->val_h, g_priv->mailbox_base + MB_OFF_CORE1_VAL_H);
    dsb();
    iowrite32(mb_ev->tag, g_priv->mailbox_base + MB_OFF_CORE1_TAG);
    return 0;
}
int mailbox_pop(struct mailbox_event *mb_ev)
{
    if (is_mailbox_empty())
        return -1;

    mb_ev->val_l = ioread32(g_priv->mailbox_base + MB_OFF_CORE0_VAL_L);
    mb_ev->val_h = ioread32(g_priv->mailbox_base + MB_OFF_CORE0_VAL_H);
    dsb();
    mb_ev->tag = ioread32(g_priv->mailbox_base + MB_OFF_CORE0_TAG);
    return 0;
}

static inline void mailbox_event_test(int val_l)
{
    pr_info("received MB_EVENT_TEST %d", val_l);
}

static irqreturn_t amp_mailbox_isr(int irq, void *dev_id)
{
    struct amp_core_priv *priv = dev_id;
    struct mailbox_event ev;
    int ret;

    while ((ret = mailbox_pop(&ev)) != -1)
    {
        switch (ev.tag)
        {
        case MB_EVENT_PKT_READY:
            if (g_rx_notify_fn)
                g_rx_notify_fn(g_rx_notify_arg);
            else
                napi_schedule(&priv->napi);
            break;
        case MB_EVENT_AMP_FREE:
            if (g_tx_done_notify_fn)
                g_tx_done_notify_fn(g_tx_done_notify_arg, ev.val_l);
            else
                amp_free_blk_chain(priv, ev.val_l);
            break;
        case MB_EVENT_TEST:
            mailbox_event_test(ev.val_l);
            break;
        default:
            printk(KERN_WARNING "AMP: Unknown mailbox tag 0x%x\n", ev.tag);
            break;
        }
    }
    irq_set_affinity return IRQ_HANDLED;
}

////////////////////////////////
// char dev           //
////////////////////////////////
static int amp_shm_open(struct inode *inode, struct file *file) { return 0; }

static ssize_t amp_shm_read(struct file *file, char __user *user_buf, size_t count, loff_t *ppos)
{
    struct amp_core_priv *priv = g_priv;
    struct amp_log_buf *log = &priv->ocm->log;
    u32 rd, wr;
    int copy_size, first_part;

    rd = log->rd_idx;
    wr = log->wr_idx;

    copy_size = QUICK_MOD((wr + LOG_BUF_SIZE - rd), LOG_BUF_SIZE);

    // 如果想要类似 'tail -f' 的效果，这里需要实现阻塞等�?(Wait Queue)�?    if (copy_size == 0)
        return 0;

    if (copy_size > count)
        copy_size = count;

    first_part = LOG_BUF_SIZE - rd;

    if (copy_size <= first_part)
    {
        if (copy_to_user(user_buf, (const void *)(log->buf + rd), copy_size))
            return -EFAULT;
    }
    else
    {
        if (copy_to_user(user_buf, (const void *)(log->buf + rd), first_part))
            return -EFAULT;
        if (copy_to_user(user_buf + first_part, (const void *)log->buf, copy_size - first_part))
            return -EFAULT;
    }

    log->rd_idx = QUICK_MOD(rd + copy_size, LOG_BUF_SIZE);
    return copy_size;
}

ssize_t amp_test_write(struct file *file, const char __user *user_buf, size_t size, loff_t *ppos)
{
    struct amp_core_priv *priv = g_priv;
    u32 cmd;
    char buf[32];
    size_t copy_len;
    int err;

    if (!priv)
        return -ENODEV;

    /* 兼容 echo 0xFE01xxxx > /dev/amp_shm 和直接写4字节二进�?*/
    copy_len = min(size, sizeof(buf) - 1);
    if (copy_from_user(buf, user_buf, copy_len))
        return -EFAULT;
    buf[copy_len] = '\0';

    err = kstrtouint(buf, 0, &cmd);
    if (err)
    {
        if (size < sizeof(cmd) || copy_from_user(&cmd, user_buf, sizeof(cmd)))
            return -EINVAL;
    }

    if ((cmd & 0xFFFF0000) == 0xFE010000)
    {
        struct mailbox_event ev = {
            .tag = MB_EVENT_TEST,
            .val_l = cmd & 0xFFFF,
            .val_h = 0};
        mailbox_push(&ev);
        return size;
    }

    if ((cmd & 0xFFFF0000) == 0xFE020000)
    {
        amp_blk_stack_init(&priv->ocm->blk_stack);
        return size;
    }

    return -EINVAL;
}

static struct file_operations char_fops = {
    .owner = THIS_MODULE,
    .open = amp_shm_open,
    .read = amp_shm_read,
    .write = amp_test_write};

////////////////////////////////
// debug file           //
////////////////////////////////
#ifdef CONFIG_DEBUG_FS
static int amp_debug_dump_show(struct seq_file *m, void *v)
{
    struct amp_core_priv *priv = m->private;
    int i;

    // 控制寄存�?    seq_printf(m, "=== AMP Control Registers ===\n");
    seq_printf(m, "magic:               0x%08x\n", priv->ocm->ctrl.magic);
    seq_printf(m, "version:             0x%08x\n", priv->ocm->ctrl.version);
    seq_printf(m, "heartbeat:           0x%08x\n", priv->ocm->ctrl.heartbeat);
    seq_printf(m, "ddr_pool_phys_addr:  0x%lx\n", priv->ocm->ctrl.ddr_pool_phys_addr);
    seq_printf(m, "ddr_pool_size:       0x%08x\n", priv->ocm->ctrl.ddr_pool_size);

    // 日志缓冲区指�?    seq_printf(m, "\n=== AMP Log Buffer ===\n");
    seq_printf(m, "wr_idx:              %u\n", priv->ocm->log.wr_idx);
    seq_printf(m, "rd_idx:              %u\n", priv->ocm->log.rd_idx);
    seq_printf(m, "buffer size:         %u\n", LOG_BUF_SIZE);

    // Block Stack 状�?    seq_printf(m, "\n=== AMP Block Stack ===\n");
    seq_printf(m, "capacity:            %u\n", priv->ocm->blk_stack.capacity);
    seq_printf(m, "blk_size:            %u\n", priv->ocm->blk_stack.blk_size);
    seq_printf(m, "combined_index:      0x%016llx\n", priv->ocm->blk_stack.combined_index);
    seq_printf(m, "  pos:               %u\n", (u32)GET_POS(priv->ocm->blk_stack.combined_index));
    seq_printf(m, "  counter:           %u\n", (u32)GET_CTR(priv->ocm->blk_stack.combined_index));

    seq_printf(m, "blk stack[%d], pos[%d], counter[%d]:\n", priv->ocm->blk_stack.capacity,
               (u32)GET_POS(priv->ocm->blk_stack.combined_index), (u32)GET_CTR(priv->ocm->blk_stack.combined_index));
    for (i = 0; i < priv->ocm->blk_stack.capacity; i++)
    {
        seq_printf(m, "%02x ", priv->ocm->blk_stack.stack[i]);
        if ((i & 0xf) == 0xf)
            seq_putc(m, '\n');
    }
    seq_putc(m, '\n');

    // Core0 网络环形缓冲�?    seq_printf(m, "\n=== Core0 Network Ring ===\n");
    seq_printf(m, "capacity:            %u\n", priv->ocm->C0_net_ring.capacity);
    seq_printf(m, "head:                %u\n", priv->ocm->C0_net_ring.head);
    seq_printf(m, "tail:                %u\n", priv->ocm->C0_net_ring.tail);

    // Core1 网络环形缓冲�?    seq_printf(m, "\n=== Core1 Network Ring ===\n");
    seq_printf(m, "capacity:            %u\n", priv->ocm->C1_net_ring.capacity);
    seq_printf(m, "head:                %u\n", priv->ocm->C1_net_ring.head);
    seq_printf(m, "tail:                %u\n", priv->ocm->C1_net_ring.tail);

    return 0;
}

static int amp_debug_dump_open(struct inode *inode, struct file *file)
{
    return single_open(file,
                       amp_debug_dump_show,
                       inode->i_private);
}

static const struct file_operations amp_debug_dump_fops = {
    .owner = THIS_MODULE,
    .open = amp_debug_dump_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

#endif // CONFIG_DEBUG_FS

static int __init amp_core_init(void)
{
    int ret;
    struct device_node *np_mem;
    struct resource res;
    struct amp_core_priv *priv;
    struct net_device *ndev;
    struct device_node *np_irq;
    static const char core0_mac_addr[6] = CORE0_MAC_ADDR;

    printk(KERN_INFO "AMP Core Driver: Initializing...\n");

    // 分配私有结构�?    priv = kzalloc(sizeof(struct amp_core_priv), GFP_KERNEL);
    if (!priv)
        return -ENOMEM;

    // 分配网络设备
    ndev = alloc_etherdev(0);
    if (!ndev)
    {
        kfree(priv);
        return -ENOMEM;
    }

    priv->ndev = ndev;
    spin_lock_init(&priv->lock);
    g_priv = priv;

    // 映射 DDR (Payload Pool)
    np_mem = of_find_node_by_path("/reserved-memory/buffer@20000000");
    if (!np_mem)
    {
        printk(KERN_ERR "AMP: Failed to find reserved memory\n");
        ret = -ENODEV;
        goto err_free_netdev;
    }
    ret = of_address_to_resource(np_mem, 0, &res);
    of_node_put(np_mem);
    if (ret)
        goto err_free_netdev;

    priv->ddr_phys_base = res.start;
    /* 这里的映射方式需要和裸机保持一�?*/
    priv->ddr_base = memremap(res.start, resource_size(&res), MEMREMAP_WB);
    if (!priv->ddr_base)
    {
        ret = -ENOMEM;
        goto err_free_netdev;
    }

    // 映射 OCM (Control / Desc)
    // 映射为MEMREMAP_WB�?SHAREABLE才能使用EXCLUSIVE MONITOR
    priv->ocm = memremap(OCM_BASE_ADDR, sizeof(struct amp_ocm_map), MEMREMAP_WB);
    if (!priv->ocm)
    {
        ret = -ENOMEM;
        goto err_unmap_ddr;
    }

    // 初始化字符设�?    ret = alloc_chrdev_region(&priv->dev_num, 0, 1, CHAR_DEV_NAME);
    if (ret < 0)
        goto err_unmap_ocm;

    cdev_init(&priv->cdev, &char_fops);
    priv->cdev.owner = THIS_MODULE;
    ret = cdev_add(&priv->cdev, priv->dev_num, 1);
    if (ret < 0)
        goto err_unregister_chrdev;

    priv->cls = class_create(THIS_MODULE, "amp_class");
    if (IS_ERR(priv->cls))
    {
        ret = PTR_ERR(priv->cls);
        goto err_del_cdev;
    }

    priv->char_dev = device_create(priv->cls, NULL, priv->dev_num, NULL, CHAR_DEV_NAME);
    if (IS_ERR(priv->char_dev))
    {
        ret = PTR_ERR(priv->char_dev);
        goto err_destroy_class;
    }

    // 创建 mailbox event�?    amp_blk_stack_init(&priv->ocm->blk_stack);

    // 配置网络设备
    ndev->netdev_ops = &amp_net_ops;
    // 设置随机 MAC 地址
    ether_addr_copy(ndev->dev_addr, core0_mac_addr);
    netif_napi_add(ndev, &priv->napi, amp_net_rx_poll, 64);

    ret = register_netdev(ndev);
    if (ret)
    {
        printk(KERN_ERR "AMP: Failed to register net device\n");
        goto err_napi_del;
    }

    // 初始�?Ring Buffer 描述�?(在注册网卡后�?
    amp_net_init_ring(priv);

    // 从设备树映射 testMailbox (通过 compatible 属性查�?
    np_irq = of_find_compatible_node(NULL, NULL, "xlnx,testMailbox-1.0");
    if (!np_irq)
    {
        printk(KERN_ERR "AMP: Failed to find testMailbox compatible node\n");
        ret = -ENODEV;
        goto err_unregister_netdev;
    }
    ret = of_address_to_resource(np_irq, 0, &res);
    if (ret)
    {
        printk(KERN_ERR "AMP: Failed to get testMailbox resource\n");
        of_node_put(np_irq);
        goto err_unregister_netdev;
    }
    priv->mailbox_base = ioremap(res.start, resource_size(&res));
    if (!priv->mailbox_base)
    {
        printk(KERN_ERR "AMP: Failed to map testMailbox\n");
        ret = -ENOMEM;
        of_node_put(np_irq);
        goto err_unregister_netdev;
    }
    printk(KERN_INFO "AMP: testMailbox mapped at 0x%x, capacity 0x%x\n", (u32)res.start, (u32)resource_size(&res));
    of_node_put(np_irq);

    // 注册 testMailbox 中断 (通过 compatible 属性查�?
    np_irq = of_find_compatible_node(NULL, NULL, "xlnx,testMailbox-1.0");
    if (!np_irq)
    {
        printk(KERN_ERR "AMP: Failed to find testMailbox compatible node for IRQ\n");
        ret = -ENODEV;
        goto err_unmap_mailbox;
    }

    priv->mailbox_irq = irq_of_parse_and_map(np_irq, 0);
    of_node_put(np_irq);

    if (priv->mailbox_irq == 0)
    {
        printk(KERN_ERR "AMP: Invalid mailbox IRQ\n");
        ret = -ENODEV;
        goto err_unmap_mailbox;
    }

    ret = request_irq(priv->mailbox_irq, amp_mailbox_isr,
                      0, // 让内核根�?DTS 决定触发方式
                      "testMailbox", priv);
    if (ret)
    {
        printk(KERN_ERR "AMP: Failed to request mailbox IRQ %d\n", priv->mailbox_irq);
        goto err_free_irq_map;
    }

    // 创建dump file，用于调�?#ifdef CONFIG_DEBUG_FS
    priv->dbg_dir = debugfs_create_dir("amp_core", NULL);

    if (!priv->dbg_dir)
        pr_warn("debugfs not available\n");
    else
        debugfs_create_file("dump", 0444,
                            priv->dbg_dir,
                            priv,
                            &amp_debug_dump_fops);
#endif
    printk(KERN_INFO "AMP: Registered testMailbox IRQ %d\n", priv->mailbox_irq);

    // 设置core 1环境
    priv->ocm->ctrl.ddr_pool_phys_addr = priv->ddr_phys_base;
    priv->ocm->ctrl.ddr_pool_size = priv->ocm->blk_stack.capacity * priv->ocm->blk_stack.blk_size;

    // 写入 Magic，通知 Core 1 启动
    priv->ocm->ctrl.magic = AMP_MAGIC_NUMBER;
    priv->ocm->ctrl.version = AMP_PROTOCOL_VERSION;

    printk(KERN_INFO "AMP: Core driver loaded. Netdev: %s, CharDev: /dev/%s\n",
           ndev->name, CHAR_DEV_NAME);
    return 0;

// 错误处理路径 - 按照资源分配的逆序释放
err_free_irq_map:
    irq_dispose_mapping(priv->mailbox_irq);
err_unmap_mailbox:
    iounmap(priv->mailbox_base);
err_unregister_netdev:
    unregister_netdev(priv->ndev);
err_napi_del:
    netif_napi_del(&priv->napi);
    device_destroy(priv->cls, priv->dev_num);
err_destroy_class:
    class_destroy(priv->cls);
err_del_cdev:
    cdev_del(&priv->cdev);
err_unregister_chrdev:
    unregister_chrdev_region(priv->dev_num, 1);
err_unmap_ocm:
    memunmap(priv->ocm);
err_unmap_ddr:
    memunmap(priv->ddr_base);
err_free_netdev:
    free_netdev(ndev);
    kfree(priv);
    g_priv = NULL;
    return ret;
}

static void __exit amp_core_exit(void)
{
    struct amp_core_priv *priv = g_priv;

    if (!priv)
        return;

    // 清除 Magic - 通知 Core 1 停止
    // 这里存在一个隐藏的BUG�?如果之后需要加上在这里复位�?的话，那么核1停止后，如果linux此时有发往
    // �?的数据，此时�?不存在，因此如果以后需要实现系统的软复位，需要添加挥手协议�?    priv->ocm->ctrl.magic = 0;

#ifdef CONFIG_DEBUG_FS
    if (priv->dbg_dir)
        debugfs_remove_recursive(priv->dbg_dir);
    priv->dbg_dir = NULL;
#endif

    // 注销 testMailbox 中断
    if (priv->mailbox_irq)
    {
        disable_irq(priv->mailbox_irq);
        free_irq(priv->mailbox_irq, priv);
        irq_dispose_mapping(priv->mailbox_irq);
    }

    if (priv->mailbox_base)
        iounmap(priv->mailbox_base);

    // 注销网络设备 (unregister_netdev 会停止网卡操�?
    unregister_netdev(priv->ndev);

    // 删除 NAPI (必须�?unregister_netdev 之后)
    netif_napi_del(&priv->napi);

    // 注销字符设备
    device_destroy(priv->cls, priv->dev_num);
    class_destroy(priv->cls);
    cdev_del(&priv->cdev);
    unregister_chrdev_region(priv->dev_num, 1);

    // 释放内存映射
    memunmap(priv->ocm);
    memunmap(priv->ddr_base);

    // 释放网络设备和私有结构体
    free_netdev(priv->ndev);

    // 必须最后做
    kfree(priv);
    g_priv = NULL;

    printk(KERN_INFO "AMP: Core driver unloaded\n");
}

/* ===== Public IPC API (for external kernel modules, e.g. sdr) ===== */

int amp_ipc_is_ready(void)
{
    return g_priv && g_priv->ocm &&
           (g_priv->ocm->ctrl.magic == AMP_MAGIC_NUMBER);
}
EXPORT_SYMBOL_GPL(amp_ipc_is_ready);

int amp_ipc_register_rx_notify(void (*notify_fn)(void *arg), void *arg)
{
    if (!g_priv)
        return -ENODEV;
    /* 注销时传�?NULL，amp_mailbox_isr 将回退�?napi_schedule */
    g_rx_notify_fn = notify_fn;
    g_rx_notify_arg = arg;
    return 0;
}
EXPORT_SYMBOL_GPL(amp_ipc_register_rx_notify);

amp_ipc_blk_t amp_ipc_rx_dequeue(void)
{
    struct amp_core_priv *priv = g_priv;
    struct amp_net_ring *ring;
    u32 head, tail;
    int pkt_idx;

    if (!priv)
        return AMP_IPC_INVALID_BLK;

    ring = &priv->ocm->C0_net_ring;
    rmb();
    head = ring->head;
    tail = ring->tail;

    if (head == tail)
        return AMP_IPC_INVALID_BLK;

    pkt_idx = ring->pkts_idx[tail];
    wmb();
    ring->tail = QUICK_MOD(tail + 1, NUM_NBUF);

    return (amp_ipc_blk_t)pkt_idx;
}
EXPORT_SYMBOL_GPL(amp_ipc_rx_dequeue);

u32 amp_ipc_rx_get_len(amp_ipc_blk_t head)
{
    if (!g_priv || head < 0)
        return 0;
    return ipc_block_get_total_len((ipc_block_handle_t)head);
}
EXPORT_SYMBOL_GPL(amp_ipc_rx_get_len);

int amp_ipc_rx_copyout(amp_ipc_blk_t head, void *buf, u32 buf_size,
                       u32 *actual_len)
{
    if (!g_priv || head < 0 || !buf || !actual_len)
        return -EINVAL;
    return ipc_block_read_data((ipc_block_handle_t)head, buf, buf_size,
                               actual_len);
}
EXPORT_SYMBOL_GPL(amp_ipc_rx_copyout);

void amp_ipc_rx_release(amp_ipc_blk_t head)
{
    if (!g_priv || head < 0)
        return;
    amp_free_blk_chain(g_priv, (ipc_block_handle_t)head);
}
EXPORT_SYMBOL_GPL(amp_ipc_rx_release);

/* ===== TX IPC API (Linux/CORE0 -> CORE1 via C1_net_ring) ===== */

amp_ipc_blk_t amp_ipc_tx_alloc(u16 flags)
{
    struct amp_core_priv *priv = g_priv;
    ipc_block_handle_t blk;

    if (!priv)
        return AMP_IPC_INVALID_BLK;

    blk = fetch_ipc_block(&priv->ocm->blk_stack, AMP_MSG_TYPE_PKT, flags);
    if (blk == INVALID_BLOCK_HANDLE)
        return AMP_IPC_INVALID_BLK;

    return (amp_ipc_blk_t)blk;
}
EXPORT_SYMBOL_GPL(amp_ipc_tx_alloc);

int amp_ipc_tx_copyin(amp_ipc_blk_t head, const void *buf, u32 buf_size)
{
    struct amp_core_priv *priv = g_priv;

    if (!priv || head < 0 || !buf || buf_size == 0)
        return -EINVAL;

    return ipc_block_append_data(&priv->ocm->blk_stack,
                                 (ipc_block_handle_t)head,
                                 buf, buf_size);
}
EXPORT_SYMBOL_GPL(amp_ipc_tx_copyin);

int amp_ipc_tx_submit(amp_ipc_blk_t head)
{
    struct amp_core_priv *priv = g_priv;
    struct amp_net_ring *ring;
    u32 h, next_h, t;
    struct mailbox_event ev;

    if (!priv || head < 0)
        return -EINVAL;

    ring = &priv->ocm->C1_net_ring;

    /* 入队：CORE0 �?head，CORE1 �?tail */
    h = ring->head;
    next_h = QUICK_MOD(h + 1, NUM_NBUF);
    rmb();
    t = ring->tail;

    if (next_h == t)
        return -ENOSPC; /* ring 满，调用方应 tx_release */

    ring->pkts_idx[h] = (u32)head;
    wmb();
    ring->head = next_h;
    wmb();

    /* 通过 mailbox 通知 CORE1 */
    ev.tag = MB_EVENT_TX_READY;
    ev.val_l = 0;
    ev.val_h = 0;
    if (mailbox_push(&ev) != 0)
        return -EIO; /* mailbox 满；block 已在 ring 中，CORE1 仍可消费 */

    return 0;
}
EXPORT_SYMBOL_GPL(amp_ipc_tx_submit);

void amp_ipc_tx_release(amp_ipc_blk_t head)
{
    if (!g_priv || head < 0)
        return;
    amp_free_blk_chain(g_priv, (ipc_block_handle_t)head);
}
EXPORT_SYMBOL_GPL(amp_ipc_tx_release);

module_init(amp_core_init);
module_exit(amp_core_exit);
MODULE_LICENSE("GPL");

