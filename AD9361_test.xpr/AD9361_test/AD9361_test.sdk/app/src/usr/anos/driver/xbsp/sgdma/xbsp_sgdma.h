//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-23 10:46:10
 * File Name: xbsp_sgdma.h
 * Module Name: xbsp_sgdma
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-23
 * ------------------
 * Description:
 * SG-DMA 驱动
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __SGDMA_H_PROTECT
#define __SGDMA_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xaxidma.h"
#include "anospktd.h"
#include "xbsp_aux.h"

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

	/*-------------------------------------------------------*\
						   Define
	\*-------------------------------------------------------*/

#define XBSP_AXIDMA_RAT_TX_DEV_ID XPAR_H_Z7_CTRL_MATRIX_IP_AXIDMA_RAT_TX_DMA_DEVICE_ID
#define XBSP_AXIDMA_RX_DEV_ID XPAR_H_Z7_CTRL_MATRIX_IP_AXIDMA_RX_DMA_DEVICE_ID
#define XBSP_AXIDMA_CAT_TX_DEV_ID XPAR_H_Z7_CTRL_MATRIX_IP_AXIDMA_CAT_TX_DMA_DEVICE_ID

#define XBSP_AXIDMA_RAT_TX_INTR_ID XPAR_FABRIC_H_Z7_CTRL_MATRIX_IP_AXIDMA_RAT_TX_DMA_MM2S_INTROUT_INTR
#define XBSP_AXIDMA_RX_INTR_ID XPAR_FABRIC_H_Z7_CTRL_MATRIX_IP_AXIDMA_RX_DMA_S2MM_INTROUT_INTR
#define XBSP_AXIDMA_CAT_TX_INTR_ID XPAR_FABRIC_H_Z7_CTRL_MATRIX_IP_AXIDMA_CAT_TX_DMA_MM2S_INTROUT_INTR

//* SGDMA工作模式设置
#define XBSP_SGDMA_WORK_MOD XBSP_AUX_SGDMA_WORK_MOD
#define XBSP_SGDMA_RAT_ECHO_MOD XBSP_AUX_SGDMA_RAT_ECHO_MOD
#define XBSP_SGDMA_CAT_ECHO_MOD XBSP_AUX_SGDMA_CAT_ECHO_MOD

//* DMA SG模式下单次请求BD上限
#define XBSP_SGDMA_RAT_TX_MTU (1600U)
#define XBSP_SGDMA_RAT_TX_FIFO_LIMIT_IN_BYTES (4096 * 8)
#define XBSP_SGDMA_RAT_TX_FIFO_LIMIT_IN_FRAME (XBSP_SGDMA_RAT_TX_FIFO_LIMIT_IN_BYTES / XBSP_SGDMA_RAT_TX_MTU)

#define XBSP_SGDMA_RAT_TX_BD_MAXNUM_PER_TRANS (((ANOS_RAT_TX_DMA_BD_MAXNUM / 2) > (XBSP_SGDMA_RAT_TX_FIFO_LIMIT_IN_FRAME)) ? XBSP_SGDMA_RAT_TX_FIFO_LIMIT_IN_FRAME : (ANOS_RAT_TX_DMA_BD_MAXNUM / 2))
#define XBSP_SGDMA_RX_BD_MAXNUM_PER_TRANS (ANOS_RX_DMA_BD_MAXNUM / 2)
#define XBSP_SGDMA_CAT_TX_BD_MAXNUM_PER_TRANS (ANOS_CAT_TX_DMA_BD_MAXNUM / 2)

//* DMA 寄存器地址偏移
#define XBSP_SGDMA_BD_TRANS_LENGTH_REG_ADDR_OFFSET (0x1c)

//* DMA BD 传输长度掩码
#define XBSP_SGDMA_BD_TRANS_LENGTH_MASK (0x03ffffff)

	typedef void (*dma_it_handler_fun_ptr)(void *usrPara);

	/**
	 * @brief xbsp_sgdma_devd_t
	 * @param m_dmaInst_ptr DMA实例指针
	 * @param m_dmaDevID DMA设备ID
	 * @param m_dmaIntrID DMA中断ID
	 * @param m_dmaIntrCallbackNum DMA进入中断处理函数的次数
	 * @param m_dmaBDBufBaseaddr DMA BD存储池首地址
	 * @param m_dmaBDBufSize DMA BD存储池大小 (Byte)
	 * @param m_dmaBDBufNum DMA BD存储池块数
	 * @param m_damTxPktNum DMA 发送包数
	 * @param m_damRxPktNum DMA 接收包数
	 * @param m_dmaIntrPriority DMA 中断优先级
	 * @param m_dmaIntrTrigger DMA 中断触发类型
	 * @param m_dmaItHandler_ptr DMA 中断回调函数
	 * @note XBSP DMA设备描述符
	 */
	typedef struct
	{
		XAxiDma *m_dmaInst_ptr;
		uint32_t m_dmaDevID;
		uint32_t m_dmaIntrID;
		uint64_t m_dmaIntrCallbackNum;
		uint32_t m_dmaBDBufBaseaddr;
		uint32_t m_dmaBDBufSize; // In Byte
		uint32_t m_dmaBDBufNum;
		uint64_t m_damTxPktNum; // 无溢出保护
		uint64_t m_damRxPktNum; // 无溢出保护
		uint8_t m_dmaIntrPriority;
		uint8_t m_dmaIntrTrigger;
		dma_it_handler_fun_ptr m_dmaItHandler_ptr;

	} xbsp_sgdma_devd_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern XAxiDma g_sgdma_ratTx;
	extern XAxiDma g_sgdma_rx;
	extern XAxiDma g_sgdma_catTx;
	extern xbsp_sgdma_devd_t g_sgdma_d_ratTx;
	extern xbsp_sgdma_devd_t g_sgdma_d_rx;
	extern xbsp_sgdma_devd_t g_sgdma_d_catTx;

	extern anos_err_t XBSP_SGDMA_Init(void);
	extern anos_err_t XBSP_SGDMA_Set_Work_Mod(uint8_t f_workMod);

	extern anos_err_t XBSP_SGDMA_RAT_Tx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_rat_d_ptr, anos_queue_rat_transq_t *const f_ratTransQ_ptr); // (Out It) ItMask
	extern anos_err_t XBSP_SGDMA_CAT_Tx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_cat_d_ptr, anos_queue_cat_transq_t **f_catTransQ_pp);		  // (Out It) ItMask
	extern anos_err_t XBSP_SGDMA_Rx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_rx_d_ptr, anos_list_t *const f_rcvL_ptr, uint16_t f_rxMaxNum);  // (Out It) ItMask

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __SGDMA_H_PROTECT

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
