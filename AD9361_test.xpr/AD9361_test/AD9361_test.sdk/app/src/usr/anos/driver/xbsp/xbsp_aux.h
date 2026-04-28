//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-10 14:03:17
 * File Name: xbsp_aux.h
 * Module Name: ANOS Aux API
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-10
 * ------------------
 * Description:
 * ANOS PL 辅助模块 API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_AUX_H_PROTECT
#define __XBSP_AUX_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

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

// aaio reg
#define XBSP_AAIO_BASEADDR XPAR_H_AUX_MODULE_M_AAIO_0_BASEADDR
#define XBSP_AAIO_REG_0_OFFSET 0	   // In Bytes PS Read Only
#define XBSP_AAIO_REG_1_OFFSET (1 * 4) // In Bytes PS Read Only
#define XBSP_AAIO_REG_2_OFFSET (2 * 4) // In Bytes PS Write Or Read
#define XBSP_AAIO_REG_3_OFFSET (3 * 4) // In Bytes PS Write Or Read

#define XBSP_AAIO_REG_0_ADDR (XBSP_AAIO_BASEADDR + XBSP_AAIO_REG_0_OFFSET)
#define XBSP_AAIO_REG_1_ADDR (XBSP_AAIO_BASEADDR + XBSP_AAIO_REG_1_OFFSET)
#define XBSP_AAIO_REG_2_ADDR (XBSP_AAIO_BASEADDR + XBSP_AAIO_REG_2_OFFSET)
#define XBSP_AAIO_REG_3_ADDR (XBSP_AAIO_BASEADDR + XBSP_AAIO_REG_3_OFFSET)

	//* XBSP_AAIO_REG_0
#define XBSP_AUX_PL_RESET_GOOD_MASK (ANOS_BIT0)

	//* XBSP_AAIO_REG_1 (R)

	//* XBSP_AAIO_REG_2
#define XBSP_AUX_HASCH_BEACON_UPDATE_MASK (ANOS_BIT3)
#define XBSP_AUX_SGDMA_WORK_MOD_MASK (ANOS_BIT1 | ANOS_BIT2)
/* */ #define XBSP_AUX_SGDMA_WORK_MOD (0)
/* */ #define XBSP_AUX_SGDMA_RAT_ECHO_MOD (ANOS_BIT1)
/* */ #define XBSP_AUX_SGDMA_CAT_ECHO_MOD (ANOS_BIT2)
#define XBSP_AUX_AD9361_CFG_DONE_MASK (ANOS_BIT0)

	//* XBSP_AAIO_REG_3 (R)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t XBSP_Aux_Set_HASCH_Beacon_Update(anos_bool_t f_isEnable);
	extern anos_bool_t XBSP_Aux_Get_HASCH_Beacon_Update(void);
	extern anos_err_t XBSP_Aux_Set_AD9361_Cfg_Done(anos_bool_t f_is9361CfgOK);
	extern anos_bool_t XBSP_Aux_Get_AD9361_Cfg_Done(void);
	extern anos_err_t XBSP_Aux_Set_SGDMA_Work_Mod(uint32_t f_dmaMode);
	extern uint32_t XBSP_Aux_Get_SGDMA_Work_Mod(void);

	extern anos_bool_t XBSP_Aux_Get_PL_Reset_Good(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_AUX_H_PROTECT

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
