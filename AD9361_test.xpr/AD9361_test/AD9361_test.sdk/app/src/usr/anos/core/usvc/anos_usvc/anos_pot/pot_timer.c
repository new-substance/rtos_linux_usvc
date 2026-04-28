//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-04 17:07:24
 * File Name: pot_timer.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-04
 * ------------------
 * Description:
 * 上电测试软件计时器
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "pot_timer.h"
#include "anostwtim.h"
#include "anostime_ex.h"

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

	/**
	 * @brief 测试计时器0
	 */
	static anos_twtim_t *fg_testTimer0_ptr = ANOS_NULL;
	/**
	 * @brief 测试计时器1
	 */
	static anos_twtim_t *fg_testTimer1_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void timer0_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	static void timer1_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 计时器0回调函数
	 * @param f_thisTimer_ptr 计时器对象指针
	 * @param f_usrPara_ptr 用户参数指针
	 * @return 无
	 * @note 打印调试信息和当前CPU时间
	 */
	static void timer0_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: test timer0_callback!\n\r");
		LOCAL_PRINTF("INF: Cur CPU Time: %d ms!\n\r", (uint32_t)anos_get_gtime_ms());
	}

	/**
	 * @brief 计时器1回调函数
	 * @param f_thisTimer_ptr 计时器对象指针
	 * @param f_usrPara_ptr 用户参数指针
	 * @return 无
	 * @note 打印调试信息
	 */
	static void timer1_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: test timer1_callback!\n\r");
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化上电计时器任务
	 * @param thisSvc_ptr 微服务描述符指针
	 *        有效参数:
	 *        - \b anos_usvcd_t 微服务描述符
	 * @return anos_err_t 初始化结果
	 * @note 初始化并启动两个计时器,分别以1秒和10秒周期运行
	 */
	anos_err_t Pot_Timer_Init(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		fg_testTimer0_ptr = anos_twtim_alloc();
		if (fg_testTimer0_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(fg_testTimer0_ptr,
							anos_time_twtim_set_abs_ms(1000),
							e_twtimCountMode_up,
							e_twtim_ctype_float,
							ANOS_NULL,
							timer0_callback,
							ANOS_NULL);
		r |= anos_twtim_add(fg_testTimer0_ptr);
		r |= anos_twtim_it_enable(fg_testTimer0_ptr);
		r |= anos_twtim_autoreload_enable(fg_testTimer0_ptr);
		r |= anos_twtim_start(fg_testTimer0_ptr);

		fg_testTimer1_ptr = anos_twtim_alloc();
		if (fg_testTimer1_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(fg_testTimer1_ptr,
							anos_time_twtim_set_abs_ms(10000),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							timer1_callback,
							ANOS_NULL);
		r |= anos_twtim_add(fg_testTimer1_ptr);
		r |= anos_twtim_it_enable(fg_testTimer1_ptr);
		r |= anos_twtim_autoreload_enable(fg_testTimer1_ptr);
		r |= anos_twtim_start(fg_testTimer1_ptr);

		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 逆初始化上电计时器任务
	 * @param thisSvc_ptr 微服务描述符指针
	 *        有效参数:
	 *        - \b anos_usvcd_t 微服务描述符
	 * @return anos_err_t 逆初始化结果
	 * @note 删除并释放两个计时器资源
	 */
	anos_err_t Pot_Timer_Deinit(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		r |= anos_twtim_del(fg_testTimer0_ptr);
		r |= anos_twtim_del(fg_testTimer1_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
