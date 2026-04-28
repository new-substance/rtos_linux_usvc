// 消息与块描述符定义
#ifndef CMM_BLOCK_H
#define CMM_BLOCK_H

#include "platform.h"
#include "cmm_ocm.h"

typedef int ipc_block_handle_t;
#define INVALID_BLOCK_HANDLE (-1)

enum AMP_MSG_TYPE
{
    AMP_MSG_TYPE_NONE = 0,
    AMP_MSG_TYPE_PKT,

    AMP_MSG_TYPE_MAX
};

#define BLOCK_OWNER_CORE0 0
#define BLOCK_OWNER_CORE1 1
#define BLOCK_MAGIC_NUMBER 0xBEEFBEEF

struct amp_blk_header
{
    u32 total_len;      // block chain长度
    u32 current_offset; // 内部使用，当前填充长度
    u32 data_len;       // 当前block的数据长度
    ipc_block_handle_t head_blk_index;
    ipc_block_handle_t next_blk_index;
    u16 offset; // 数据起始偏移（跳过 Header 和 Headroom）
    u16 flags;
    u16 type;
    u16 owner_id; // 所有权标志 (调试用)
    u32 magic;    // 块魔数 (用于校验块内存是否被非法覆盖)
};

#ifndef __KERNEL__
ipc_block_handle_t raw_fetch_ipc_block(struct amp_blk_stack *bs);
int raw_free_ipc_block(struct amp_blk_stack *bs, ipc_block_handle_t index);
void *map_blk_idx_to_ptr(ipc_block_handle_t index);
ipc_block_handle_t map_ptr_to_blk_idx(void *ptr);

u32 ipc_block_get_total_len(ipc_block_handle_t head_index);
ipc_block_handle_t fetch_ipc_block(struct amp_blk_stack *bs, u16 type, u16 flags);
int ipc_block_append_data(struct amp_blk_stack *bs, ipc_block_handle_t head_index,
                          const void *data, u32 length);
int ipc_block_read_data(ipc_block_handle_t head_index, void *buf, u32 buf_size, u32 *actual_len);
int free_ipc_block_chain(struct amp_blk_stack *bs, ipc_block_handle_t head_index);
#endif //__KERNEL__

#endif // CMM_BLOCK_H
