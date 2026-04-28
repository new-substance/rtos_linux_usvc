//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-24 12:27:55
 * File Name: xbsp_scugic.h
 * Module Name: xbsp_scugic
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-24
 * ------------------
 * Description:
 * SCUGIC操作和初始化驱动,其余各外设的初始化均在其对应驱动内完成,这里仅初始化GIC和各种
 * 外设中断,因为要初始化外设中断,注意要在初始化完外设后调用
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_SCUGIC_H_PROTECT
#define __XBSP_SCUGIC_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xscugic.h"
#include "xparameters.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/*-------------------------------------------------------*\
						   Define
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern XScuGic g_scugic;

	extern anos_err_t XBSP_SCUGIC_Init(void);
	extern void XBSP_SCUGIC_Route_SPI_To_CPU1(u32 IntrId);
	extern int XBSP_SCUGIC_Connect_Route_SPI(XScuGic *InstancePtr,
											 u32 Int_Id,
											 Xil_InterruptHandler Handler,
											 void *CallBackRef);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_SCUGIC_H_PROTECT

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
