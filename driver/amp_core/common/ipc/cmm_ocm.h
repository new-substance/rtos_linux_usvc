#ifndef CMM_OCM_H
#define CMM_OCM_H

#include "platform.h"

////////////////////////////////
// VERSION           //
////////////////////////////////
#define AMP_MAJOR_VERSION 0x0002
#define AMP_MINOR_VERSION 0x02
#define APP_VERSION 0x00
#define AMP_PROTOCOL_VERSION ((AMP_MAJOR_VERSION << 24) | (AMP_MINOR_VERSION << 8) | APP_VERSION)

#define AMP_MAGIC_NUMBER 0x414D505A // ASCII "AMPZ", 永远不要修改

////////////////////////////////
// OCM MEM           //
////////////////////////////////
#define OCM_BASE_ADDR 0xFFFF0000
#define OCM_LENGTH 0xFE00

////////////////////////////////
// OCM REG           //
////////////////////////////////
struct amp_ctrl_regs
{
    u32 magic;
    u32 version;

    u32 heartbeat; // 裸机定时写入

    /* DDR 共享内存池的物理基地址 (由Linux初始化填入) */
    uintptr_t ddr_pool_phys_addr;
    u32 ddr_pool_size;
};

////////////////////////////////
// Freelist stack           //
////////////////////////////////
#define AMP_BLK_STACK_SZ 2048
#define AMP_BLK_SZ 2048

// 添加计数标志防止ABA问题。
#define COMBINED_VAL(pos, counter) ((((u64)counter) << 32) | ((pos) & 0xFFFFFFFF))
#define GET_POS(val) ((val) & 0xFFFFFFFF)
#define GET_CTR(val) ((val) >> 32)

struct amp_blk_stack
{
    u32 capacity;
    u32 blk_size;
    u32 reserved; // 填充，确保下面的 combined 8字节对齐。 LDREXD/和LDREXD需要访问宽度对齐
    u64 combined_index __attribute__((aligned(8)));
    u32 stack[AMP_BLK_STACK_SZ];
};

////////////////////////////////
// 日志ringbuffer           //
////////////////////////////////
#define LOG_BUF_SIZE 4096

struct amp_log_buf
{
    volatile u32 wr_idx; // 写指针 (Core 1 只写)
    volatile u32 rd_idx; // 读指针 (Linux 只写)
    char buf[LOG_BUF_SIZE];
};

////////////////////////////////
// 数据包ringbuffer           //
////////////////////////////////

// 2048 * 8 = 16kB < 63KB(OCM大小)
#define NUM_NBUF 2048

// 单个网络包的最大长度（以太网标准）
#define AMP_MAX_PKT_LEN 1500

#define CORE0_MAC_ADDR {0x45, 0x11, 0xFF, 0x14, 0xFF, 0xFF}
#define CORE1_MAC_ADDR {0xEE, 0xEE, 0x11, 0xEE, 0x45, 0x14}

struct amp_net_ring
{
    u32 capacity;
    u32 head;
    u32 tail;
    u32 pkts_idx[NUM_NBUF];
};

////////////////////////////////
// 总体描述           //
////////////////////////////////
struct amp_ocm_map
{
    struct amp_ctrl_regs ctrl;
    u8 pad0[CACHELINE_PAD(sizeof(struct amp_ctrl_regs))];

    struct amp_log_buf log;
    u8 pad1[CACHELINE_PAD(sizeof(struct amp_log_buf))];

    struct amp_blk_stack blk_stack;
    u8 pad2[CACHELINE_PAD(sizeof(struct amp_blk_stack))];

    struct amp_net_ring C0_net_ring;
    u8 pad3[CACHELINE_PAD(sizeof(struct amp_net_ring))];

    struct amp_net_ring C1_net_ring;
    u8 pad4[CACHELINE_PAD(sizeof(struct amp_net_ring))];
};

/* 编译时检查 LOG_BUF_SIZE 和 NUM_NBUF 必须是2的幂，amp_ocm_map 大小小于 0xFE00 */
static inline void __amp_compile_time_checks(void)
{
    BUILD_CHECK_NOT_POWER_OF_2(LOG_BUF_SIZE);
    BUILD_CHECK_NOT_POWER_OF_2(NUM_NBUF);
    BUILD_CHECK_OCM_MAP_SIZE();
}

#endif // CMM_OCM_H
