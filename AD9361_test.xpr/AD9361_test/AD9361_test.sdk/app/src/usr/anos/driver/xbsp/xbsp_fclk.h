//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-12 20:51:47
 * File Name: bsp_rst.h
 * Module Name: bst_rst
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-12
 * ------------------
 * Description:
 * BD内 FCLKx相关驱动
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_FRST_H_PROTECT
#define __XBSP_FRST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xil_io.h"
#include "xparameters.h"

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
						  Reg Define
	\*-------------------------------------------------------*/
#define XSLCR_BASEADDR XPS_SYS_CTRL_BASEADDR
#define XSLCR_LOCK_ADDR (XSLCR_BASEADDR + 0x00000004U)
#define XSLCR_UNLOCK_ADDR (XSLCR_BASEADDR + 0x00000008U)
#define XSLCR_FPGA_RST_CTRL_ADDR (XSLCR_BASEADDR + 0x00000240U)

#define XSLCR_LOCK_CODE 0x0000767BU
#define XSLCR_UNLOCK_CODE 0x0000DF0DU

#define XBSP_FCLK0_RST_MASK 0x00000001
#define XBSP_FCLK1_RST_MASK 0x00000002
#define XBSP_FCLK2_RST_MASK 0x00000004
#define XBSP_FCLK3_RST_MASK 0x00000008
#define XBSP_FCLKALL_RST_MASK 0x0000000F

#define XBSP_FCLK0_FREQ 100000000 // default 100MHz
#if (XBSP_FCLK0_FREQ < 50000000)
#warning XBSP_FCLK0_FREQ Not Recommand To This Val!
#endif
#define XBSP_FCLK1_FREQ 200000000 // default 200MHz
#if (XBSP_FCLK1_FREQ < 50000000)
#warning XBSP_FCLK1_FREQ Not Recommand To This Val!
#endif
#define XBSP_FCLK2_FREQ // NONE
#define XBSP_FCLK3_FREQ // NONE

#define FRST_NUM_0 (0)
#define FRST_NUM_1 (1)
#define FRST_NUM_2 (2)
#define FRST_NUM_3 (3)

#define FRST_TIME_US_UNIT (XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ / 1000000)
	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern void XBSP_FCLKx_Reset(uint8_t f_rst_num, uint32_t f_rstUs);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_FRST_H_PROTECT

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
