//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:21:38
 * File Name: anostime.h
 * Module Name: anos time
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * anos内核时间处理组件,与 KGTS 四种Timer相关
 * 注意:
 * 1. 在使用ttim和相关计数时要注意计时器的溢出状况
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTIME_H_PROTECT
#define __ANOSTIME_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xtime_l.h"
#include "hasch.h"
#include "hasch_usr.h"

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

#define ANOS_TIME_GTIM_FREQ (XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / 2) // Global Timer 工作时钟
#define ANOS_TIME_STIM_FREQ HASCH_WORK_FREQ							  // Synchronous Timer 工作时钟
#define ANOS_TIME_TTIM_FREQ HASCH_WORK_FREQ							  // Timer Slice Offset Timer 工作时钟
#define ANOS_TIME_KTIM_FREQ (XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / 2) // Kernel Timer 工作时钟

// Global Timer 偏移地址
#define GTIMER_BASEADDR XPAR_GLOBAL_TMR_BASEADDR
#define GTIMER_COUNTER_LOWER_OFFSET 0x00U
#define GTIMER_COUNTER_UPPER_OFFSET 0x04U
#define GTIMER_CONTROL_OFFSET 0x08U

#define anos_time_after(a, b) ((anos_time_t)(a) > (anos_time_t)(b))		 // 判断时间点a是否在时间点b之后
#define anos_time_after_eq(a, b) ((anos_time_t)(a) >= (anos_time_t)(b))	 // 判断时间点a是否在时间点b之后
#define anos_time_before(a, b) ((anos_time_t)(a) < (anos_time_t)(b))	 // 判断时间点a是否在时间点b之前
#define anos_time_before_eq(a, b) ((anos_time_t)(a) <= (anos_time_t)(b)) // 判断时间点a是否在时间点b之前

//* Val to Time (不安全,直接舍弃尾数)
#define anos_gtime_val_to_s(val) ((anos_time_t)((anos_time_t)(val) * 1.0f / ANOS_TIME_GTIM_FREQ))			// 不安全,直接舍弃尾数
#define anos_gtime_val_to_ms(val) ((anos_time_t)((anos_time_t)(val) * 1000.0f / ANOS_TIME_GTIM_FREQ))		// 不安全,直接舍弃尾数
#define anos_gtime_val_to_us(val) ((anos_time_t)((anos_time_t)(val) * 1000000.0f / ANOS_TIME_GTIM_FREQ))	// 不安全,直接舍弃尾数
#define anos_gtime_val_to_ns(val) ((anos_time_t)((anos_time_t)(val) * 1000000000.0f / ANOS_TIME_GTIM_FREQ)) // 不安全,直接舍弃尾数
#define anos_stime_val_to_s(val) ((anos_time_t)((anos_time_t)(val) * 1.0f / ANOS_TIME_STIM_FREQ))			// 不安全,直接舍弃尾数
#define anos_stime_val_to_ms(val) ((anos_time_t)((anos_time_t)(val) * 1000.0f / ANOS_TIME_STIM_FREQ))		// 不安全,直接舍弃尾数
#define anos_stime_val_to_us(val) ((anos_time_t)((anos_time_t)(val) * 1000000.0f / ANOS_TIME_STIM_FREQ))	// 不安全,直接舍弃尾数
#define anos_stime_val_to_ns(val) ((anos_time_t)((anos_time_t)(val) * 1000000000.0f / ANOS_TIME_STIM_FREQ)) // 不安全,直接舍弃尾数
#define anos_ttime_val_to_s(val) ((anos_time_t)((anos_time_t)(val) * 1.0f / ANOS_TIME_TTIM_FREQ))			// 不安全,直接舍弃尾数
#define anos_ttime_val_to_ms(val) ((anos_time_t)((anos_time_t)(val) * 1000.0f / ANOS_TIME_TTIM_FREQ))		// 不安全,直接舍弃尾数
#define anos_ttime_val_to_us(val) ((anos_time_t)((anos_time_t)(val) * 1000000.0f / ANOS_TIME_TTIM_FREQ))	// 不安全,直接舍弃尾数
#define anos_ttime_val_to_ns(val) ((anos_time_t)((anos_time_t)(val) * 1000000000.0f / ANOS_TIME_TTIM_FREQ)) // 不安全,直接舍弃尾数
#define anos_ktime_val_to_s(val) ((anos_time_t)((anos_time_t)(val) * 1.0f / ANOS_TIME_KTIM_FREQ))			// 不安全,直接舍弃尾数
#define anos_ktime_val_to_ms(val) ((anos_time_t)((anos_time_t)(val) * 1000.0f / ANOS_TIME_KTIM_FREQ))		// 不安全,直接舍弃尾数
#define anos_ktime_val_to_us(val) ((anos_time_t)((anos_time_t)(val) * 1000000.0f / ANOS_TIME_KTIM_FREQ))	// 不安全,直接舍弃尾数
#define anos_ktime_val_to_ns(val) ((anos_time_t)((anos_time_t)(val) * 1000000000.0f / ANOS_TIME_KTIM_FREQ)) // 不安全,直接舍弃尾数

//* Time to Val
#define anos_gtime_s_to_val(s) ((anos_time_t)((anos_time_t)(s) * ANOS_TIME_GTIM_FREQ / 1.0f))			  // 不安全,直接舍弃尾数
#define anos_gtime_ms_to_val(ms) ((anos_time_t)((anos_time_t)(ms) * ANOS_TIME_GTIM_FREQ / 1000.0f))		  // 不安全,直接舍弃尾数
#define anos_gtime_us_to_val(us) ((anos_time_t)((anos_time_t)(us) * ANOS_TIME_GTIM_FREQ / 1000000.0f))	  // 不安全,直接舍弃尾数
#define anos_gtime_ns_to_val(ns) ((anos_time_t)((anos_time_t)(ns) * ANOS_TIME_GTIM_FREQ / 1000000000.0f)) // 不安全,直接舍弃尾数
#define anos_stime_s_to_val(s) ((anos_time_t)((anos_time_t)(s) * ANOS_TIME_STIM_FREQ / 1.0f))			  // 不安全,直接舍弃尾数
#define anos_stime_ms_to_val(ms) ((anos_time_t)((anos_time_t)(ms) * ANOS_TIME_STIM_FREQ / 1000.0f))		  // 不安全,直接舍弃尾数
#define anos_stime_us_to_val(us) ((anos_time_t)((anos_time_t)(us) * ANOS_TIME_STIM_FREQ / 1000000.0f))	  // 不安全,直接舍弃尾数
#define anos_stime_ns_to_val(ns) ((anos_time_t)((anos_time_t)(ns) * ANOS_TIME_STIM_FREQ / 1000000000.0f)) // 不安全,直接舍弃尾数
#define anos_ttime_s_to_val(s) ((anos_time_t)((anos_time_t)(s) * ANOS_TIME_TTIM_FREQ / 1.0f))			  // 不安全,直接舍弃尾数
#define anos_ttime_ms_to_val(ms) ((anos_time_t)((anos_time_t)(ms) * ANOS_TIME_TTIM_FREQ / 1000.0f))		  // 不安全,直接舍弃尾数
#define anos_ttime_us_to_val(us) ((anos_time_t)((anos_time_t)(us) * ANOS_TIME_TTIM_FREQ / 1000000.0f))	  // 不安全,直接舍弃尾数
#define anos_ttime_ns_to_val(ns) ((anos_time_t)((anos_time_t)(ns) * ANOS_TIME_TTIM_FREQ / 1000000000.0f)) // 不安全,直接舍弃尾数
#define anos_ktime_s_to_val(s) ((anos_time_t)((anos_time_t)(s) * ANOS_TIME_KTIM_FREQ / 1.0f))			  // 不安全,直接舍弃尾数
#define anos_ktime_ms_to_val(ms) ((anos_time_t)((anos_time_t)(ms) * ANOS_TIME_KTIM_FREQ / 1000.0f))		  // 不安全,直接舍弃尾数
#define anos_ktime_us_to_val(us) ((anos_time_t)((anos_time_t)(us) * ANOS_TIME_KTIM_FREQ / 1000000.0f))	  // 不安全,直接舍弃尾数
#define anos_ktime_ns_to_val(ns) ((anos_time_t)((anos_time_t)(ns) * ANOS_TIME_KTIM_FREQ / 1000000000.0f)) // 不安全,直接舍弃尾数

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief anos 时间单位枚举
	 * @param anos_time_unit_t
	 *        有效参数:
	 *        - \b e_timeUnit_ns
	 *        - \b e_timeUnit_us
	 *        - \b e_timeUnit_ms
	 *        - \b e_timeUnit_s
	 */
	typedef enum anos_time_unit
	{
		e_timeUnit_ns = 0,
		e_timeUnit_us,
		e_timeUnit_ms,
		e_timeUnit_s
	} anos_time_unit_t;

	typedef uint64_t anos_time_t; // 时间类型
	typedef uint64_t anos_tick_t; // tick类型

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	//* TTIM and KTIM Tick Ctrl

	extern anos_tick_t anos_get_ttick(void);
	extern void anos_clear_ttick(void);					   // It En
	extern void anos_clear_ttick_itmask(void);			   // It Mask
	extern void anos_add_ttick(void);					   // It En
	extern void anos_add_ttick_itmask(void);			   // It Mask
	extern void anos_minus_ttick(void);					   // It En
	extern void anos_minus_ttick_itmask(void);			   // It Mask
	extern void anos_set_ttick(anos_tick_t f_tick);		   // It En
	extern void anos_set_ttick_itmask(anos_tick_t f_tick); // It Mask

	extern anos_tick_t anos_get_ktick(void);
	extern void anos_clear_ktick(void);					   // It En
	extern void anos_clear_ktick_itmask(void);			   // It Mask
	extern void anos_add_ktick(void);					   // It En
	extern void anos_add_ktick_itmask(void);			   // It Mask
	extern void anos_minus_ktick(void);					   // It En
	extern void anos_minus_ktick_itmask(void);			   // It Mask
	extern void anos_set_ktick(anos_tick_t f_tick);		   // It En
	extern void anos_set_ktick_itmask(anos_tick_t f_tick); // It Mask

	/**
	 * @brief 获取 Global Timer 计数值
	 * @return anos_tick_t in cnt
	 */
	ANOS_INLINE anos_tick_t anos_get_gcnt(void)
	{
		anos_time_t gTimValTmp;
		uint32_t gTimValHigh;
		uint32_t gTimValLow;

		gTimValHigh = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_UPPER_OFFSET);
		gTimValLow = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_LOWER_OFFSET);
		gTimValTmp = (((anos_time_t)gTimValHigh) << 32U) | (anos_time_t)gTimValLow;
		return gTimValTmp;
	}

	/**
	 * @brief 获取 Global Timer 时间
	 * @return anos_time_t in s
	 */
	ANOS_INLINE anos_time_t anos_get_gtime_s(void)
	{
		anos_time_t gTimValTmp;
		float gTim_s_sflt;
		anos_time_t gTim_s;
		uint32_t gTimValHigh;
		uint32_t gTimValLow;

		gTimValHigh = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_UPPER_OFFSET);
		gTimValLow = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_LOWER_OFFSET);
		gTimValTmp = (((anos_time_t)gTimValHigh) << 32U) | (anos_time_t)gTimValLow;
		// gTim_s_sflt = gTimValTmp * (float)(1.0f / ANOS_TIME_GTIM_FREQ);
		gTim_s_sflt = anos_gtime_val_to_s(gTimValTmp);
		gTim_s = (anos_time_t)(gTim_s_sflt);
		return gTim_s;
	}
	/**
	 * @brief 获取 Global Timer 时间
	 * @return anos_time_t in ms
	 */
	ANOS_INLINE anos_time_t anos_get_gtime_ms(void)
	{
		anos_time_t gTimValTmp;
		float gTim_ms_sflt;
		anos_time_t gTim_ms;
		uint32_t gTimValHigh;
		uint32_t gTimValLow;

		gTimValHigh = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_UPPER_OFFSET);
		gTimValLow = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_LOWER_OFFSET);
		gTimValTmp = (((anos_time_t)gTimValHigh) << 32U) | (anos_time_t)gTimValLow;
		// gTim_ms_sflt = gTimValTmp * (float)(1000.0f / ANOS_TIME_GTIM_FREQ);
		gTim_ms_sflt = anos_gtime_val_to_ms(gTimValTmp);
		gTim_ms = (anos_time_t)(gTim_ms_sflt);
		return gTim_ms;
	}
	/**
	 * @brief 获取 Global Timer 时间
	 * @return anos_time_t in us
	 */
	ANOS_INLINE anos_time_t anos_get_gtime_us(void)
	{
		anos_time_t gTimValTmp;
		float gTim_us_sflt;
		anos_time_t gTim_us;
		uint32_t gTimValHigh;
		uint32_t gTimValLow;

		gTimValHigh = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_UPPER_OFFSET);
		gTimValLow = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_LOWER_OFFSET);
		gTimValTmp = (((anos_time_t)gTimValHigh) << 32U) | (anos_time_t)gTimValLow;
		// gTim_us_sflt = gTimValTmp * (float)(1000000.0f / ANOS_TIME_GTIM_FREQ);
		gTim_us_sflt = anos_gtime_val_to_us(gTimValTmp);
		gTim_us = (anos_time_t)(gTim_us_sflt);
		return gTim_us;
	}
	/**
	 * @brief 获取 Global Timer 时间
	 * @return anos_time_t in ns
	 */
	ANOS_INLINE anos_time_t anos_get_gtime_ns(void)
	{
		anos_time_t gTimValTmp;
		float gTim_ns_sflt;
		anos_time_t gTim_ns;
		uint32_t gTimValHigh;
		uint32_t gTimValLow;

		gTimValHigh = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_UPPER_OFFSET);
		gTimValLow = ANOS_ReadReg32(GTIMER_BASEADDR + GTIMER_COUNTER_LOWER_OFFSET);
		gTimValTmp = (((anos_time_t)gTimValHigh) << 32U) | (anos_time_t)gTimValLow;
		// gTim_ns_sflt = gTimValTmp * (float)(1000000000.0f / ANOS_TIME_GTIM_FREQ);
		gTim_ns_sflt = anos_gtime_val_to_ns(gTimValTmp);
		gTim_ns = (anos_time_t)(gTim_ns_sflt);
		return gTim_ns;
	}
	/**
	 * @brief 获取 Synchronous Timer 时间
	 * @return anos_time_t in s
	 */
	ANOS_INLINE anos_time_t anos_get_stime_s(void)
	{
		anos_time_t sTimValTmp;
		float sTim_s_sflt;
		anos_time_t sTim_s;

		sTimValTmp = (anos_time_t)HASCH_Get_STIM_Cnt();
		// sTim_s_sflt = sTimValTmp * (float)(1.0f / ANOS_TIME_STIM_FREQ);
		sTim_s_sflt = anos_stime_val_to_s(sTimValTmp);
		sTim_s = (anos_time_t)(sTim_s_sflt);
		return sTim_s;
	}
	/**
	 * @brief 获取 Synchronous Timer 时间
	 * @return anos_time_t in ms
	 */
	ANOS_INLINE anos_time_t anos_get_stime_ms(void)
	{
		anos_time_t sTimValTmp;
		float sTim_ms_sflt;
		anos_time_t sTim_ms;

		sTimValTmp = (anos_time_t)HASCH_Get_STIM_Cnt();
		// sTim_ms_sflt = sTimValTmp * (float)(1000.0f / ANOS_TIME_STIM_FREQ);
		sTim_ms_sflt = anos_stime_val_to_ms(sTimValTmp);
		sTim_ms = (anos_time_t)(sTim_ms_sflt);
		return sTim_ms;
	}
	/**
	 * @brief 获取 Synchronous Timer 时间
	 * @return anos_time_t in us
	 */
	ANOS_INLINE anos_time_t anos_get_stime_us(void)
	{
		anos_time_t sTimValTmp;
		float sTim_us_sflt;
		anos_time_t sTim_us;

		sTimValTmp = (anos_time_t)HASCH_Get_STIM_Cnt();
		// sTim_us_sflt = sTimValTmp * (float)(1000000.0f / ANOS_TIME_STIM_FREQ);
		sTim_us_sflt = anos_stime_val_to_us(sTimValTmp);
		sTim_us = (anos_time_t)(sTim_us_sflt);
		return sTim_us;
	}
	/**
	 * @brief 获取 Synchronous Timer 时间
	 * @return anos_time_t in ns
	 */
	ANOS_INLINE anos_time_t anos_get_stime_ns(void)
	{
		anos_time_t sTimValTmp;
		float sTim_ns_sflt;
		anos_time_t sTim_ns;

		sTimValTmp = (anos_time_t)HASCH_Get_STIM_Cnt();
		// sTim_ns_sflt = sTimValTmp * (float)(1000000000.0f / ANOS_TIME_STIM_FREQ);
		sTim_ns_sflt = anos_stime_val_to_ns(sTimValTmp);
		sTim_ns = (anos_time_t)(sTim_ns_sflt);
		return sTim_ns;
	}

	/**
	 * @brief 获取 Timer Slice Offset Timer 时间
	 * @return anos_time_t in s, 一般情况下,因为时间片很短此函数返回值都是0s
	 */
	ANOS_INLINE anos_time_t anos_get_ttime_s(void)
	{
		anos_time_t tTimValTmp;
		float tTim_s_sflt;
		anos_time_t tTim_s;

		tTimValTmp = (anos_time_t)HASCH_Get_TTIM_Cnt();
		// tTim_s_sflt = tTimValTmp * (float)(1.0f / ANOS_TIME_TTIM_FREQ);
		tTim_s_sflt = anos_ttime_val_to_s(tTimValTmp);
		tTim_s = (anos_time_t)(tTim_s_sflt);
		return tTim_s;
	}
	/**
	 * @brief 获取 Timer Slice Offset Timer 时间
	 * @return anos_time_t in ms, 对于控制逻辑来说,ms这一精度太低,一般也不会
	 * 			使用此函数
	 */
	ANOS_INLINE anos_time_t anos_get_ttime_ms(void)
	{
		anos_time_t tTimValTmp;
		float tTim_ms_sflt;
		anos_time_t tTim_ms;

		tTimValTmp = (anos_time_t)HASCH_Get_TTIM_Cnt();
		// tTim_ms_sflt = tTimValTmp * (float)(1000.0f / ANOS_TIME_TTIM_FREQ);
		tTim_ms_sflt = anos_ttime_val_to_ms(tTimValTmp);
		tTim_ms = (anos_time_t)(tTim_ms_sflt);
		return tTim_ms;
	}
	/**
	 * @brief 获取 Timer Slice Offset Timer 时间
	 * @return anos_time_t in us, 最常用的对 TSO TIMER 的时间获取函数, 主要用在
	 * 			帧预加载
	 */
	ANOS_INLINE anos_time_t anos_get_ttime_us(void)
	{
		anos_time_t tTimValTmp;
		float tTim_us_sflt;
		anos_time_t tTim_us;

		tTimValTmp = (anos_time_t)HASCH_Get_TTIM_Cnt();
		// tTim_us_sflt = tTimValTmp * (float)(1000000.0f / ANOS_TIME_TTIM_FREQ);
		tTim_us_sflt = anos_ttime_val_to_us(tTimValTmp);
		tTim_us = (anos_time_t)(tTim_us_sflt);
		return tTim_us;
	}
	/**
	 * @brief 获取 Timer Slice Offset Timer 时间
	 * @return anos_time_t in ns, 精度默认10ns(@100MHz), 此函数和其兄弟 anos_get_ttime_us
	 * 			函数一样也可以应用于控制逻辑
	 */
	ANOS_INLINE anos_time_t anos_get_ttime_ns(void)
	{
		anos_time_t tTimValTmp;
		float tTim_ns_sflt;
		anos_time_t tTim_ns;

		tTimValTmp = (anos_time_t)HASCH_Get_TTIM_Cnt();
		// tTim_ns_sflt = tTimValTmp * (float)(1000000000.0f / ANOS_TIME_TTIM_FREQ);
		tTim_ns_sflt = anos_ttime_val_to_ns(tTimValTmp);
		tTim_ns = (anos_time_t)(tTim_ns_sflt);
		return tTim_ns;
	}

	// 同步特性弱,基本不用,故不提供
	// extern anos_time_t anos_get_ttime_accu_s(void);
	// extern anos_time_t anos_get_ttime_accu_ms(void);
	// extern anos_time_t anos_get_ttime_accu_us(void);
	// extern anos_time_t anos_get_ttime_accu_ns(void);

	// 基本用不到,故不提供
	// extern anos_time_t anos_get_ktime_s(void);
	// extern anos_time_t anos_get_ktime_ms(void);
	// extern anos_time_t anos_get_ktime_us(void);
	// extern anos_time_t anos_get_ktime_ns(void);

	extern anos_time_t anos_get_ktime_accu_s(void);
	extern anos_time_t anos_get_ktime_accu_ms(void);
	extern anos_time_t anos_get_ktime_accu_us(void);
	extern anos_time_t anos_get_ktime_accu_ns(void);

	extern anos_time_t anos_ktime_tick_to_val(anos_tick_t f_tick);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTIME_H_PROTECT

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
