#ifndef PLATFORM_H
#define PLATFORM_H

#ifdef __KERNEL__
#include <linux/types.h>
typedef unsigned long uintptr_t;
#else
#include <stdint.h>
typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#endif //__KERNEL__

////////////////////////////////
// 编译时检查宏           //
////////////////////////////////
#define IS_POWER_OF_2(x) (((x) != 0) && (((x) & ((x) - 1)) == 0))
#define BUILD_CHECK_NOT_POWER_OF_2(n) \
    ((void)sizeof(char[1 - 2 * !IS_POWER_OF_2(n)]))
#define BUILD_CHECK_OCM_MAP_SIZE() \
    ((void)sizeof(char[1 - 2 * (sizeof(struct amp_ocm_map) > 0xFE00)]))

////////////////////////////////
// helper           //
////////////////////////////////
#define QUICK_MOD(value, mod) ((value) & (mod - 1))
#define CACHELINE_SIZE 32
#define DMA_ALIGNED_SIZE 64
#define CACHELINE_PAD(struct_size) (CACHELINE_SIZE - ((struct_size) % CACHELINE_SIZE)) % CACHELINE_SIZE
#define ALIGN_UP(x, align) (((x) + (align) - 1) & ~((align) - 1))

#endif // PLATFORM_H
