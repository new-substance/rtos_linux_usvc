//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-26 20:50:49
 * File Name: anostime_ex.h
 * Module Name: ANOS 时间拓展
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-26
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTIME_EX_H_PROTECT
#define __ANOSTIME_EX_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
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

	/**
	 * @brief 将用户指定的绝对时间(毫秒)转换为时间轮的tick值
	 * @param f_time 用户设定的任务绝对时间,单位:毫秒(ms)
	 * @return anos_tick_t 转换后的时间轮tick值
	 *         - 成功时:返回计算得到的tick值
	 *         - 失败时:返回0(当时间单位配置无效时)
	 * @note 该函数根据系统默认时间单位(ANOS_KTIM_LOAD_UNIT_DEFAULT)进行转换:
	 *       - e_timeUnit_ns:纳秒,tick = (f_time * 1,000,000) / ANOS_KTIM_LOAD_VAL_DEFAULT
	 *       - e_timeUnit_us:微秒,tick = (f_time * 1,000) / ANOS_KTIM_LOAD_VAL_DEFAULT
	 *       - e_timeUnit_ms:毫秒,tick = f_time / ANOS_KTIM_LOAD_VAL_DEFAULT
	 *       - e_timeUnit_s:秒,tick = (f_time / 1,000) / ANOS_KTIM_LOAD_VAL_DEFAULT
	 *       - 默认情况:若单位未定义,打印错误信息并返回0
	 *       转换结果受ANOS_KTIM_LOAD_VAL_DEFAULT(时间轮周期长度)影响.
	 */
	ANOS_INLINE anos_tick_t anos_absolute_ms_to_tick(const anos_time_t f_time)
	{
		anos_tick_t r_tick;

		switch (ANOS_KTIM_LOAD_UNIT_DEFAULT)
		{
		case e_timeUnit_ns:
		{
			r_tick = (anos_tick_t)(((float)(f_time) * 1000000.0) / ANOS_KTIM_LOAD_VAL_DEFAULT);
			break;
		}
		case e_timeUnit_us:
		{
			r_tick = (anos_tick_t)(((float)(f_time) * 1000.0) / ANOS_KTIM_LOAD_VAL_DEFAULT);
			break;
		}
		case e_timeUnit_ms:
		{
			r_tick = (anos_tick_t)(((float)(f_time) / 1.0) / ANOS_KTIM_LOAD_VAL_DEFAULT);
			break;
		}
		case e_timeUnit_s:
		{
			r_tick = (anos_tick_t)(((float)(f_time) / 1000.0) / ANOS_KTIM_LOAD_VAL_DEFAULT);
			break;
		}
		default:
		{
			LOCAL_PRINTF("ERR: Absolute_ms_To_Tick: Error Type!\n\r");
			return 0;
			break;
		}
		}

		return r_tick;
	}

	/**
	 * @brief 将用户指定的绝对时间(毫秒)转换为 时间轮(tw) 的tick值
	 * @note 如果指定值过小会被置为 1 tick ( 1 * [ANOS_KTIM_LOAD_UNIT_DEFAULT] )
	 */
	ANOS_INLINE anos_tick_t anos_time_tw_set_abs_ms(anos_time_t f_ms)
	{
		anos_tick_t r_tick = 0;
		uint64_t tmpT = 0;
		tmpT = (anos_tick_t)anos_absolute_ms_to_tick(f_ms);
		if (tmpT > 0)
		{
			r_tick = tmpT;
		}
		else
		{
			LOCAL_PRINTF("CWR: time_tw_set_abs_ms time less than 1 tick!\n\r");
			r_tick = 1;
		}
		return r_tick;
	}

	/**
	 * @brief 将用户指定的绝对时间(毫秒)转换为 软件定时器(twtim) 的tick值
	 * @note 如果指定值过小会被置为 1 tick ( 1 * ANOS_TWTIM_DRIVER_PERIOD_DEFAULT [ANOS_KTIM_LOAD_UNIT_DEFAULT] )
	 */
	ANOS_INLINE anos_tick_t anos_time_twtim_set_abs_ms(anos_time_t f_ms)
	{
		anos_tick_t r_tick = 0;
		uint64_t tmpT = 0;
		tmpT = (anos_tick_t)anos_absolute_ms_to_tick(f_ms) / ANOS_TWTIM_DRIVER_PERIOD_DEFAULT;
		if (tmpT > 0)
		{
			r_tick = tmpT;
		}
		else
		{
			LOCAL_PRINTF("CWR: time_twtim_set_abs_ms time less than 1 tick!\n\r");
			r_tick = 1;
		}
		return r_tick;
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTIME_EX_H_PROTECT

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
