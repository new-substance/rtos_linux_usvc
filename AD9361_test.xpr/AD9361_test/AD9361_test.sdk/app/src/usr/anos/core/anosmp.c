//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-01 17:20:53
 * File Name: anosmp.c
 * Module Name: anosmp
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-01
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "stdlib.h"
#include "anosmp.h"
#include "anossmm.h"
#include "xil_mmu.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	// 注意 g_anosSysMemPool 地址 要和链接器脚本对应 位于 .anos_sysmp section
	uint8_t g_anosSysMemPool[0] __anos_mpsec(".anos_sysmp") = {0}; // ANOS System memory pool 缓存地址起始指针

	// ANOS System Memory 各缓存起始地址
	uint8_t *g_anosRATTxDMABDStart_ptr = NULL;	// RAT_TX_DMA_BD 缓存地址起始指针
	uint8_t *g_anosCATTxDMABDStart_ptr = NULL;	// CAT_TX_DMA_BD 缓存地址起始指针
	uint8_t *g_anosRxDMABDStart_ptr = NULL;		// RX_DMA_BD 缓存地址起始指针
	uint8_t *g_anosEth0TxDMABDStart_ptr = NULL; // Eth0 Tx_BD 缓存地址起始指针
	uint8_t *g_anosEth0RxDMABDStart_ptr = NULL; // Eth0 Rx_BD 缓存地址起始指针
	uint8_t *g_anosEth1TxDMABDStart_ptr = NULL; // Eth1 Tx_BD 缓存地址起始指针
	uint8_t *g_anosEth1RxDMABDStart_ptr = NULL; // Eth1 Rx_BD 缓存地址起始指针
	uint8_t *g_anosPbufStart_ptr = NULL;		// PBUF 缓存地址起始指针
	uint8_t *g_anosPktdStart_ptr = NULL;		// PKTD 缓存地址起始指针
	uint8_t *g_anosStadStart_ptr = NULL;		// STAD 缓存地址起始指针
	uint8_t *g_anosTaskdStart_ptr = NULL;		// TASKD 缓存地址起始指针
	uint8_t *g_anosTaskmdStart_ptr = NULL;		// TASKMD缓存地址起始指针
	uint8_t *g_anosTwTaskdStart_ptr = NULL;		// TWTASKD 缓存地址起始指针
	uint8_t *g_anosTwTaskmdStart_ptr = NULL;	// TWTASKMD缓存地址起始指针
	uint8_t *g_anosScInfo_ptr = NULL;			// Sc Info 缓存地址起始指针
	uint8_t *g_anosTminfo_ptr = NULL;			// Taskm Info 缓存地址起始指针
	uint8_t *g_anosSvcMsg_ptr = NULL;			// Svc Msg 缓存地址起始指针
	uint8_t *g_anosTwTim_ptr = NULL;			// TwTim 缓存地址起始指针

	anos_mpd_t g_anosRATTxDMABD_mpd;   // RAT_TX_DMA_BD 内存池描述符
	anos_mpd_t g_anosCATTxDMABD_mpd;   // CAT_TX_DMA_BD 内存池描述符
	anos_mpd_t g_anosRxDMABD_mpd;	   // RX_DMA_BD 内存池描述符
	anos_mpd_t g_anosEth0TxDMAABD_mpd; // Eth0 Tx_BD 内存池描述符
	anos_mpd_t g_anosEth0RxDMAABD_mpd; // Eth0 Rx_BD 内存池描述符
	anos_mpd_t g_anosEth1TxDMAABD_mpd; // Eth1 Tx_BD 内存池描述符
	anos_mpd_t g_anosEth1RxDMAABD_mpd; // Eth1 Rx_BD 内存池描述符
	anos_mpd_t g_anosPbuf_mpd;		   // PBUF 内存池描述符
	anos_mpd_t g_anosPktd_mpd;		   // PKTD 内存池描述符
	anos_mpd_t g_anosStad_mpd;		   // STAD 内存池描述符
	anos_mpd_t g_anosTaskd_mpd;		   // TASKD 内存池描述符
	anos_mpd_t g_anosTaskmd_mpd;	   // TASKMD 内存池描述符
	anos_mpd_t g_anosTwTaskd_mpd;	   // TWTASKD 内存池描述符
	anos_mpd_t g_anosTwTaskmd_mpd;	   // TWTASKMD 内存池描述符
	anos_mpd_t g_anosScInfo_mpd;	   // Sc Info 内存池描述符
	anos_mpd_t g_anosTminfo_mpd;	   // Taskm Info 内存池描述符
	anos_mpd_t g_anosSvcMsg_mpd;	   // Svc Msg 内存池描述符
	anos_mpd_t g_anosTwTim_mpd;		   // TwTim 内存池描述符

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
	// 初始化测试用内存区域描述符
	anos_mpd_t g_ratPbufTest_mpd;
	anos_mpd_t g_catPbufTest_mpd;
	anos_mpd_t g_rxPbufTest_mpd;
#endif

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS_MP_MPD_Init
	 * @param none
	 * @return anos_err_t
	 * @note 初始化各个内存池描述符
	 */
	static anos_err_t ANOS_MP_MPD_Init();

	/**
	 * @brief ANOS_MP_TEST_MPD_Init
	 * @param none
	 * @return anos_err_t
	 * @note 初始化各个内存池描述符
	 */
	static anos_err_t ANOS_MP_TEST_MPD_Init();

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static anos_err_t ANOS_MP_MPD_Init()
	{

		g_anosRATTxDMABD_mpd.m_baseAddr = g_anosRATTxDMABDStart_ptr;
		g_anosRATTxDMABD_mpd.m_highAddr = g_anosRATTxDMABDStart_ptr + ANOS_RAT_TX_DMA_BD_BUFFER_SIZE;
		g_anosRATTxDMABD_mpd.m_blockPerSize = XAXIDMA_BD_MINIMUM_ALIGNMENT;
		g_anosRATTxDMABD_mpd.m_blockTotalNum = ANOS_RAT_TX_DMA_BD_MAXNUM;
		g_anosRATTxDMABD_mpd.m_blockFreeNum = g_anosRATTxDMABD_mpd.m_blockTotalNum;
		g_anosRATTxDMABD_mpd.m_totalSize = ANOS_RAT_TX_DMA_BD_BUFFER_SIZE;

		g_anosRxDMABD_mpd.m_baseAddr = g_anosRxDMABDStart_ptr;
		g_anosRxDMABD_mpd.m_highAddr = g_anosRxDMABDStart_ptr + ANOS_RX_DMA_BD_BUFFER_SIZE;
		g_anosRxDMABD_mpd.m_blockPerSize = XAXIDMA_BD_MINIMUM_ALIGNMENT;
		g_anosRxDMABD_mpd.m_blockTotalNum = ANOS_RX_DMA_BD_MAXNUM;
		g_anosRxDMABD_mpd.m_blockFreeNum = g_anosRxDMABD_mpd.m_blockTotalNum;
		g_anosRxDMABD_mpd.m_totalSize = ANOS_RX_DMA_BD_BUFFER_SIZE;

		g_anosCATTxDMABD_mpd.m_baseAddr = g_anosCATTxDMABDStart_ptr;
		g_anosCATTxDMABD_mpd.m_highAddr = g_anosCATTxDMABDStart_ptr + ANOS_CAT_TX_DMA_BD_BUFFER_SIZE;
		g_anosCATTxDMABD_mpd.m_blockPerSize = XAXIDMA_BD_MINIMUM_ALIGNMENT;
		g_anosCATTxDMABD_mpd.m_blockTotalNum = ANOS_CAT_TX_DMA_BD_MAXNUM;
		g_anosCATTxDMABD_mpd.m_blockFreeNum = g_anosCATTxDMABD_mpd.m_blockTotalNum;
		g_anosCATTxDMABD_mpd.m_totalSize = ANOS_CAT_TX_DMA_BD_BUFFER_SIZE;

		g_anosEth0TxDMAABD_mpd.m_baseAddr = g_anosEth0TxDMABDStart_ptr;
		g_anosEth0TxDMAABD_mpd.m_highAddr = g_anosEth0TxDMABDStart_ptr + ANOS_ETHERNET0_TX_BD_BUFFER_SIZE;
		g_anosEth0TxDMAABD_mpd.m_blockPerSize = ANOS_ETHERNET_BD_PER_SIZE;
		g_anosEth0TxDMAABD_mpd.m_blockTotalNum = ANOS_ETHERNET_BD_MAXNUM;
		g_anosEth0TxDMAABD_mpd.m_blockFreeNum = g_anosEth0TxDMAABD_mpd.m_blockTotalNum;
		g_anosEth0TxDMAABD_mpd.m_totalSize = ANOS_ETHERNET0_TX_BD_BUFFER_SIZE;

		g_anosEth0RxDMAABD_mpd.m_baseAddr = g_anosEth0RxDMABDStart_ptr;
		g_anosEth0RxDMAABD_mpd.m_highAddr = g_anosEth0RxDMABDStart_ptr + ANOS_ETHERNET0_RX_BD_BUFFER_SIZE;
		g_anosEth0RxDMAABD_mpd.m_blockPerSize = ANOS_ETHERNET_BD_PER_SIZE;
		g_anosEth0RxDMAABD_mpd.m_blockTotalNum = ANOS_ETHERNET_BD_MAXNUM;
		g_anosEth0RxDMAABD_mpd.m_blockFreeNum = g_anosEth0RxDMAABD_mpd.m_blockTotalNum;
		g_anosEth0RxDMAABD_mpd.m_totalSize = ANOS_ETHERNET0_RX_BD_BUFFER_SIZE;

		g_anosEth1TxDMAABD_mpd.m_baseAddr = g_anosEth1TxDMABDStart_ptr;
		g_anosEth1TxDMAABD_mpd.m_highAddr = g_anosEth1TxDMABDStart_ptr + ANOS_ETHERNET1_TX_BD_BUFFER_SIZE;
		g_anosEth1TxDMAABD_mpd.m_blockPerSize = ANOS_ETHERNET_BD_PER_SIZE;
		g_anosEth1TxDMAABD_mpd.m_blockTotalNum = ANOS_ETHERNET_BD_MAXNUM;
		g_anosEth1TxDMAABD_mpd.m_blockFreeNum = g_anosEth1TxDMAABD_mpd.m_blockTotalNum;
		g_anosEth1TxDMAABD_mpd.m_totalSize = ANOS_ETHERNET1_TX_BD_BUFFER_SIZE;

		g_anosEth1RxDMAABD_mpd.m_baseAddr = g_anosEth1RxDMABDStart_ptr;
		g_anosEth1RxDMAABD_mpd.m_highAddr = g_anosEth1RxDMABDStart_ptr + ANOS_ETHERNET1_RX_BD_BUFFER_SIZE;
		g_anosEth1RxDMAABD_mpd.m_blockPerSize = ANOS_ETHERNET_BD_PER_SIZE;
		g_anosEth1RxDMAABD_mpd.m_blockTotalNum = g_anosEth1RxDMAABD_mpd.m_blockTotalNum;
		g_anosEth1RxDMAABD_mpd.m_blockFreeNum = ANOS_ETHERNET_BD_MAXNUM;
		g_anosEth1RxDMAABD_mpd.m_totalSize = ANOS_ETHERNET1_RX_BD_BUFFER_SIZE;

		g_anosPbuf_mpd.m_baseAddr = g_anosPbufStart_ptr;
		g_anosPbuf_mpd.m_highAddr = g_anosPbufStart_ptr + ANOS_PBUF_BUFFER_SIZE;
		g_anosPbuf_mpd.m_blockPerSize = ANOS_PBUF_BUFFER_PER_SIZE;
		g_anosPbuf_mpd.m_blockTotalNum = ANOS_PBUF_BUFFER_MAXNUM;
		g_anosPbuf_mpd.m_blockFreeNum = g_anosPbuf_mpd.m_blockTotalNum;
		g_anosPbuf_mpd.m_totalSize = ANOS_PBUF_BUFFER_SIZE;

		g_anosPktd_mpd.m_baseAddr = g_anosPktdStart_ptr;
		g_anosPktd_mpd.m_highAddr = g_anosPktdStart_ptr + ANOS_PKTD_BUFFER_SIZE;
		g_anosPktd_mpd.m_blockPerSize = ANOS_PKTD_PER_SIZE;
		g_anosPktd_mpd.m_blockTotalNum = ANOS_PKTD_MAXNUM;
		g_anosPktd_mpd.m_blockFreeNum = g_anosPktd_mpd.m_blockTotalNum;
		g_anosPktd_mpd.m_totalSize = ANOS_PKTD_BUFFER_SIZE;

		g_anosStad_mpd.m_baseAddr = g_anosStadStart_ptr;
		g_anosStad_mpd.m_highAddr = g_anosStadStart_ptr + ANOS_STAD_BUFFER_SIZE;
		g_anosStad_mpd.m_blockPerSize = ANOS_STAD_PER_SIZE;
		g_anosStad_mpd.m_blockTotalNum = ANOS_STATION_MAXNUM;
		g_anosStad_mpd.m_blockFreeNum = g_anosStad_mpd.m_blockTotalNum;
		g_anosStad_mpd.m_totalSize = ANOS_STAD_BUFFER_SIZE;

		g_anosTaskd_mpd.m_baseAddr = g_anosTaskdStart_ptr;
		g_anosTaskd_mpd.m_highAddr = g_anosTaskdStart_ptr + ANOS_TASKD_BUFFER_SIZE;
		g_anosTaskd_mpd.m_blockPerSize = ANOS_TASKD_PER_SIZE;
		g_anosTaskd_mpd.m_blockTotalNum = ANOS_TASKD_MAXNUM;
		g_anosTaskd_mpd.m_blockFreeNum = g_anosTaskd_mpd.m_blockTotalNum;
		g_anosTaskd_mpd.m_totalSize = ANOS_TASKD_BUFFER_SIZE;

		g_anosTaskmd_mpd.m_baseAddr = g_anosTaskmdStart_ptr;
		g_anosTaskmd_mpd.m_highAddr = g_anosTaskmdStart_ptr + ANOS_TASKMD_BUFFER_SIZE;
		g_anosTaskmd_mpd.m_blockPerSize = ANOS_TASKMD_PER_SIZE;
		g_anosTaskmd_mpd.m_blockTotalNum = ANOS_TASKMD_MAXNUM;
		g_anosTaskmd_mpd.m_blockFreeNum = g_anosTaskmd_mpd.m_blockTotalNum;
		g_anosTaskmd_mpd.m_totalSize = ANOS_TASKMD_BUFFER_SIZE;

		g_anosTwTaskd_mpd.m_baseAddr = g_anosTwTaskdStart_ptr;
		g_anosTwTaskd_mpd.m_highAddr = g_anosTwTaskdStart_ptr + ANOS_TW_TASKD_BUFFER_SIZE;
		g_anosTwTaskd_mpd.m_blockPerSize = ANOS_TW_TASKD_PER_SIZE;
		g_anosTwTaskd_mpd.m_blockTotalNum = ANOS_TW_TASKD_MAXNUM;
		g_anosTwTaskd_mpd.m_blockFreeNum = g_anosTwTaskd_mpd.m_blockTotalNum;
		g_anosTwTaskd_mpd.m_totalSize = ANOS_TW_TASKD_BUFFER_SIZE;

		g_anosTwTaskmd_mpd.m_baseAddr = g_anosTwTaskmdStart_ptr;
		g_anosTwTaskmd_mpd.m_highAddr = g_anosTwTaskmdStart_ptr + ANOS_TW_TASKMD_BUFFER_SIZE;
		g_anosTwTaskmd_mpd.m_blockPerSize = ANOS_TW_TASKMD_PER_SIZE;
		g_anosTwTaskmd_mpd.m_blockTotalNum = ANOS_TW_TASKMD_MAXNUM;
		g_anosTwTaskmd_mpd.m_blockFreeNum = g_anosTwTaskmd_mpd.m_blockTotalNum;
		g_anosTwTaskmd_mpd.m_totalSize = ANOS_TW_TASKMD_BUFFER_SIZE;

		g_anosScInfo_mpd.m_baseAddr = g_anosScInfo_ptr;
		g_anosScInfo_mpd.m_highAddr = g_anosScInfo_ptr + ANOS_SCINFO_SIZE;
		g_anosScInfo_mpd.m_blockPerSize = ANOS_SCINFO_PER_SIZE;
		g_anosScInfo_mpd.m_blockTotalNum = ANOS_SCINFO_MAXNUM;
		g_anosScInfo_mpd.m_blockFreeNum = g_anosScInfo_mpd.m_blockTotalNum;
		g_anosScInfo_mpd.m_totalSize = ANOS_SCINFO_SIZE;

		g_anosTminfo_mpd.m_baseAddr = g_anosTminfo_ptr;
		g_anosTminfo_mpd.m_highAddr = g_anosTminfo_ptr + ANOS_TMINFO_SIZE;
		g_anosTminfo_mpd.m_blockPerSize = ANOS_TMINFO_PER_SIZE;
		g_anosTminfo_mpd.m_blockTotalNum = ANOS_TMINFO_MAXNUM;
		g_anosTminfo_mpd.m_blockFreeNum = g_anosTminfo_mpd.m_blockTotalNum;
		g_anosTminfo_mpd.m_totalSize = ANOS_TMINFO_SIZE;

		g_anosSvcMsg_mpd.m_baseAddr = g_anosSvcMsg_ptr;
		g_anosSvcMsg_mpd.m_highAddr = g_anosSvcMsg_ptr + ANOS_SVCMSG_SIZE;
		g_anosSvcMsg_mpd.m_blockPerSize = ANOS_SVCMSG_PER_SIZE;
		g_anosSvcMsg_mpd.m_blockTotalNum = ANOS_SVCMSG_MAXNUM;
		g_anosSvcMsg_mpd.m_blockFreeNum = g_anosSvcMsg_mpd.m_blockTotalNum;
		g_anosSvcMsg_mpd.m_totalSize = ANOS_SVCMSG_SIZE;

		g_anosTwTim_mpd.m_baseAddr = g_anosTwTim_ptr;
		g_anosTwTim_mpd.m_highAddr = g_anosTwTim_ptr + ANOS_TWTIM_SIZE;
		g_anosTwTim_mpd.m_blockPerSize = ANOS_TWTIM_PER_SIZE;
		g_anosTwTim_mpd.m_blockTotalNum = ANOS_TWTIM_MAXNUM;
		g_anosTwTim_mpd.m_blockFreeNum = g_anosTwTim_mpd.m_blockTotalNum;
		g_anosTwTim_mpd.m_totalSize = ANOS_TWTIM_SIZE;

		return ANOS_EOK;
	}

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
	/**
	 * @brief ANOS_MP_TEST_MPD_Init//!(弃用)
	 * @return None
	 * @note 仅在 ANOS_SGDMA_INIT_TEST_ENABLE == 1 模式下使用的测试内存初始化函数
	 * 	 	 RAT使用 Pbuf缓冲区的 0至1/4部分, CAT使用 Pbuf缓冲区的 1/4至1/2部分
	 *		 Rx 使用 Pbuf缓冲区的 1/2至3/4部分
	 */
	static anos_err_t ANOS_MP_TEST_MPD_Init()
	{
		//* 测试内存描述符初始化
		g_ratPbufTest_mpd.m_baseAddr = g_anosPbuf_mpd.m_baseAddr;
		g_ratPbufTest_mpd.m_highAddr = g_ratPbufTest_mpd.m_baseAddr + (g_anosPbuf_mpd.m_totalSize / 4) - 1;
		g_ratPbufTest_mpd.m_totalSize = g_anosPbuf_mpd.m_totalSize / 4;
		g_ratPbufTest_mpd.m_blockPerSize = g_anosPbuf_mpd.m_blockPerSize;
		g_ratPbufTest_mpd.m_blockTotalNum = g_anosPbuf_mpd.m_blockTotalNum / 4;
		g_ratPbufTest_mpd.m_blockFreeNum = g_anosPbuf_mpd.m_blockTotalNum / 4;

		g_catPbufTest_mpd.m_baseAddr = g_ratPbufTest_mpd.m_highAddr + 1;
		g_catPbufTest_mpd.m_highAddr = g_catPbufTest_mpd.m_baseAddr + (g_anosPbuf_mpd.m_totalSize / 4) - 1;
		g_catPbufTest_mpd.m_totalSize = g_anosPbuf_mpd.m_totalSize / 4;
		g_catPbufTest_mpd.m_blockPerSize = g_anosPbuf_mpd.m_blockPerSize;
		g_catPbufTest_mpd.m_blockTotalNum = g_anosPbuf_mpd.m_blockTotalNum / 4;
		g_catPbufTest_mpd.m_blockFreeNum = g_anosPbuf_mpd.m_blockTotalNum / 4;

		g_rxPbufTest_mpd.m_baseAddr = g_catPbufTest_mpd.m_highAddr + 1;
		g_rxPbufTest_mpd.m_highAddr = g_rxPbufTest_mpd.m_baseAddr + (g_anosPbuf_mpd.m_totalSize / 4) - 1;
		g_rxPbufTest_mpd.m_totalSize = g_anosPbuf_mpd.m_totalSize / 4;
		g_rxPbufTest_mpd.m_blockPerSize = g_anosPbuf_mpd.m_blockPerSize;
		g_rxPbufTest_mpd.m_blockTotalNum = g_anosPbuf_mpd.m_blockTotalNum / 4;
		g_rxPbufTest_mpd.m_blockFreeNum = g_anosPbuf_mpd.m_blockTotalNum / 4;

		LOCAL_PRINTF("WAR: ANOS_SGDMA_INIT_TEST_ENABLE MOD USED!\n\r");
		LOCAL_PRINTF("INF: g_ratPbufTest_mpd.m_baseAddr = 0x%08x\n\r", g_ratPbufTest_mpd.m_baseAddr);
		LOCAL_PRINTF("INF: g_ratPbufTest_mpd.m_highAddr = 0x%08x\n\r", g_ratPbufTest_mpd.m_highAddr);
		LOCAL_PRINTF("INF: g_catPbufTest_mpd.m_baseAddr = 0x%08x\n\r", g_catPbufTest_mpd.m_baseAddr);
		LOCAL_PRINTF("INF: g_catPbufTest_mpd.m_highAddr = 0x%08x\n\r", g_catPbufTest_mpd.m_highAddr);
		LOCAL_PRINTF("INF: g_rxPbufTest_mpd.m_baseAddr = 0x%08x\n\r", g_rxPbufTest_mpd.m_baseAddr);
		LOCAL_PRINTF("INF: g_rxPbufTest_mpd.m_highAddr = 0x%08x\n\r", g_rxPbufTest_mpd.m_highAddr);

		return ANOS_EOK;
	}

#else
static anos_err_t ANOS_MP_TEST_MPD_Init()
{

	LOCAL_PRINTF("ERR: ANOS_MP_TEST_MPD_Init Invalid\n\r");
	return ANOS_EOK;
}
#endif

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS_Memory_Pool_Init
	 * @param none
	 * @return anos_err_t
	 * @note 初始化 ANOS 系统内存池
	 */
	anos_err_t ANOS_Memory_Pool_Init(void)
	{
		ANOS_ASSERT(ANOS_SYSMEMORY_SIZE < ANOS_SYSMP_REGION_SIZE); // 检测分配的内存是否越界
		ANOS_ASSERT((ANOS_RAT_TX_DMA_BD_BASEADDR % 0x40 == 0) &&   // 检测BD BUF地址是否对齐
					(ANOS_RX_DMA_BD_BASEADDR % 0x40 == 0) &&
					(ANOS_CAT_TX_DMA_BD_BASEADDR % 0x40 == 0));

		anos_err_t r = 0;
		uint8_t *tmp_ptr;

		LOCAL_PRINTF("INF: ANOS_SYSMEMORY_BASEADDR = 0x%08x\n\r", ANOS_SYSMEMORY_BASEADDR);
		LOCAL_PRINTF("INF: ANOS_SYSMEMORY_SIZE = 0x%08x --- ", ANOS_SYSMEMORY_SIZE);
		LOCAL_PRINTF("%d (Bytes)\n\r", ANOS_SYSMEMORY_SIZE);
		LOCAL_PRINTF("INF: ANOS_SYSMEMORY_HIGHADDR = 0x%08x\n\r", ANOS_SYSMEMORY_HIGHADDR);

		g_anosRATTxDMABDStart_ptr = (&(g_anosSysMemPool[0]));
		g_anosRxDMABDStart_ptr = (g_anosRATTxDMABDStart_ptr + ANOS_RAT_TX_DMA_BD_BUFFER_SIZE);
		g_anosCATTxDMABDStart_ptr = (g_anosRxDMABDStart_ptr + ANOS_RX_DMA_BD_BUFFER_SIZE);
		g_anosEth0TxDMABDStart_ptr = (g_anosCATTxDMABDStart_ptr + ANOS_CAT_TX_DMA_BD_BUFFER_SIZE);
		g_anosEth0RxDMABDStart_ptr = (g_anosEth0TxDMABDStart_ptr + ANOS_ETHERNET0_TX_BD_BUFFER_SIZE);
		g_anosEth1TxDMABDStart_ptr = (g_anosEth0RxDMABDStart_ptr + ANOS_ETHERNET0_RX_BD_BUFFER_SIZE);
		g_anosEth1RxDMABDStart_ptr = (g_anosEth1TxDMABDStart_ptr + ANOS_ETHERNET1_TX_BD_BUFFER_SIZE);
		g_anosPbufStart_ptr = (g_anosEth1RxDMABDStart_ptr + ANOS_ETHERNET1_RX_BD_BUFFER_SIZE);
		g_anosPktdStart_ptr = (g_anosPbufStart_ptr + ANOS_PBUF_BUFFER_SIZE);
		g_anosStadStart_ptr = (g_anosPktdStart_ptr + ANOS_PKTD_BUFFER_SIZE);
		g_anosTaskdStart_ptr = (g_anosStadStart_ptr + ANOS_STAD_BUFFER_SIZE);
		g_anosTaskmdStart_ptr = (g_anosTaskdStart_ptr + ANOS_TASKD_BUFFER_SIZE);
		g_anosTwTaskdStart_ptr = (g_anosTaskmdStart_ptr + ANOS_TASKMD_BUFFER_SIZE);
		g_anosTwTaskmdStart_ptr = (g_anosTwTaskdStart_ptr + ANOS_TW_TASKD_BUFFER_SIZE);
		g_anosScInfo_ptr = (g_anosTwTaskmdStart_ptr + ANOS_TW_TASKMD_BUFFER_SIZE);
		g_anosTminfo_ptr = (g_anosScInfo_ptr + ANOS_SCINFO_SIZE);
		g_anosSvcMsg_ptr = (g_anosTminfo_ptr + ANOS_TMINFO_SIZE);
		g_anosTwTim_ptr = (g_anosSvcMsg_ptr + ANOS_SVCMSG_SIZE);

		//* Initial memory pool description
		ANOS_MP_MPD_Init();

		//* 缓存禁用(ETH那边也有类似实现)
#ifdef __aarch64__
//! 适配 ZU系列64位机
#define ANOS_MP_MARK_UNCACHEABLE (0x071)
		Xil_SetTlbAttributes(g_anosRATTxDMABD_mpd.m_baseAddr, ANOS_MP_MARK_UNCACHEABLE);
		Xil_SetTlbAttributes(g_anosCATTxDMABD_mpd.m_baseAddr, ANOS_MP_MARK_UNCACHEABLE);
		Xil_SetTlbAttributes(g_anosRxDMABD_mpd.m_baseAddr, ANOS_MP_MARK_UNCACHEABLE);
#else
	//* BD区设置为强有序，禁止缓存(安全起见)
	Xil_SetTlbAttributes(g_anosRATTxDMABD_mpd.m_baseAddr, STRONG_ORDERED);
	// Xil_SetTlbAttributes(g_anosCATTxDMABD_mpd.m_baseAddr, STRONG_ORDERED);
	// Xil_SetTlbAttributes(g_anosRxDMABD_mpd.m_baseAddr, STRONG_ORDERED);
#endif

#if (ANOS_PKTD_TOTAL_SIZE_IN_MB > 0)
		uint32_t pktdMem_ix = 0;
		uint8_t anosPktdAddr_tmp = g_anosPktd_mpd.m_baseAddr;
		for (pktdMem_ix = 0; pktdMem_ix < ANOS_PKTD_TOTAL_SIZE_IN_MB; pktdMem_ix++)
		{
			Xil_SetTlbAttributes(anosPktdAddr_tmp, STRONG_ORDERED);
			anosPktdAddr_tmp += 0x100000; // 每次增加1MB
		}
#else 
	#error "ANOS_PKTD_TOTAL_SIZE_IN_MB Must > 1!"
#endif

		//* dump mem start ptr addr
		LOCAL_PRINTF("INF: g_anosRATTxDMABDStart_ptr = 0x%08x\n\r", g_anosRATTxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_RAT_TX_DMA_BD_BASEADDR = 0x%08x\n\r", ANOS_RAT_TX_DMA_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosRxDMABDStart_ptr = 0x%08x\n\r", g_anosRxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_RX_DMA_BD_BASEADDR = 0x%08x\n\r", ANOS_RX_DMA_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosCATTxDMABDStart_ptr = 0x%08x\n\r", g_anosCATTxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_CAT_TX_DMA_BD_BASEADDR = 0x%08x\n\r", ANOS_CAT_TX_DMA_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosEth0TxDMABDStart_ptr = 0x%08x\n\r", g_anosEth0TxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_ETHERNET0_TX_BD_BASEADDR = 0x%08x\n\r", ANOS_ETHERNET0_TX_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosEth0RxDMABDStart_ptr = 0x%08x\n\r", g_anosEth0RxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_ETHERNET0_RX_BD_BASEADDR = 0x%08x\n\r", ANOS_ETHERNET0_RX_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosEth1TxDMABDStart_ptr = 0x%08x\n\r", g_anosEth1TxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_ETHERNET1_TX_BD_BASEADDR = 0x%08x\n\r", ANOS_ETHERNET1_TX_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosEth1RxDMABDStart_ptr = 0x%08x\n\r", g_anosEth1RxDMABDStart_ptr);
		LOCAL_PRINTF("INF: ANOS_ETHERNET1_RX_BD_BASEADDR = 0x%08x\n\r", ANOS_ETHERNET1_RX_BD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosPbufStart_ptr = 0x%08x\n\r", g_anosPbufStart_ptr);
		LOCAL_PRINTF("INF: ANOS_PBUF_BUFFER_BASEADDR = 0x%08x\n\r", ANOS_PBUF_BUFFER_BASEADDR);
		LOCAL_PRINTF("INF: g_anosPktdStart_ptr = 0x%08x\n\r", g_anosPktdStart_ptr);
		LOCAL_PRINTF("INF: ANOS_PKTD_BASEADDR = 0x%08x\n\r", ANOS_PKTD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosStadStart_ptr = 0x%08x\n\r", g_anosStadStart_ptr);
		LOCAL_PRINTF("INF: ANOS_STAD_BASEADDR = 0x%08x\n\r", ANOS_STAD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTaskdStart_ptr = 0x%08x\n\r", g_anosTaskdStart_ptr);
		LOCAL_PRINTF("INF: ANOS_TASKD_BASEADDR = 0x%08x\n\r", ANOS_TASKD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTaskmdStart_ptr = 0x%08x\n\r", g_anosTaskmdStart_ptr);
		LOCAL_PRINTF("INF: ANOS_TASKMD_BASEADDR = 0x%08x\n\r", ANOS_TASKMD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTwTaskdStart_ptr = 0x%08x\n\r", g_anosTwTaskdStart_ptr);
		LOCAL_PRINTF("INF: ANOS_TW_TASKD_BASEADDR = 0x%08x\n\r", ANOS_TW_TASKD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTwTaskmdStart_ptr = 0x%08x\n\r", g_anosTwTaskmdStart_ptr);
		LOCAL_PRINTF("INF: ANOS_TW_TASKMD_BASEADDR = 0x%08x\n\r", ANOS_TW_TASKMD_BASEADDR);
		LOCAL_PRINTF("INF: g_anosScInfo_ptr = 0x%08x\n\r", g_anosScInfo_ptr);
		LOCAL_PRINTF("INF: ANOS_SCINFO_BASEADDR = 0x%08x\n\r", ANOS_SCINFO_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTminfo_ptr = 0x%08x\n\r", g_anosTminfo_ptr);
		LOCAL_PRINTF("INF: ANOS_TMINFO_BASEADDR = 0x%08x\n\r", ANOS_TMINFO_BASEADDR);
		LOCAL_PRINTF("INF: g_anosSvcMsg_ptr = 0x%08x\n\r", g_anosSvcMsg_ptr);
		LOCAL_PRINTF("INF: ANOS_SVCMSG_BASEADDR = 0x%08x\n\r", ANOS_SVCMSG_BASEADDR);
		LOCAL_PRINTF("INF: g_anosTwTim_ptr = 0x%08x\n\r", g_anosTwTim_ptr);
		LOCAL_PRINTF("INF: ANOS_TWTIM_BASEADDR = 0x%08x\n\r", ANOS_TWTIM_BASEADDR);

		// LOCAL_PRINTF("INF: g_anosSysMemPool addr = 0x%08x\n\r", &g_anosSysMemPool);
#if (ANOS_SGDMA_INIT_TEST_ENABLE)
		ANOS_MP_TEST_MPD_Init();
#endif

		//* Heap test
		tmp_ptr = anos_calloc(1, 1024);
		if (tmp_ptr >= ANOS_SYSMP_REGION_BASEADDR && tmp_ptr <= ANOS_SYSMEMORY_HIGHADDR)
		{
			LOCAL_PRINTF("ERR: System memory heap Error!\n\r");
			LOCAL_PRINTF("ERR: tmp_ptr addr = 0x%08x out of range\n\r", tmp_ptr);
			anos_free(tmp_ptr);
			return (ANOS_ERROR);
		}
		anos_free(tmp_ptr);

		//* ANOS System Memory Check
		tmp_ptr = (uint8_t *)&g_anosSysMemPool;
		uint32_t ix = 0;
		for (ix = 0; ix < ANOS_SYSMEMORY_SIZE; ix++)
		{
			*(tmp_ptr + ix) = ANOS_MEM_POOL_INIT_TEST_VAL;
		}
		ANOS_DCacheFlushRange(tmp_ptr, ANOS_SYSMEMORY_SIZE);

		for (ix = 0; ix < ANOS_SYSMEMORY_SIZE; ix++)
		{
			if (*(tmp_ptr + ix) != (uint8_t)(ANOS_MEM_POOL_INIT_TEST_VAL & 0xff))
			{
				LOCAL_PRINTF("ERR: System memory check Error!\n\r");
				return (ANOS_ERROR);
			}
			else
			{
				if ((uint32_t)(ix & 0x00ffffff) == 0)
				{
					LOCAL_PRINTF("INF: System memory checking...\n\r");
				}
			}
		}
		LOCAL_PRINTF("INF: System memory check OK\n\r");

		//* 起始地址校验
		ANOS_DASSERT(g_anosRATTxDMABDStart_ptr == ANOS_RAT_TX_DMA_BD_BASEADDR
						 /**/
						 || g_anosCATTxDMABDStart_ptr == ANOS_CAT_TX_DMA_BD_BASEADDR
						 /**/
						 || g_anosRxDMABDStart_ptr == ANOS_RX_DMA_BD_BASEADDR
						 /**/
						 || g_anosEth0TxDMABDStart_ptr == ANOS_ETHERNET0_TX_BD_BASEADDR
						 /**/
						 || g_anosEth0RxDMABDStart_ptr == ANOS_ETHERNET0_RX_BD_BASEADDR
						 /**/
						 || g_anosEth1TxDMABDStart_ptr == ANOS_ETHERNET1_TX_BD_BASEADDR
						 /**/
						 || g_anosEth1RxDMABDStart_ptr == ANOS_ETHERNET1_RX_BD_BASEADDR
						 /**/
						 || g_anosPbufStart_ptr == ANOS_PBUF_BUFFER_BASEADDR
						 /**/
						 || g_anosPktdStart_ptr == ANOS_PKTD_BASEADDR
						 /**/
						 || g_anosStadStart_ptr == ANOS_STAD_BASEADDR
						 /**/
						 || g_anosTaskdStart_ptr == ANOS_TASKD_BASEADDR
						 /**/
						 || g_anosTaskmdStart_ptr == ANOS_TASKMD_BASEADDR
						 /**/
						 || g_anosTwTaskdStart_ptr == ANOS_TW_TASKD_BASEADDR
						 /**/
						 || g_anosTwTaskmdStart_ptr == ANOS_TW_TASKMD_BASEADDR
						 /**/
						 || g_anosScInfo_ptr == ANOS_SCINFO_BASEADDR
						 /**/
						 || g_anosTminfo_ptr == ANOS_TMINFO_BASEADDR
						 /**/
						 || g_anosSvcMsg_ptr == ANOS_SVCMSG_BASEADDR
						 /**/
						 || g_anosTwTim_ptr == ANOS_TWTIM_BASEADDR,
					 "ERR: ANOS_Memory_Pool_Init Error\n\r",
					 ANOS_ERROR);

		return (ANOS_EOK);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
