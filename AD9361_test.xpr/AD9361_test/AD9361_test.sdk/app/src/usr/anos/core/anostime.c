//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-21 15:44:55
 * File Name: anostime.c
 * Module Name: anos time
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-21
 * ------------------
 * Description:
 * anos内核时间处理组件,与 KGTS 四种Timer相关
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anostime.h"
#include "anoscore.h"
#include "xbsp_scutimer.h"
#include "xscutimer_hw.h"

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

	/**
	 * @brief Timer Slice Offset Timer 全局Tick
	 * @note 相关中断为 hasch_usr.c 中的 HASCH_Slice_Fin_It_Handler
	 * 		并在 HASCH_Init 中初始化
	 */
	static volatile anos_tick_t fg_tTimTick = 0;
	/**
	 * @brief Kernel Timer 全局Tick
	 * @note 相关中断为 xbsp_scutimer.c 中的 XBSP_ScuTimer_It_Handler
	 * 		并在 XBSP_ScuTimer_Init 中初始化
	 */
	static volatile anos_tick_t fg_kTimTick = 0;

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

	//* TTIM Tick Ctrl

	/**
	 * @brief get ttick
	 */
	anos_tick_t anos_get_ttick(void)
	{
		return fg_tTimTick;
	}
	/**
	 * @brief ttick clear (It En)
	 */
	void anos_clear_ttick(void) // It En
	{
		fg_tTimTick = 0;
		return;
	}
	/**
	 * @brief ttick clear (It Mask)
	 */
	void anos_clear_ttick_itmask(void) // It Mask
	{
		_critical_sec_start();
		fg_tTimTick = 0;
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ttick ++ (It En)
	 * @note 上溢出会报错
	 */
	void anos_add_ttick(void)
	{
		if (fg_tTimTick >= UINT64_MAX)
		{
			LOCAL_PRINTF("ERR: WTF? An Uint64 Overflow !?\n\r");
			return;
		}
		else
		{
			fg_tTimTick++;
		}
		return;
	}
	/**
	 * @brief ttick ++ (It Mask)
	 * @note 上溢出会报错
	 */
	void anos_add_ttick_itmask(void)
	{
		_critical_sec_start();
		if (fg_tTimTick >= UINT64_MAX)
		{
			LOCAL_PRINTF("ERR: WTF? An Uint64 Overflow !?\n\r");
		}
		else
		{
			fg_tTimTick++;
		}
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ttick -- (It En)
	 * @note 注意本函数对变量做了保护不会下溢出
	 */
	void anos_minus_ttick(void)
	{
		if (fg_tTimTick > 0)
		{
			fg_tTimTick--;
		}
		return;
	}
	/**
	 * @brief ttick -- (It Mask)
	 * @note 注意本函数对变量做了保护不会下溢出
	 */
	void anos_minus_ttick_itmask(void)
	{
		_critical_sec_start();
		if (fg_tTimTick > 0)
		{
			fg_tTimTick--;
		}
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ttick set (It En)
	 */
	void anos_set_ttick(anos_tick_t f_tick)
	{
		fg_tTimTick = f_tick;
		return;
	}
	/**
	 * @brief ttick set (It Mask)
	 */
	void anos_set_ttick_itmask(anos_tick_t f_tick)
	{
		_critical_sec_start();
		fg_tTimTick = f_tick;
		_critical_sec_end();

		return;
	}

	//* KTIM Tick Ctrl

	/**
	 * @brief get ktick
	 */
	anos_tick_t anos_get_ktick(void)
	{
		return fg_kTimTick;
	}
	/**
	 * @brief ktick clear (It En)
	 */
	void anos_clear_ktick(void) // It En
	{
		fg_kTimTick = 0;
		return;
	}
	/**
	 * @brief ktick clear (It Mask)
	 */
	void anos_clear_ktick_itmask(void) // It Mask
	{
		_critical_sec_start();
		fg_kTimTick = 0;
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ktick ++ (It En)
	 * @note 上溢出会报错
	 */
	void anos_add_ktick(void)
	{
		if (fg_kTimTick >= UINT64_MAX)
		{
			LOCAL_PRINTF("ERR: WTF? An Uint64 Overflow !?\n\r");
			return;
		}
		else
		{
			fg_kTimTick++;
		}
		return;
	}
	/**
	 * @brief ktick ++ (It Mask)
	 * @note 上溢出会报错
	 */
	void anos_add_ktick_itmask(void)
	{
		_critical_sec_start();
		if (fg_kTimTick >= UINT64_MAX)
		{
			LOCAL_PRINTF("ERR: WTF? An Uint64 Overflow !?\n\r");
		}
		else
		{
			fg_kTimTick++;
		}
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ktick -- (It En)
	 * @note 注意本函数对变量做了保护不会下溢出
	 */
	void anos_minus_ktick(void)
	{
		if (fg_kTimTick > 0)
		{
			fg_kTimTick--;
		}
		return;
	}
	/**
	 * @brief ktick -- (It Mask)
	 * @note 注意本函数对变量做了保护不会下溢出
	 */
	void anos_minus_ktick_itmask(void)
	{
		_critical_sec_start();
		if (fg_kTimTick > 0)
		{
			fg_kTimTick--;
		}
		_critical_sec_end();

		return;
	}
	/**
	 * @brief ktick set (It En)
	 */
	void anos_set_ktick(anos_tick_t f_tick)
	{
		fg_kTimTick = f_tick;
		return;
	}
	/**
	 * @brief ktick set (It Mask)
	 */
	void anos_set_ktick_itmask(anos_tick_t f_tick)
	{
		_critical_sec_start();
		fg_kTimTick = f_tick;
		_critical_sec_end();

		return;
	}

	// * get k time

	/**
	 * @brief 从KTIM获取累计时间(s)
	 */
	anos_time_t anos_get_ktime_accu_s(void)
	{
		anos_tick_t tickTmp;
		anos_time_t valTmp;
		anos_time_t valAccuTmp;
		tickTmp = anos_get_ktick();
		valTmp = (anos_time_t)XScuTimer_GetCounterReg(XPAR_PS7_SCUTIMER_0_BASEADDR);
		valAccuTmp = (XScuTimer_GetLoadReg(XPAR_PS7_SCUTIMER_0_BASEADDR) - valTmp) + anos_ktime_tick_to_val(tickTmp);

		return (anos_ktime_val_to_s(valAccuTmp));
	}
	/**
	 * @brief 从KTIM获取累计时间(ms)
	 */
	anos_time_t anos_get_ktime_accu_ms(void)
	{
		anos_tick_t tickTmp;
		anos_time_t valTmp;
		anos_time_t valAccuTmp;
		tickTmp = anos_get_ktick();
		valTmp = (anos_time_t)XScuTimer_GetCounterReg(XPAR_PS7_SCUTIMER_0_BASEADDR);
		valAccuTmp = (XScuTimer_GetLoadReg(XPAR_PS7_SCUTIMER_0_BASEADDR) - valTmp) + anos_ktime_tick_to_val(tickTmp);

		return (anos_ktime_val_to_ms(valAccuTmp));
	}
	/**
	 * @brief 从KTIM获取累计时间(us)
	 */
	anos_time_t anos_get_ktime_accu_us(void)
	{
		anos_tick_t tickTmp;
		anos_time_t valTmp;
		anos_time_t valAccuTmp;
		tickTmp = anos_get_ktick();
		valTmp = (anos_time_t)XScuTimer_GetCounterReg(XPAR_PS7_SCUTIMER_0_BASEADDR);
		valAccuTmp = (XScuTimer_GetLoadReg(XPAR_PS7_SCUTIMER_0_BASEADDR) - valTmp) + anos_ktime_tick_to_val(tickTmp);

		return (anos_ktime_val_to_us(valAccuTmp));
	}
	/**
	 * @brief 从KTIM获取累计时间(ns)
	 */
	anos_time_t anos_get_ktime_accu_ns(void)
	{
		anos_tick_t tickTmp;
		anos_time_t valTmp;
		anos_time_t valAccuTmp;
		tickTmp = anos_get_ktick();
		valTmp = (anos_time_t)XScuTimer_GetCounterReg(XPAR_PS7_SCUTIMER_0_BASEADDR);
		valAccuTmp = (XScuTimer_GetLoadReg(XPAR_PS7_SCUTIMER_0_BASEADDR) - valTmp) + anos_ktime_tick_to_val(tickTmp);

		return (anos_ktime_val_to_ns(valAccuTmp));
	}
	/**
	 * @brief 从KTIM获取Tick对应的计数值
	 */
	anos_time_t anos_ktime_tick_to_val(anos_tick_t f_tick)
	{
		return ((((anos_time_t)f_tick) * (XScuTimer_GetLoadReg(XPAR_PS7_SCUTIMER_0_BASEADDR))));
	}

	/**
	 * @brief CPU阻塞延时(Tick)
	 * @note while --
	 */
	void anos_time_cpu_wait(anos_tick_t f_tick)
	{
		anos_tick_t waitTick = (anos_tick_t)f_tick;

		_critical_sec_start();
		while (waitTick > 0)
		{
			waitTick--;
		}
		_critical_sec_end();
	}

#ifdef __cplusplus
}
#endif // Compatible C++