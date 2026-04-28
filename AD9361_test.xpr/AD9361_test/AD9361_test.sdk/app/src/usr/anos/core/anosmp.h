//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-23 12:32:25
 * File Name: anosmp.h
 * Module Name: anosmp
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-23
 * ------------------
 * Description:
 * anos 内存管理,分管内存初始化,内存池初始化和描述等
 * 分配内存时,如果你不确定自己正在干什么,那么请严格遵守2次幂原则和对齐原则
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSMP_H_PROTECT
#define __ANOSMP_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "xemacps_bd.h"
#include "xaxidma_hw.h"
#include "xil_printf.h"
#include "amp_service.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
#ifdef DEBUG_LOCAL_LOG_OUTPUT
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#ifdef LOCAL_PRINTF
#undef LOCAL_PRINTF
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

    /*-------------------------------------------------------*\
                          mp Define
    \*-------------------------------------------------------*/

// 缓存行对齐,在A9(ZYNQ7000)内是32字节,在A53内是64字节
#define ANOS_CACHELINE_IN_BYTES 32U
// 在对齐的情况下,将字节数转为双字数
#define ANOS_BYTES_TO_DWORDS(x) (((x) % 4 == 0) ? ((x) / 4) : ((x) / 4 + 1))
// 在对齐的情况下,将字节数转为字数
#define ANOS_BYTES_TO_WORDS(x) (((x) % 2 == 0) ? ((x) / 2) : ((x) / 2 + 1))

    /**
     * @brief memory pool description (MPD)
     * @param m_baseAddr 内存基地址
     * @param m_highAddr 内存高地址
     * @param m_totalSize 内存大小
     *
     * @param m_blockPerSize 内存块大小
     * @param m_blockTotalNum 内存块总数
     * @param m_blockFreeNum 空闲内存块数目
     * @param mu_attributeCnt 属性观察器变量(调试用)
     *        - \b m_ratTxDMABDCnt RAT发送DMA BD计数
     *        - \b m_catTxDMABDCnt CAT发送DMA BD计数
     *        - \b m_rxDMABDCnt Rx接收DMA BD计数
     *        - \b m_ethBDCnt ETH BD计数
     *        - \b m_pbufCnt 网络数据包计数
     *        - \b m_pktdCnt 网络数据包描述符计数
     *        - \b m_nstadCnt 网络站点信息描述符计数
     * @note 内存池描述符
     */
    typedef struct anos_mpd
    {
        // nos_dl_list_t block_list; //m_memp_list

        // memory description
        uint8_t *m_baseAddr;
        uint8_t *m_highAddr;
        uint32_t m_totalSize; // In Byte

        uint32_t m_blockPerSize; // In Byte
        uint32_t m_blockTotalNum;
        uint32_t m_blockFreeNum;

        // memorey attribute watcher
        union
        {
            uint32_t m_ratTxDMABDCnt;
            uint32_t m_catTxDMABDCnt;
            uint32_t m_rxDMABDCnt;

            uint32_t m_ethBDCnt;
            uint32_t m_pbufCnt;
            uint32_t m_pktdCnt;
            uint32_t m_nstadCnt;
        } mu_attributeCnt;
    } anos_mpd_t;

/**
 * @brief ANOS网络传输时使用的最大BD数
 * @note 影响 RAT CAT RX 3个DMA
 */
#define ANOS_NET_BD_MAXNUM 128
#define ANOS_RAT_TX_DMA_BD_MAXNUM ANOS_NET_BD_MAXNUM
#define ANOS_RX_DMA_BD_MAXNUM ANOS_NET_BD_MAXNUM
#define ANOS_CAT_TX_DMA_BD_MAXNUM ANOS_NET_BD_MAXNUM

//* ANOS_SYSMP (255MB)
// 注意 ANOS_SYSMP_REGION_BASEADDR 和 ANOS_SYSMP_REGION_SIZE 要和链接器脚本对应
#define ANOS_SYSMP_REGION_BASEADDR 0x3C000000
#define ANOS_SYSMP_REGION_SIZE 0x4000000 // 255MB
#define ANOS_SYSMP_REGION_HIGHADDR (ANOS_SYSMP_REGION_BASEADDR + ANOS_SYSMP_REGION_SIZE - 1)

//*------------------------------------------------------------------------------------------
//* DMA Buffer Description (BD) Buffer [align 64Bytes]
// wireless
#define ANOS_RAT_TX_DMA_BD_BASEADDR (ANOS_SYSMP_REGION_BASEADDR)
#define ANOS_RAT_TX_DMA_BD_BUFFER_SIZE (XAXIDMA_BD_MINIMUM_ALIGNMENT * ANOS_RAT_TX_DMA_BD_MAXNUM)
#define ANOS_RAT_TX_DMA_BD_BUFFER_HIGHADDR (ANOS_RAT_TX_DMA_BD_BASEADDR + ANOS_RAT_TX_DMA_BD_BUFFER_SIZE - 1)

#define ANOS_RX_DMA_BD_BASEADDR (ANOS_RAT_TX_DMA_BD_BUFFER_HIGHADDR + 1)
#define ANOS_RX_DMA_BD_BUFFER_SIZE (XAXIDMA_BD_MINIMUM_ALIGNMENT * ANOS_RX_DMA_BD_MAXNUM)
#define ANOS_RX_DMA_BD_BUFFER_HIGHADDR (ANOS_RX_DMA_BD_BASEADDR + ANOS_RX_DMA_BD_BUFFER_SIZE - 1)

#define ANOS_CAT_TX_DMA_BD_BASEADDR (ANOS_RX_DMA_BD_BUFFER_HIGHADDR + 1)
#define ANOS_CAT_TX_DMA_BD_BUFFER_SIZE (XAXIDMA_BD_MINIMUM_ALIGNMENT * ANOS_CAT_TX_DMA_BD_MAXNUM)
#define ANOS_CAT_TX_DMA_BD_BUFFER_HIGHADDR (ANOS_CAT_TX_DMA_BD_BASEADDR + ANOS_CAT_TX_DMA_BD_BUFFER_SIZE - 1)

//* ETH Buffer Description (BD) Buffer [align 4Bytes][4*BUF always eq 1M Bytes]
// eth 0
#define ANOS_ETHERNET_BD_PER_SIZE (XEMACPS_BD_NUM_WORDS * 4) //(XEMACPS_BD_NUM_WORDS * sizeof(uint32_t))
#define ANOS_ETHERNET_BD_MAXNUM (0x100000 / ANOS_ETHERNET_BD_PER_SIZE / 4U)

#define ANOS_ETHERNET0_TX_BD_BASEADDR (ANOS_CAT_TX_DMA_BD_BUFFER_HIGHADDR + 1)
#define ANOS_ETHERNET0_TX_BD_BUFFER_SIZE (ANOS_ETHERNET_BD_PER_SIZE * ANOS_ETHERNET_BD_MAXNUM)
#define ANOS_ETHERNET0_TX_BD_BUFFER_HIGHADDR (ANOS_ETHERNET0_TX_BD_BASEADDR + ANOS_ETHERNET0_TX_BD_BUFFER_SIZE - 1)

#define ANOS_ETHERNET0_RX_BD_BASEADDR (ANOS_ETHERNET0_TX_BD_BUFFER_HIGHADDR + 1)
#define ANOS_ETHERNET0_RX_BD_BUFFER_SIZE (ANOS_ETHERNET_BD_PER_SIZE * ANOS_ETHERNET_BD_MAXNUM)
#define ANOS_ETHERNET0_RX_BD_BUFFER_HIGHADDR (ANOS_ETHERNET0_RX_BD_BASEADDR + ANOS_ETHERNET0_RX_BD_BUFFER_SIZE - 1)
// eth 1
#define ANOS_ETHERNET1_TX_BD_BASEADDR (ANOS_ETHERNET0_RX_BD_BUFFER_HIGHADDR + 1)
#define ANOS_ETHERNET1_TX_BD_BUFFER_SIZE (ANOS_ETHERNET_BD_PER_SIZE * ANOS_ETHERNET_BD_MAXNUM)
#define ANOS_ETHERNET1_TX_BD_BUFFER_HIGHADDR (ANOS_ETHERNET1_TX_BD_BASEADDR + ANOS_ETHERNET1_TX_BD_BUFFER_SIZE - 1)

#define ANOS_ETHERNET1_RX_BD_BASEADDR (ANOS_ETHERNET1_TX_BD_BUFFER_HIGHADDR + 1)
#define ANOS_ETHERNET1_RX_BD_BUFFER_SIZE (ANOS_ETHERNET_BD_PER_SIZE * ANOS_ETHERNET_BD_MAXNUM)
#define ANOS_ETHERNET1_RX_BD_BUFFER_HIGHADDR (ANOS_ETHERNET1_RX_BD_BASEADDR + ANOS_ETHERNET1_RX_BD_BUFFER_SIZE - 1)

//* Network Packet Data Buffer [AKA PKT BUFFER or PBUF POOL](64MB)
#define ANOS_PBUF_BUFFER_PER_SIZE 2048 // 每个BD所对应的缓冲区大小为 默认4096 (Byte)
#define ANOS_PBUF_BUFFER_MAXNUM 16384  // 可以使用的空BD数据缓冲区数目

#define ANOS_PBUF_BUFFER_BASEADDR (ANOS_ETHERNET1_RX_BD_BUFFER_HIGHADDR + 1)
#define ANOS_PBUF_BUFFER_SIZE (ANOS_PBUF_BUFFER_PER_SIZE * ANOS_PBUF_BUFFER_MAXNUM)
#define ANOS_PBUF_BUFFER_HIGHADDR (ANOS_PBUF_BUFFER_BASEADDR + ANOS_PBUF_BUFFER_SIZE - 1)

//* ANOS Packet Description (pktd AKA pktd pool) Buffer
#define ANOS_PKTD_PER_SIZE 512 //! >= (sizeof(anos_pktd_t))
#define ANOS_PKTD_MAXNUM ANOS_PBUF_BUFFER_MAXNUM
#define ANOS_PKTD_TOTAL_SIZE_IN_MB ((ANOS_PKTD_PER_SIZE * ANOS_PKTD_MAXNUM) / 1024 / 1024)

#define ANOS_PKTD_BASEADDR (ANOS_PBUF_BUFFER_HIGHADDR + 1)
#define ANOS_PKTD_BUFFER_SIZE (ANOS_PKTD_PER_SIZE * ANOS_PKTD_MAXNUM)
#define ANOS_PKTD_HIGHADDR (ANOS_PKTD_BASEADDR + ANOS_PKTD_BUFFER_SIZE - 1)

//* ANOS Station Information Description (STAD) Buffer
#define ANOS_STATION_MAXNUM 512
#define ANOS_STATION_INFO_SIZE 256
#define ANOS_STAD_PER_SIZE ANOS_STATION_INFO_SIZE

#define ANOS_STAD_BASEADDR (ANOS_PKTD_HIGHADDR + 1)
#define ANOS_STAD_BUFFER_SIZE (ANOS_STAD_PER_SIZE * ANOS_STATION_MAXNUM)
#define ANOS_STAD_HIGHADDR (ANOS_STAD_BASEADDR + ANOS_STAD_BUFFER_SIZE - 1)

//* ANOS Task Description (TASKD) Buffer
#define ANOS_TASKD_MAXNUM ANOS_TASK_MAXNUM
#define ANOS_TASKD_PER_SIZE 128 //! >=(sizeof(anos_taskd_t))

#define ANOS_TASKD_BASEADDR (ANOS_STAD_HIGHADDR + 1)
#define ANOS_TASKD_BUFFER_SIZE (ANOS_TASKD_PER_SIZE * ANOS_TASKD_MAXNUM)
#define ANOS_TASKD_HIGHADDR (ANOS_TASKD_BASEADDR + ANOS_TASKD_BUFFER_SIZE - 1)

//* ANOS TaskManage Description (TASKMD) Buffer
#define ANOS_TASKMD_MAXNUM (ANOS_TASKD_MAXNUM * 4)
#define ANOS_TASKMD_PER_SIZE 32 //! >=(sizeof(anos_taskmd_t))

#define ANOS_TASKMD_BASEADDR (ANOS_TASKD_HIGHADDR + 1)
#define ANOS_TASKMD_BUFFER_SIZE (ANOS_TASKMD_PER_SIZE * ANOS_TASKMD_MAXNUM)
#define ANOS_TASKMD_HIGHADDR (ANOS_TASKMD_BASEADDR + ANOS_TASKMD_BUFFER_SIZE - 1)

//* ANOS TW Task Description (TW_TASKD) Buffer
#define ANOS_TW_TASKD_MAXNUM ANOS_TASK_MAXNUM
#define ANOS_TW_TASKD_PER_SIZE 256 //! >=(sizeof(anos_tw_taskd_t))

#define ANOS_TW_TASKD_BASEADDR (ANOS_TASKMD_HIGHADDR + 1)
#define ANOS_TW_TASKD_BUFFER_SIZE (ANOS_TW_TASKD_PER_SIZE * ANOS_TW_TASKD_MAXNUM)
#define ANOS_TW_TASKD_HIGHADDR (ANOS_TW_TASKD_BASEADDR + ANOS_TW_TASKD_BUFFER_SIZE - 1)

//* ANOS TW TaskManage Description (TW_TASKMD) Buffer
#define ANOS_TW_TASKMD_MAXNUM (ANOS_TW_TASKD_MAXNUM * 4)
#define ANOS_TW_TASKMD_PER_SIZE 32 //! >=(sizeof(anos_tw_taskmd_t))

#define ANOS_TW_TASKMD_BASEADDR (ANOS_TW_TASKD_HIGHADDR + 1)
#define ANOS_TW_TASKMD_BUFFER_SIZE (ANOS_TW_TASKMD_PER_SIZE * ANOS_TW_TASKMD_MAXNUM)
#define ANOS_TW_TASKMD_HIGHADDR (ANOS_TW_TASKMD_BASEADDR + ANOS_TW_TASKMD_BUFFER_SIZE - 1)

//* Pkt Sequence Control Information 用于缓存接收数据包的序列控制(SC)等信息,防止收端重复接收
#define ANOS_SCINFO_MAXNUM 16384
#define ANOS_SCINFO_PER_SIZE 32

#define ANOS_SCINFO_BASEADDR ANOS_TW_TASKMD_HIGHADDR + 1
#define ANOS_SCINFO_SIZE (ANOS_SCINFO_PER_SIZE * ANOS_SCINFO_MAXNUM)
#define ANOS_SCINFO_HIGHADDR (ANOS_SCINFO_BASEADDR + ANOS_SCINFO_SIZE - 1)

//* Taskmd Information 用户任务管理描述符信息存储(一般是uSvc使用,个别某些应用也可能使用到)
#define ANOS_TMINFO_MAXNUM (ANOS_TASKMD_MAXNUM + ANOS_TW_TASKMD_MAXNUM)
#define ANOS_TMINFO_PER_SIZE 32 //! >=(sizeof(anos_taskmd_t)) 且 >=(sizeof(anos_tw_taskmd_t))

#define ANOS_TMINFO_BASEADDR ANOS_SCINFO_HIGHADDR + 1
#define ANOS_TMINFO_SIZE (ANOS_TMINFO_PER_SIZE * ANOS_TMINFO_MAXNUM)
#define ANOS_TMINFO_HIGHADDR (ANOS_TMINFO_BASEADDR + ANOS_TMINFO_SIZE - 1)

//* ANOS Svc Message
#define ANOS_SVCMSG_MAXNUM 512 // 微服务最大消息条目数(根据系统规模来确定,一个256任务的频繁通信的小型系统进程间通信的信息条目数大概是800条)
#define ANOS_SVCMSG_PER_SIZE 64

#define ANOS_SVCMSG_BASEADDR ANOS_TMINFO_HIGHADDR + 1
#define ANOS_SVCMSG_SIZE (ANOS_SVCMSG_PER_SIZE * ANOS_SVCMSG_MAXNUM)
#define ANOS_SVCMSG_HIGHADDR (ANOS_SVCMSG_BASEADDR + ANOS_SVCMSG_SIZE - 1)

//* ANOS Twtim Pool
// 每个节点最大可用软件计时器数目 256 是 额外留给用户使用的
#define ANOS_TWTIM_MAXNUM (ANOS_NETWORK_SCALE_WITHIN_TWO_HOPS * ANOS_OLSR_PER_NODE_TIMER_MAXNUM + 256)
#define ANOS_TWTIM_PER_SIZE 64 //! >= sizeof(anos_twtim_t)

#define ANOS_TWTIM_BASEADDR ANOS_SVCMSG_HIGHADDR + 1
#define ANOS_TWTIM_SIZE (ANOS_TWTIM_PER_SIZE * ANOS_TWTIM_MAXNUM)
#define ANOS_TWTIM_HIGHADDR (ANOS_TWTIM_BASEADDR + ANOS_TWTIM_SIZE - 1)

//* -------------------------------------
#define ANOS_SYSMEMORY_BASEADDR ANOS_RAT_TX_DMA_BD_BASEADDR
#define ANOS_SYSMEMORY_SIZE (ANOS_SYSMEMORY_HIGHADDR - ANOS_SYSMEMORY_BASEADDR + 1)
#define ANOS_SYSMEMORY_HIGHADDR ANOS_TWTIM_HIGHADDR

    extern uint8_t *g_anosRATTxDMABDStart_ptr;
    extern uint8_t *g_anosCATTxDMABDStart_ptr;
    extern uint8_t *g_anosRxDMABDStart_ptr;
    extern uint8_t *g_anosEth0TxDMABDStart_ptr;
    extern uint8_t *g_anosEth0RxDMABDStart_ptr;
    extern uint8_t *g_anosEth1TxDMABDStart_ptr;
    extern uint8_t *g_anosEth1RxDMABDStart_ptr;
    extern uint8_t *g_anosPbufStart_ptr;
    extern uint8_t *g_anosPktdStart_ptr;
    extern uint8_t *g_anosStadStart_ptr;
    extern uint8_t *g_anosTaskdStart_ptr;
    extern uint8_t *g_anosTaskmdStart_ptr;
    extern uint8_t *g_anosTwTaskdStart_ptr;
    extern uint8_t *g_anosTwTaskmdStart_ptr;
    extern uint8_t *g_anosScInfo_ptr;
    extern uint8_t *g_anosTminfo_ptr;
    extern uint8_t *g_anosSvcMsg_ptr;
    extern uint8_t *g_anosTwTim_ptr;

    extern anos_mpd_t g_anosRATTxDMABD_mpd;
    extern anos_mpd_t g_anosCATTxDMABD_mpd;
    extern anos_mpd_t g_anosRxDMABD_mpd;
    extern anos_mpd_t g_anosEth0TxDMAABD_mpd;
    extern anos_mpd_t g_anosEth0RxDMAABD_mpd;
    extern anos_mpd_t g_anosEth1TxDMAABD_mpd;
    extern anos_mpd_t g_anosEth1RxDMAABD_mpd;
    extern anos_mpd_t g_anosPbuf_mpd;
    extern anos_mpd_t g_anosPktd_mpd;
    extern anos_mpd_t g_anosStad_mpd;
    extern anos_mpd_t g_anosTaskd_mpd;
    extern anos_mpd_t g_anosTaskmd_mpd;
    extern anos_mpd_t g_anosTwTaskd_mpd;
    extern anos_mpd_t g_anosTwTaskmd_mpd;
    extern anos_mpd_t g_anosScInfo_mpd;
    extern anos_mpd_t g_anosTminfo_mpd;
    extern anos_mpd_t g_anosSvcMsg_mpd;
    extern anos_mpd_t g_anosTwTim_mpd;

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
    extern anos_mpd_t g_ratPbufTest_mpd;
    extern anos_mpd_t g_catPbufTest_mpd;
    extern anos_mpd_t g_rxPbufTest_mpd;
#endif
    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t ANOS_Memory_Pool_Init(void);

    /**
     * @brief ANOS_DCacheFlushRange
     * @param f_addr_ptr uint8_t * 建议32字节对齐
     * @param f_lenBytes uint32_t (要刷新的字节长度)
     * @note 如果你不知道自己在干什么请务必启用Cache
     */
    ANOS_INLINE void ANOS_DCacheFlushRange(uint8_t *f_addr_ptr, uint32_t f_lenBytes)
    {
#if (ANOS_USRCFG_USE_CACHE == 1)
        uint32_t align_offset;
#if (ANOS_CHECK_CACHE_LINE_ALIGNED == 1)
        if (__anos_unlikely((uint32_t)f_addr_ptr % ANOS_CACHELINE_IN_BYTES != 0))
        {
            LOCAL_PRINTF("CWR: CacheLine Not Aligned!\n\r");
        }
#endif
        align_offset = (uint32_t)((UINTPTR)f_addr_ptr % ANOS_CACHELINE_IN_BYTES);
        if (align_offset != 0U)
        {
            f_addr_ptr -= align_offset;
            f_lenBytes += align_offset;
        }

        // 如果使用了DCACHE,则在DMA传输之前刷新源数据缓存
#if defined(USE_AMP)
        amp_service_dcache_flush_range(f_addr_ptr, (u32)f_lenBytes);
#else
        Xil_DCacheFlushRange((intptr_t)f_addr_ptr, f_lenBytes);
#endif
#else
    ;
#warning "If you don't know what you're doing, make sure to enable DCache!"
#endif
    }

    /**
     * @brief ANOS_DCacheInvalidateRange
     * @param f_addr_ptr uint8_t * 建议32字节对齐
     * @param f_lenBytes uint32_t (要刷新的字节长度)
     * @note 如果你不知道自己在干什么请务必启用Cache
     */
    ANOS_INLINE void ANOS_DCacheInvalidateRange(uint8_t *f_addr_ptr, uint32_t f_lenBytes)
    {
#if (ANOS_USRCFG_USE_CACHE == 1)
        uint32_t align_offset;
#if (ANOS_CHECK_CACHE_LINE_ALIGNED == 1)
        if (__anos_unlikely((uint32_t)f_addr_ptr % ANOS_CACHELINE_IN_BYTES != 0))
        {
            LOCAL_PRINTF("CWR: CacheLine Not Aligned!\n\r");
        }
#endif
        align_offset = (uint32_t)((UINTPTR)f_addr_ptr % ANOS_CACHELINE_IN_BYTES);
        if (align_offset != 0U)
        {
            f_addr_ptr -= align_offset;
            f_lenBytes += align_offset;
        }

        // 如果使用了DCACHE,则在CPU操作内存之前标记缓存无效
#if defined(USE_AMP)
        amp_service_dcache_invalidate_range(f_addr_ptr, (u32)f_lenBytes);
#else
        Xil_DCacheInvalidateRange((intptr_t)f_addr_ptr, f_lenBytes);
#endif
#else
    ;
#warning "If you don't know what you're doing, make sure to enable DCache!"
#endif
    }

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSMP_H_PROTECT

/*-------------------------------------------------------*\
                    Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/
