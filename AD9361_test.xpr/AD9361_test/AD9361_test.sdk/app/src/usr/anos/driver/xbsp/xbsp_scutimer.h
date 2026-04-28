//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 16:36:21
 * File Name: xbsp_scutimer.h
 * Module Name: xbsp_scutimer
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * 内核私有计时器,用于为时间轮调度器和内核提供时间参考
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_SCUTIMER_H_PROTECT
#define __XBSP_SCUTIMER_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xscutimer.h"
#include "anostime.h"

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

#define XBSP_SCUTIMER_CLK_FREQ_HZ ANOS_TIME_KTIM_FREQ
#define XBSP_SCUTIMER_PERIOD_DEFAULT_VALUE XBSP_SCUTIMER_CLK_FREQ_HZ
	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/
	extern XScuTimer g_schScuTimer;					   // 全局调度 计时器
	extern uint32_t g_schScuTimerTickPeriod;		   // 全局调度 计时器周期时间(根据单位会取不同值)
	extern volatile uint32_t g_schScuTimerTick_unsafe; // 全局调度 计时器Tick

	extern anos_err_t XBSP_ScuTimer_Init(uint32_t f_loadTickTimeVal, anos_time_unit_t f_tickUnit);
	extern anos_err_t XBSP_ScuTimer_BWait_Unsafe(uint32_t f_waitTickVal);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_SCUTIMER_H_PROTECT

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