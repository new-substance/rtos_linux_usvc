//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-04-09 11:38:44
 * File Name: anosmsg_test.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-04-09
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
#include "anosmsg_test.h"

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
	 * @brief 服务消息测试初始化
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ANOS_Msg_Test_Init(void)
	{
		anos_err_t r = ANOS_EOK;
		r |= MSG_TEST_0_Svc_Usr_Init();
		r |= MSG_TEST_1_Svc_Usr_Init();
		r |= MSG_TEST_2_Svc_Usr_Init();
		r |= MSG_TEST_3_Svc_Usr_Init();

		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
			LOCAL_PRINTF("ERR: Msg_Test_Init Error\n\r");
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 服务消息测逆试初始化
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ANOS_Msg_Test_Deinit(void)
	{
		anos_err_t r = ANOS_EOK;
		r |= MSG_TEST_0_Svc_Usr_Deinit();
		r |= MSG_TEST_1_Svc_Usr_Deinit();
		r |= MSG_TEST_2_Svc_Usr_Deinit();
		r |= MSG_TEST_3_Svc_Usr_Deinit();

		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
			LOCAL_PRINTF("ERR: Msg_Test_Deinit Error\n\r");
		}
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++