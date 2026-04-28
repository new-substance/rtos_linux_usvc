//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-11 16:18:50
 * File Name: hasch_usr.h
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-11
 * ------------------
 * Description:
 * HASCH 的常用用户API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __HASCH_USR_H_PROTECT
#define __HASCH_USR_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "hasch.h"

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
#define HASCH_ERROR_INTROUT_INTR (64U)			   // HASCH 错误中断中断号
#define HASCH_TIME_SLICE_FINISH_INTROUT_INTR (65U) // HASCH 时间片完成中断号

	extern uint8_t g_slot_table_inID[HASCH_SLOT_MAXNUM];
	extern uint8_t g_slot_table_inBit[HASCH_SLOT_MAXNUM / XBSP_CREG_WIDTH];

	extern anos_err_t HASCH_Init(uint8_t f_devID);
	extern void HASCH_Init_Test(void);

	extern anos_err_t HASCH_Config_Slot(uint32_t f_ratPeriodInUs,
										uint32_t f_catPeriodInUs,
										uint32_t f_oaPeriodInUs,
										uint32_t f_giPeriodInUs,
										uint32_t f_vsn,
										uint32_t f_ratLeadInCnt,
										uint32_t f_catLeadInCnt);
	extern void HASCH_Update_STIM(uint64_t f_stimInCnt);
	extern void HASCH_Set_Slot_Table_Bit(uint8_t f_slotTableInID_ptr[HASCH_SLOT_MAXNUM],
										 uint8_t f_devID,
										 uint32_t f_vsn);
	extern void HASCH_Get_Slot_Table_Bit(uint32_t const f_slotTableInBit_ptr[HASCH_SLOT_MAXNUM / XBSP_CREG_WIDTH]);
	extern void HASCH_Error_It_Handler(void *param);
	extern void HASCH_Slice_Fin_It_Handler(void *param);
	// extern __anos_weak void HASCH_Error_It_Handler(void *param);
	// extern __anos_weak void HASCH_Slice_Fin_It_Handler(void *param);

	/**
	 * @brief 配置脉冲同步器间隔和门限
	 * @param f_psiInCnt 脉冲同步器间隔 与时间同步周期有关
	 * @param f_psdInCnt 脉冲同步器门限 在时间同步周期下偏移CNT数,此值越小脉冲同步的生效越频繁
	 * @return None
	 * @note 一般 PL 下时钟为 100MHz,即 100CNT 为 1us
	 */
	ANOS_INLINE void HASCH_Config_Pulse_Sync(uint32_t f_psiInCnt, uint32_t f_psdInCnt)
	{
		hasch_set_pulse_sync_interval(f_psiInCnt);
		hasch_set_pulse_sync_diff(f_psdInCnt);
		return;
	}
	/**
	 * @brief 设定 TSO TIM (同步)模式
	 * @param f_tsoTimSyncMod 同步模式
	 *        有效参数:
	 *        - \b SCHPSS_TTIMMOD_NO_PULSE_SYNC_MODE
	 *        - \b SCHPSS_TTIMMOD_IS_PULSE_SYNC_MODE
	 * @return None
	 * @note 如需要启用脉冲同步模式请确保有同步脉冲输入并正确配置脉冲
	 * 		门限等相关参数
	 */
	ANOS_INLINE void HASCH_Config_TTIM(uint32_t f_tsoTimSyncMod)
	{
		hasch_ttim_set_mode(f_tsoTimSyncMod);
		return;
	}
	/**
	 * @brief 设定 SYNC TIM (同步)模式
	 * @param f_syncTimSyncMod 同步模式
	 *        有效参数:
	 *        - \b  SCHPSS_STIMMOD_NO_SYNC_MODE
	 *        - \b  SCHPSS_STIMMOD_IS_ONLY_PULSE_SYNC_MODE
	 *        - \b  SCHPSS_STIMMOD_IS_ONLY_FORCE_SYNC_MODE
	 *        - \b  SCHPSS_STIMMOD_IS_BOTH_SYNC_MODE
	 * @return None
	 * @note 如需要启用脉冲同步模式请确保有同步脉冲输入并正确配置脉冲
	 * 		门限等相关参数,强制更新同步则是只要PS配置了时间更新则视为同步成功
	 */
	ANOS_INLINE void HASCH_Config_STIM(uint32_t f_syncTimSyncMod)
	{
		hasch_stim_set_mode(f_syncTimSyncMod);
		return;
	}
	/**
	 * @brief 获取现在时隙类型
	 * @return anos_hasch_cst_t (详见 多跳组网状态机与帧结构.vsdx 时间片时隙划分)
	 *   有效参数:
	 *   - \b e_cst_rat_slot
	 *   - \b e_cst_gi0_slot
	 *   - \b e_cst_oa_slot
	 *   - \b e_cst_gi1_slot
	 *   - \b e_cst_gix_slot
	 *   - \b e_cst_cat_active_slot
	 *   - \b e_cst_cat_inactive_slot
	 *   - \b e_cst_r1_slot
	 */
	ANOS_INLINE anos_hasch_cst_t HASCH_Get_Current_Slot(void)
	{
		return (hasch_get_slot_type());
	}
	/**
	 * @brief 设置RAT发送延迟提前量
	 * @note 工作原理是如果请求帧时间要求 xT 而 调度器计时
	 * 		剩余 nT 则若 xT + f_ratLeadInCnt < nT 就允许发送
	 */
	ANOS_INLINE void HASCH_Set_RAT_Lead(uint32_t f_ratLeadInCnt)
	{
		hasch_set_rat_trans_lead(f_ratLeadInCnt);
		return;
	}
	/**
	 * @brief 设置CAT发送延迟提前量
	 * @note 工作原理是如果请求帧时间要求 xT 而 调度器计时
	 * 		剩余 nT 则若 xT + f_catLeadInCnt < nT 就允许发送
	 */
	ANOS_INLINE void HASCH_Set_CAT_Lead(uint32_t f_catLeadInCnt)
	{
		hasch_set_cat_trans_lead(f_catLeadInCnt);
		return;
	}
	/**
	 * @brief 获取 STIM 64位计数值
	 * @note 64位全有效
	 */
	ANOS_INLINE uint64_t HASCH_Get_STIM_Cnt(void) // 获取 STIM 64位计数值
	{
		return (hasch_get_stim_cnt());
	}
	/**
	 * @brief 获取 TTIM 64位计数值
	 * @note 一般是低49位有效
	 */
	ANOS_INLINE uint64_t HASCH_Get_TTIM_Cnt(void) // 获取 TTIM 64位计数值
	{
		return (hasch_get_ttim_cnt());
	}
	/**
	 * @brief 使能 HASCH 错误中断
	 */
	ANOS_INLINE void HASCH_Error_It_Enable(void)
	{
		hasch_ha_error_it_enable();
		return;
	}
	/**
	 * @brief 除能 HASCH 错误中断
	 */
	ANOS_INLINE void HASCH_Error_It_Disable(void)
	{
		hasch_ha_error_it_disable();
		return;
	}
	/**
	 * @brief 清除中断标志
	 * @note 在中断服务函数中要处理完所有可能的错误或警告状态
	 * 		所有中断错误标志都通过此函数一起清除(有阻塞延时)
	 */
	ANOS_INLINE void HASCH_Error_It_Clear(void)
	{
		hasch_ha_error_it_clear(1);
		return;
	}

	/**
	 * @brief 使能 HASCH 时间片完成中断
	 */
	ANOS_INLINE void HASCH_Slice_Fin_It_Enable(void)
	{
		hasch_ha_slice_fin_it_enable();
		return;
	}
	/**
	 * @brief 除能 HASCH 时间片完成中断
	 */
	ANOS_INLINE void HASCH_Slice_Fin_It_Disable(void)
	{
		hasch_ha_slice_fin_it_disable();
		return;
	}
	/**
	 * @brief 清除中断标志
	 * @note 在中断服务函数中要处理完所有可能的错误或警告状态
	 * 		所有中断错误标志都通过此函数一起清除(有阻塞延时)
	 */
	ANOS_INLINE void HASCH_Slice_Fin_It_Clear(void)
	{
		hasch_ha_slice_fin_it_clear(1);
		return;
	}

	/**
	 * @brief 使能 OA 时隙
	 * @note OA 时隙是 RAT 时隙的一部分,使能此时隙后将会多出GI0和OA
	 * 		两个时隙
	 */
	ANOS_INLINE void HASCH_OA_Slot_Enable(void)
	{
		hasch_oa_slot_enable();
		return;
	}
	/**
	 * @brief 除能 OA 时隙
	 * @note OA 时隙是 RAT 时隙的一部分
	 */
	ANOS_INLINE void HASCH_OA_Slot_Disable(void)
	{
		hasch_oa_slot_disable();
		return;
	}
	/**
	 * @brief 允许 Beacon 时间同步更新
	 * @note 实际上就是控制了 TSO Timer 的一个使能位,此信号不置位则
	 * 		所有 Beacon 时间更新都不会生效
	 */
	ANOS_INLINE void HASCH_Beacon_Update_Enable(void)
	{
		hasch_ttim_update_enable();
		return;
	}
	/**
	 * @brief 禁止Beacon时间同步更新
	 * @note 所有 Beacon 时间更新都不会生效
	 */
	ANOS_INLINE void HASCH_Beacon_Update_Disable(void)
	{
		hasch_ttim_update_disable();
		return;
	}
	/**
	 * @brief 开始 TTIM 计时
	 */
	ANOS_INLINE void HASCH_TTIM_Start(void)
	{
		hasch_ttim_start();
		return;
	}
	/**
	 * @brief 停止 TTIM 计时
	 */
	ANOS_INLINE void HASCH_TTIM_Stop(void)
	{
		hasch_ttim_stop();
		return;
	}
	/**
	 * @brief 开始 STIM 计时
	 */
	ANOS_INLINE void HASCH_STIM_Start(void)
	{
		hasch_stim_start();
		return;
	}
	/**
	 * @brief 停止 STIM 计时
	 */
	ANOS_INLINE void HASCH_STIM_Stop(void)
	{
		hasch_stim_stop();
		return;
	}
	/**
	 * @brief 在 PS 上向 PL 给出轮询脉冲,留给调试使用
	 * @param f_delay uint32_t 脉冲持续周期数(不准确)
	 * @note 调使用,有阻塞延时 (没啥用就是用AXI-Lite总线发一个脉冲到PL)
	 */
	ANOS_INLINE void HASCH_CPU_Polling_Pulse(uint32_t f_delay)
	{
		hasch_cpu_polling_pulse_ctr(SCHPSS_CPUPP_IS_CPU_POLLING_PULSE);
		hasch_block_wait(f_delay);
		hasch_cpu_polling_pulse_ctr(SCHPSS_CPUPP_NO_CPU_POLLING_PULSE);
		return;
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HASCH_USR_H_PROTECT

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
