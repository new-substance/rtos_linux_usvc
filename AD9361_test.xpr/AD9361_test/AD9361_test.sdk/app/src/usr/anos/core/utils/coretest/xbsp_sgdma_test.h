//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-02 14:53:29
 * File Name: xbsp_sgdma_test.h
 * Module Name: XBSP SGDMA Test Code
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-02
 * ------------------
 * Description:
 * SGDMA 测试代码
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_SGDMA_TEST_H_PROTECT
#define __XBSP_SGDMA_TEST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosmp.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

#define XBSP_SGDMA_INIT_TEST_TX_STATIC_MEM (0) // 测试静态内存(直接指定位置)
#define XBSP_SGDMA_INIT_TEST_TX_ALLOC_MEM (1)  // 测试动态申请内存(使用Pktd Alloc分配)

// 初始化测试函数中每次SGDMA传输的数据包数量
#define XBSP_SGDMA_INIT_TEST_TX_PKT_NUM_PER_TRANS 1

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t XBSP_SGDMA_Init_Test(uint8_t f_testMod);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_SGDMA_TEST_H_PROTECT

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
