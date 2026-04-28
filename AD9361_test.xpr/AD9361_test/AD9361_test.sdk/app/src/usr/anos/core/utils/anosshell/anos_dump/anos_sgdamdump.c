//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-06 20:14:04
 * File Name: anos_sgdamdump.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-06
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
#include "anos_sgdamdump.h"
#include "xbsp_sgdma.h"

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
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS_SGDMA_It_Info_Dump
	 * @param none
	 * @note 监视DMA中断测试相关日志
	 */
	void ANOS_SGDMA_It_Info_Dump(void)
	{
		XAxiDma_BdRing *tmpTxRing_ptr;
		XAxiDma_BdRing *tmpRxRing_ptr;
		uint32_t freeBDNum;

		tmpTxRing_ptr = XAxiDma_GetTxRing(g_sgdma_d_ratTx.m_dmaInst_ptr);
		freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpTxRing_ptr);
		LOCAL_PRINTF("g_sgdma_d_ratTx free bd = %d\n\r", freeBDNum);
		LOCAL_PRINTF("g_sgdma_d_ratTx callback times = %d\n\r", (uint32_t)g_sgdma_d_ratTx.m_dmaIntrCallbackNum);
		LOCAL_PRINTF("g_sgdma_d_ratTx tx pkt num = %d\n\r", (uint32_t)g_sgdma_d_ratTx.m_damTxPktNum);

		tmpTxRing_ptr = XAxiDma_GetTxRing(g_sgdma_d_catTx.m_dmaInst_ptr);
		freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpTxRing_ptr);
		LOCAL_PRINTF("g_sgdma_d_catTx free bd = %d\n\r", freeBDNum);
		LOCAL_PRINTF("g_sgdma_d_catTx callback times = %d\n\r", (uint32_t)g_sgdma_d_catTx.m_dmaIntrCallbackNum);
		LOCAL_PRINTF("g_sgdma_d_catTx tx pkt num = %d\n\r", (uint32_t)g_sgdma_d_catTx.m_damTxPktNum);

		tmpRxRing_ptr = XAxiDma_GetRxRing(g_sgdma_d_rx.m_dmaInst_ptr);
		freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpRxRing_ptr);
		LOCAL_PRINTF("g_sgdma_d_rx free bd = %d\n\r", freeBDNum);
		LOCAL_PRINTF("g_sgdma_d_rx hw bd = %d is ready to receive\n\r", g_sgdma_d_rx.m_dmaInst_ptr->RxBdRing->HwCnt);
		LOCAL_PRINTF("g_sgdma_d_rx callback times = %d\n\r", (uint32_t)g_sgdma_d_rx.m_dmaIntrCallbackNum);
		LOCAL_PRINTF("g_sgdma_d_rx rx pkt num = %d\n\r", (uint32_t)g_sgdma_d_rx.m_damRxPktNum);
	}

#ifdef __cplusplus
}
#endif // Compatible C++