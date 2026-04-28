//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-26 13:35:51
 * File Name: main.c
 * Module Name: main
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-26
 * ------------------
 * Description:
 * CPU0 主函数
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include <stdio.h>
#include "platform.h"
#include "amp_printf.h"
#include "amp_service.h"
#include "anos.h"
#include "elshell.h"
#include "xbsp_creg.h"
#include "xbsp_scugic.h"

#include "mailbox.h"
#include "mb_constants.h"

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

/*--------------------------------------------------*\
					Main Function
\*--------------------------------------------------*/

int main(void)
{
	anos_err_t r = ANOS_EOK;

	r = amp_sys_init();
	if (XST_FAILURE == r)
	{
		LOCAL_PRINTF("ERR: AMP INIT FAILED\n");
	}

	/*---------------*\
	   Platform Init
	\*---------------*/
	init_platform();

#if (ANOS_USRCFG_USE_CACHE == 1)
	Xil_ICacheEnable();
	Xil_DCacheEnable();
#else
	Xil_ICacheDisable();
	Xil_DCacheDisable();
#endif

	/*---------------*\
	   ANOS Init
	\*---------------*/
	r = ANOS_System_Init();
	if (r != ANOS_EOK)
	{
		LOCAL_PRINTF("ERR: Plantform Init Error!\n\r");
	}

	/*---------------*\
	   Usr Code Strat
	\*---------------*/
	r = mailbox_init();
	if (XST_FAILURE == r)
	{
		LOCAL_PRINTF("ERR: AMP INIT FAILED\n");
	}

	r = ANOS_DBG_Timer_Creat();
	if (r != ANOS_EOK)
	{
		LOCAL_PRINTF("ERR: ANOS_DBG_Timer_Creat Error!\n\r");
	}

	//* User Logic Start
	while (1)
	{
		//... USR Code
		/*-------------------*\
			  Usr Code End
		\*-------------------*/

		// l0: 主线程任务调度
		 r = ANOS_Task_Dispatch();
		 if (r != ANOS_EOK)
		 {
		 	LOCAL_PRINTF("ERR: Task Dispatch in main Error!\n\r");
		 }

		//* shell 处理
		// if (ELShell_Dispatch() != e_el_eok)
		// {
		// 	LOCAL_PRINTF("ERR: ELShell Dispatch in main Error!\n\r");
		// }
	}

	r = ANOS_DBG_Timer_Destroy();
	if (r != ANOS_EOK)
	{
		LOCAL_PRINTF("ERR: ANOS_DBG_Timer_Destroy Error!\n\r");
	}

	cleanup_platform();
	Xil_ICacheDisable();
	Xil_DCacheDisable();
	return 0;
}
