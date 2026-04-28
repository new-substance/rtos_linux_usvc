//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 16:56:22
 * File Name: xbsp_scutimer.c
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

/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_scutimer.h"
#include "xbsp_scugic.h"
#include "anostw.h"
#include "defs.h"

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
	XScuTimer g_schScuTimer;					// 全局调度 计时器
	uint32_t g_schScuTimerTickPeriod;			// 全局调度 计时器周期时间(根据单位会取不同值)
	volatile uint32_t g_schScuTimerTick_unsafe; // SCU计时器Tick(无溢出保护)
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	static uint32_t fg_waitTickCurrent = 0;
	static uint32_t fg_waitTickLast = 0;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void XBSP_ScuTimer_It_Handler(void *arg);

	/**
	 * @brief XBSP_ScuTimer_TimeToCnt
	 * @param f_timeVal scu计时器时间值
	 * @param f_timeUnit scu计时器时间单位
	 *        有效参数:
	 *        - \b u_timer_unit_s
	 *        - \b u_timer_unit_ms
	 *        - \b u_timer_unit_us
	 * @return uint32_t 计时器计数值
	 * @note 计时器时间转计数值
	 */
	static uint32_t XBSP_ScuTimer_TimeToCnt(uint32_t f_loadTickTimeVal, anos_time_unit_t f_tickUnit);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ScuTimer 中断服务函数
	 * @param arg void * 默认为NULL
	 * @return None
	 * @note 是 Ktick 的驱动函数,也用于推动 g_anos_sysTW 时间轮
	 * 		同时用于 不安全阻塞延时驱动, 以及其他功能
	 */
	static void XBSP_ScuTimer_It_Handler(void *arg)
	{
		//* ktick驱动
		anos_add_ktick();

		//* 不安全阻塞延时驱动(调使用)
		g_schScuTimerTick_unsafe++;

		//* ANOS 系统时间轮调度
		ANOS_Tw_Task_Dispatch(g_anos_sysTW_ptr);

		//* OLSR 获取时间: ms
		g_olsrNowTime = anos_get_ktime_accu_ms();

		//* 中断清除
		XScuTimer_ClearInterruptStatus(&g_schScuTimer);

		//* 以下代码由于执行时间较长可能导致中断或输出异常,慎用
		// LOCAL_PRINTF("INF: In XBSP_ScuTimer_It_Handler\n\r");							  // 非调试时注释
		// LOCAL_PRINTF("INF: g_schScuTimerTickPeriod = %d\n\r", g_schScuTimerTickPeriod);	  // 非调试时注释
		// LOCAL_PRINTF("INF: g_schScuTimerTick_unsafe = %d\n\r", g_schScuTimerTick_unsafe); // 非调试时注释
	}

	/**
	 * @brief 将用户时间转换为 KTIM 计数值
	 * @param f_timeVal 时间值
	 * @param f_timeUnit 时间单位
	 *        有效参数:
	 *        - \b *e_timeUnit_ns* 此参数不可用!
	 *        - \b e_timeUnit_us
	 *        - \b e_timeUnit_ms
	 *        - \b e_timeUnit_s
	 * @return uint32_t cntValAppro 转换的计数值
	 * @note  *e_timeUnit_ns* 此参数不可用!
	 */
	static uint32_t XBSP_ScuTimer_TimeToCnt(uint32_t f_timeVal, anos_time_unit_t f_timeUnit)
	{
		float cntValAccu;
		uint32_t cntValAppro;
		if (__anos_unlikely(f_timeVal <= 0))
		{
			LOCAL_PRINTF("ERR: Wrong f_timeVal , Set cntValAppro XBSP_SCUTIMER_PERIOD_DEFAULT_VALUE !\n\r");
			cntValAppro = XBSP_SCUTIMER_PERIOD_DEFAULT_VALUE;
		}

		switch (f_timeUnit)
		{
		case e_timeUnit_us:
		{
			cntValAccu = ((float)f_timeVal / 1000000.0) * XBSP_SCUTIMER_CLK_FREQ_HZ;
			cntValAppro = (uint32_t)(cntValAccu);
		}
		break;
		case e_timeUnit_ms:
		{
			cntValAccu = ((float)f_timeVal / 1000.0) * XBSP_SCUTIMER_CLK_FREQ_HZ;
			cntValAppro = (uint32_t)(cntValAccu);
		}
		break;
		case e_timeUnit_s:
		{
			cntValAccu = ((float)f_timeVal / 1.0) * XBSP_SCUTIMER_CLK_FREQ_HZ;
			cntValAppro = (uint32_t)(cntValAccu);
		}
		break;
		default:
		{
			LOCAL_PRINTF("ERR: No Such Time Unit!\n\r");
		}
		break;
		}
		return cntValAppro;
	}

	/*-------------------------------------------------------*\
				Related referential function body
	\*-------------------------------------------------------*/

	/**
	 * @brief XBSP_ScuTimer_Init
	 * @param f_loadTickTimeVal uint32_t scu计时器时间值
	 *        有效参数:
	 *        - \b XXX
	 * @param f_tickUnit scu计时器时间单位
	 *        有效参数:
	 *        - \b u_timer_unit_s
	 *        - \b u_timer_unit_ms
	 *        - \b u_timer_unit_us
	 * @return anos_err_t
	 * @note 初始化SCU计时器
	 */
	anos_err_t XBSP_ScuTimer_Init(uint32_t f_loadTickTimeVal, anos_time_unit_t f_tickUnit)
	{
		anos_err_t r = 0;
		XScuTimer_Config *tmpCfg;

		// ScuTimer初始化配置
		tmpCfg = XScuTimer_LookupConfig(XPAR_SCUTIMER_DEVICE_ID);
		r = XScuTimer_CfgInitialize(&g_schScuTimer, tmpCfg, tmpCfg->BaseAddr);
		if (r != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}
		r = XScuTimer_SelfTest(&g_schScuTimer);
		if (r != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}

		// 使能自动重载模式
		XScuTimer_EnableAutoReload(&g_schScuTimer);
		// 将超时时间转换为计数值
		g_schScuTimerTickPeriod = XBSP_ScuTimer_TimeToCnt(f_loadTickTimeVal, f_tickUnit);
		// 设置超时时间
		XScuTimer_LoadTimer(&g_schScuTimer, g_schScuTimerTickPeriod);
		// 设置计时器为中断模式
		XScuTimer_EnableInterrupt(&g_schScuTimer);
		// 设置中断优先级
		XScuGic_SetPriorityTriggerType(&g_scugic, XPS_SCU_TMR_INT_ID, 0xA0, 0x3);
		// 连接中断控制器
		r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, XPS_SCU_TMR_INT_ID,
										  (Xil_InterruptHandler)XBSP_ScuTimer_It_Handler,
										  (void *)0);
		anos_clear_ktick_itmask();
		if (r != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}
		// 开启计时器设备中断
		XScuGic_Enable(&g_scugic, XPS_SCU_TMR_INT_ID);
		// 开启计时器
		XScuTimer_Start(&g_schScuTimer);

		return ANOS_EOK;
	}

	/**
	 * @brief XBSP_ScuTimer_BWait_Unsafe : ScuTimer Block Wait Tick
	 * @param f_waitTickVal 等待Tick数
	 * @return anos_err_t
	 * @note 内核计时器阻塞延时(注意!无溢出保护不安全!)
	 * 另外,//!!如果随意开关中断可能会导致此函数锁死!
	 * 所以//!仅限测试时使用!
	 */
	anos_err_t XBSP_ScuTimer_BWait_Unsafe(uint32_t f_waitTickVal)
	{

		fg_waitTickLast = g_schScuTimerTick_unsafe;
		while (fg_waitTickLast < fg_waitTickCurrent + f_waitTickVal)
		{
			fg_waitTickLast = g_schScuTimerTick_unsafe;
			;
		}
		fg_waitTickLast = g_schScuTimerTick_unsafe;
		fg_waitTickCurrent = g_schScuTimerTick_unsafe;
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
