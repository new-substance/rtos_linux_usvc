//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-04 17:03:01
 * File Name: cmd_test.h
 * Module Name: ANOS 测试命令API
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-04
 * ------------------
 * Description:
 *       - 定义并注册测试命令,包括单参数(test_1p)和8参数(test_8p)命令
 *       - 单参数命令支持size32类型,打印参数及全局变量状态
 *       - 8参数命令支持bool/size8/size16/size32/float/string类型,打印所有参数值
 *       - 包含赋值命令(test_as_u32/u16/u8/f/b),验证参数赋值功能
 *       - 使用el_cmd_reg注册命令,依赖g_el_cmd_hashTable_ptr
 *       - 输出通过LOCAL_PRINTF,需XBSP_PSUart_Init初始化UART
 *       - 适配Zynq-7000 Cortex-A9,确保m_pBuf四字节对齐
 *       - 支持C++兼容,调试日志由DEBUG_LOCAL_LOG_OUTPUT控制
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __CMD_TEST_H_PROTECT
#define __CMD_TEST_H_PROTECT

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

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t anos_cmd_test_init(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __CMD_TEST_H_PROTECT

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