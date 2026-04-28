#include "stdatomic.h"
#include "cmm_ocm.h"
#include "xil_types.h"
#include "cmm_block.h"
#include <string.h>
#include <stdint.h>
#include "mailbox.h"
#include "amp_printf.h"
#include "amp_service.h"
#include "mb_constants.h"
#include "xpseudo_asm_gcc.h"

#define AMP_IPC_MAX_FRAME_LEN (8192)

static ipc_block_handle_t amp_blk_stack_pop(struct amp_blk_stack *blk_stack)
{
    atomic_ullong *combined_index = (atomic_ullong *)&blk_stack->combined_index;
    u64 old_combined, new_combined;
    u32 pos, counter;
    ipc_block_handle_t ret;
    do
    {
        old_combined = atomic_load(combined_index);
        pos = GET_POS(old_combined);
        counter = GET_CTR(old_combined);

        if (pos == 0)
            return INVALID_BLOCK_HANDLE;

        ret = blk_stack->stack[pos - 1];

        new_combined = COMBINED_VAL(pos - 1, counter + 1);

    } while (!atomic_compare_exchange_weak(combined_index, &old_combined, new_combined));
    return ret;
}

static int amp_blk_stack_push(struct amp_blk_stack *blk_stack, ipc_block_handle_t blk_index)
{
    atomic_ullong *combined_index = (atomic_ullong *)&blk_stack->combined_index;
    u64 old_combined, new_combined;
    u32 pos, counter;

    do
    {
        old_combined = atomic_load(combined_index);
        pos = GET_POS(old_combined);
        counter = GET_CTR(old_combined);

        if (pos >= blk_stack->capacity)
            return -1;

        blk_stack->stack[pos] = blk_index;

        new_combined = COMBINED_VAL(pos + 1, counter + 1);

    } while (!atomic_compare_exchange_weak(combined_index, &old_combined, new_combined));
    return 0;
}

void *map_idx_to_ptr(struct amp_ocm_map *ocm, ipc_block_handle_t index)
{
    if (!ocm)
        return NULL;
    return (void *)(ocm->ctrl.ddr_pool_phys_addr + index * ocm->blk_stack.blk_size);
}

ipc_block_handle_t map_ptr_to_idx(struct amp_ocm_map *ocm, void *ptr)
{
    if (!ocm)
        return INVALID_BLOCK_HANDLE;
    return (ipc_block_handle_t)(((uintptr_t)ptr - ocm->ctrl.ddr_pool_phys_addr) / ocm->blk_stack.blk_size);
}

/**
 * @brief 从 block stack 中原子地弹出一个 block 索引
 * @return block index on success, -1 on failure (stack empty)
 */
ipc_block_handle_t raw_fetch_ipc_block(struct amp_blk_stack *bs)
{
    return amp_blk_stack_pop(bs);
}

/**
 * @brief 原子地将 block 索引推回 stack
 * @return 0 on success, -1 on failure (stack full)
 */
int raw_free_ipc_block(struct amp_blk_stack *bs, ipc_block_handle_t index)
{
    if (index < 0 || index >= bs->capacity)
        return -1;

    return amp_blk_stack_push(bs, index);
}

/**
 * @brief 将 block 索引映射为物理地址指针
 */
void *map_blk_idx_to_ptr(ipc_block_handle_t index)
{
    if (index < 0 || index >= ocm->blk_stack.capacity)
        return NULL;

    return map_idx_to_ptr(ocm, index);
}

/**
 * @brief 将物理地址指针映射为 block 索引
 */
ipc_block_handle_t map_ptr_to_blk_idx(void *ptr)
{
    if (!ptr)
        return INVALID_BLOCK_HANDLE;

    return map_ptr_to_idx(ocm, ptr);
}

/**
 * @brief 获取 block header 指针
 */
static inline struct amp_blk_header *get_blk_header(ipc_block_handle_t index)
{
    return (struct amp_blk_header *)map_blk_idx_to_ptr(index);
}

/**
 * @brief 获取 block 数据区指针（基于 header 中的 offset）
 */
static inline void *get_blk_data_ptr(ipc_block_handle_t index)
{
    struct amp_blk_header *hdr = get_blk_header(index);
    if (!hdr)
        return NULL;

    return (void *)((u8 *)hdr + hdr->offset);
}

/**
 * @brief 计算单个 block 的最大数据容量
 */
static inline u32 get_blk_max_data_size(struct amp_blk_stack *bs)
{
    u32 data_offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
    return bs->blk_size - data_offset;
}

/**
 * @brief 验证 block 的 magic number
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
 * @brief 获取 block chain 的总数据长度
 * @param head_index block chain 的 head 索引
 * @return total data length in bytes
 */
u32 ipc_block_get_total_len(ipc_block_handle_t head_index)
{
    struct amp_blk_header *hdr = get_blk_header(head_index);
    if (!hdr)
        return 0;

    return hdr->total_len;
}

/**
 * @brief 分配一个新的 block 并初始化为 chain head
 * @param bs block stack 指针
 * @param type block 类型
 * @param flags block 标志
 * @return block handle on success, INVALID_BLOCK_HANDLE on failure
 */
ipc_block_handle_t fetch_ipc_block(struct amp_blk_stack *bs, u16 type, u16 flags)
{
    ipc_block_handle_t index = raw_fetch_ipc_block(bs);
    if (index < 0)
        return INVALID_BLOCK_HANDLE;

    if (validate_blk_magic(index) != 0)
    {
        // magic 损坏，尝试回收 block
        raw_free_ipc_block(bs, index);
        return INVALID_BLOCK_HANDLE;
    }

    struct amp_blk_header *hdr = get_blk_header(index);
    hdr->total_len = 0;
    hdr->current_offset = 0;
    hdr->data_len = 0;
    hdr->head_blk_index = index;
    hdr->next_blk_index = INVALID_BLOCK_HANDLE;
    hdr->offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
    hdr->flags = flags;
    hdr->type = type;
    hdr->owner_id = BLOCK_OWNER_CORE1;

    return index;
}

/**
 * @brief 向 block chain 追加数据（自动扩展）
 * @param bs block stack 指针
 * @param head_index block chain 的 head 索引
 * @param data 要追加的数据指针
 * @param length 数据长度
 * @return 0 on success, -1 on failure
 */
int ipc_block_append_data(struct amp_blk_stack *bs, ipc_block_handle_t head_index,
                          const void *data, u32 length)
{
    if (!data || length == 0)
        return -1;

    if (validate_blk_magic(head_index) != 0)
        return -1;

    struct amp_blk_header *head_hdr = get_blk_header(head_index);

    ipc_block_handle_t current = head_index;
    struct amp_blk_header *hdr = head_hdr;

    while (hdr->next_blk_index != INVALID_BLOCK_HANDLE)
    {
        current = hdr->next_blk_index;
        hdr = get_blk_header(current);

        if (validate_blk_magic(current) != 0)
            return -1;
    }

    u32 remaining = length;
    const u8 *src = (const u8 *)data;
    u32 max_data_size = get_blk_max_data_size(bs);

    while (remaining > 0)
    {
        u32 space_left = max_data_size - hdr->data_len;

        if (space_left > 0)
        {
            u32 to_copy = (remaining < space_left) ? remaining : space_left;
            void *dst = get_blk_data_ptr(current) + hdr->data_len;

            memcpy(dst, src, to_copy);

            hdr->data_len += to_copy;
            src += to_copy;
            remaining -= to_copy;
        }
        else
        {
            ipc_block_handle_t new_index = raw_fetch_ipc_block(bs);
            if (new_index < 0)
            {
                return -1;
            }

            if (validate_blk_magic(new_index) != 0)
            {
                raw_free_ipc_block(bs, new_index);
                return -1;
            }

            struct amp_blk_header *new_hdr = get_blk_header(new_index);
            new_hdr->total_len = 0;
            new_hdr->current_offset = 0;
            new_hdr->data_len = 0;
            new_hdr->head_blk_index = head_index;
            new_hdr->next_blk_index = INVALID_BLOCK_HANDLE;
            new_hdr->offset = ALIGN_UP(sizeof(struct amp_blk_header), DMA_ALIGNED_SIZE);
            new_hdr->flags = head_hdr->flags;
            new_hdr->type = head_hdr->type;
            new_hdr->owner_id = BLOCK_OWNER_CORE1;

            hdr->next_blk_index = new_index;

            current = new_index;
            hdr = new_hdr;
        }
    }

    head_hdr->total_len += length;
    head_hdr->current_offset += length;

    return 0;
}

/**
 * @brief 从 block chain 读取数据
 * @param head_index block chain 的 head 索引
 * @param buf 目标缓冲区
 * @param buf_size 缓冲区大小
 * @param actual_len 实际读取的字节数（输出参数）
 * @return 实际读取的字节数 (>=0), -1 on error
 */
int ipc_block_read_data(ipc_block_handle_t head_index, void *buf, u32 buf_size, u32 *actual_len)
{
    if (!buf || !actual_len)
        return -1;

    if (validate_blk_magic(head_index) != 0)
    {
        *actual_len = 0;
        return -1;
    }

    struct amp_blk_header *head_hdr = get_blk_header(head_index);
    u32 total_len = head_hdr->total_len;

    u32 to_read = (total_len < buf_size) ? total_len : buf_size;

    ipc_block_handle_t current = head_index;
    u8 *dst = (u8 *)buf;
    u32 copied = 0;

    while (current != INVALID_BLOCK_HANDLE && copied < to_read)
    {
        if (validate_blk_magic(current) != 0)
        {
            break;
        }

        struct amp_blk_header *hdr = get_blk_header(current);
        void *src = get_blk_data_ptr(current);
        u32 data_len = hdr->data_len;

        u32 remaining = to_read - copied;
        u32 to_copy = (data_len < remaining) ? data_len : remaining;

        memcpy(dst, src, to_copy);

        dst += to_copy;
        copied += to_copy;

        current = hdr->next_blk_index;
    }

    *actual_len = copied;
    return copied;
}

/**
 * @brief 释放整个 block chain
 * @param bs block stack 指针
 * @param head_index block chain 的 head 索引
 * @return 0 on success, -1 on error
 */
int free_ipc_block_chain(struct amp_blk_stack *bs, ipc_block_handle_t head_index)
{
    if (head_index < 0)
        return -1;

    ipc_block_handle_t current = head_index;
    int freed_count = 0;

    while (current != INVALID_BLOCK_HANDLE)
    {
        struct amp_blk_header *hdr = get_blk_header(current);
        if (!hdr)
        {
            return -1;
        }

        ipc_block_handle_t next = hdr->next_blk_index;

        if (hdr->magic != BLOCK_MAGIC_NUMBER)
        {
            amp_printf("Corrupted block %d in chain, force freeing\n", current);
        }

        int ret = raw_free_ipc_block(bs, current);
        if (ret != 0)
        {
            amp_printf("Failed to free block %d: %d\n", current, ret);
        }
        else
        {
            freed_count++;
        }

        current = next;

        // 检测环形链表（防止死循环）
        if (freed_count > bs->capacity)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief CORE1 -> CORE0: copy one frame into shared block pool and enqueue to C0 ring.
 * @param eth_frame Source frame pointer.
 * @param len Frame length in bytes.
 * @param flags IPC block flags.
 * @return 0 on success, negative on failure.
 * @note If ring enqueue succeeds but mailbox push fails, block is intentionally NOT freed.
 */
int amp_send_eth(const void *eth_frame, int len, u16 flags)
{
    int ret;
    int head;
    int tail;
    int next_head;
    struct amp_blk_stack *bs;
    volatile struct amp_net_ring *ring;
    ipc_block_handle_t block;
    struct mailbox_event ev;

    if (!ocm || !eth_frame)
        return -1;

    if (len <= 0 || len > AMP_IPC_MAX_FRAME_LEN)
        return -1;

    bs = &ocm->blk_stack;
    ring = &ocm->C0_net_ring;

    block = fetch_ipc_block(bs, AMP_MSG_TYPE_PKT, flags);
    if (block == INVALID_BLOCK_HANDLE)
    {
        return -1;
    }

    ret = ipc_block_append_data(bs, block, eth_frame, (u32)len);
    if (ret != 0)
    {
        free_ipc_block_chain(bs, block);
        return -1;
    }
    dsb();

    head = ring->head;
    next_head = QUICK_MOD(head + 1, NUM_NBUF);
    tail = ring->tail;
    if (next_head == tail)
    {
        free_ipc_block_chain(bs, block);
        return -1;
    }

    ring->pkts_idx[head] = (u32)block;
    dsb();
    ring->head = next_head;
    dsb();

    ev.tag = MB_EVENT_PKT_READY;
    ev.val_l = 0;
    ev.val_h = 0;
    if (mailbox_push(&ev) != 0)
    {
        // Ring is already committed, keep ownership transferred to CORE0 path.
        return -2;
    }

    return 0;
}
