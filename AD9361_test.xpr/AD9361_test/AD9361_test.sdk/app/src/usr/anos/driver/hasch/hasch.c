//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-12-31 19:24:54
 * File Name: hasch.c
 * Module Name: ha scheduler
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-12-31
 * ------------------
 * Description:
 * 混合接入控制器驱动
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "hasch.h"
#include "xbsp_aux.h"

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

#define hasch_set_bit(regAddr, bit) XBSP_CReg_SetBit32((anos_xreg32_t *)(regAddr), (bit))
#define hasch_clear_bit(regAddr, bit) XBSP_CReg_ClearBit32((anos_xreg32_t *)(regAddr), (bit))
#define hasch_modify_reg(regAddr, clearMask, setMask) XBSP_CReg_ModifyReg32((anos_xreg32_t *)(regAddr), (clearMask), (setMask))
#define hasch_write_reg(regAddr, val) XBSP_CReg_WriteReg32((anos_xreg32_t *)(regAddr), (anos_xreg32_t)(val))
#define hasch_read_reg(regAddr) XBSP_CReg_ReadReg32((anos_xreg32_t *)(regAddr))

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
	 * @brief 使能PL时间调度器错误中断
	 * @return None
	 * @note 某些警告也会当作中断上来,要在中断服务函数内区分
	 */
	void hasch_ha_error_it_enable(void)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HAEITE_MASK);
	}
	/**
	 * @brief 失能PL时间调度器错误中断
	 * @return None
	 */
	void hasch_ha_error_it_disable(void)
	{
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HAEITE_MASK);
	}
	/**
	 * @brief 清除中断标志位
	 * @param f_delay uint32_t 脉冲持续周期数(不准确)
	 * @return None
	 * @note 向下配置一中断脉冲,用于清除标志位,有阻塞延时
	 */
	void hasch_ha_error_it_clear(uint32_t f_delay)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HAEITCLR_MASK);
		hasch_block_wait(f_delay);
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HAEITCLR_MASK);
	}
	/**
	 * @brief 使能PL时间调度器时间片完成中断
	 * @return None
	 */
	void hasch_ha_slice_fin_it_enable(void)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HASFITE_MASK);
	}
	/**
	 * @brief 失能PL时间调度器时间片完成中断
	 * @return None
	 */
	void hasch_ha_slice_fin_it_disable(void)
	{
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HASFITE_MASK);
	}
	/**
	 * @brief 清除中断标志位
	 * @param f_delay uint32_t 脉冲持续周期数(不准确)
	 * @return None
	 * @note 向下配置一中断脉冲,用于清除标志位,有阻塞延时
	 */
	void hasch_ha_slice_fin_it_clear(uint32_t f_delay)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HASFITCLR_MASK);
		hasch_block_wait(f_delay);
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_HASFITCLR_MASK);
	}

	/**
	 * @brief 启用仅接入时隙
	 * @return None
	 * @note 仅接入时隙启用后PL的时隙产生器会多产生GI0 OA两个时隙
	 * 			在PL调度器控制模块中通过对此时隙断言等逻辑实现在此时隙
	 * 			仅进行入网功能操作
	 */
	void hasch_oa_slot_enable(void)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_OASE_MASK);
	}
	/**
	 * @brief 关闭仅接入时隙
	 * @return None
	 * @note 同 hasch_oa_slot_enable
	 */
	void hasch_oa_slot_disable(void)
	{
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_OASE_MASK);
	}
	/**
	 * @brief TSO TIMER (Beacon) 更新使能
	 * @return None
	 * @note 一般在入网成功(失败)后使用,允许(禁止) Beacon 进行时间同步
	 */
	void hasch_ttim_update_enable(void) // AAIO
	{
		XBSP_Aux_Set_HASCH_Beacon_Update(ANOS_TRUE);
	}
	/**
	 * @brief TSO TIMER (Beacon) 更新失能
	 * @return None
	 * @note 同 hasch_ttim_update_enable
	 */
	void hasch_ttim_update_disable(void) // AAIO
	{
		XBSP_Aux_Set_HASCH_Beacon_Update(ANOS_FALSE);
	}

	/**
	 * @brief 控制Sync TIM 计数器更新信号
	 * @param f_stimUpdateStatus
	 *        有效参数:
	 *        - \b SCHPSS_STIMCUC_NO_UPDATE_CMP
	 *        - \b SCHPSS_STIMCUC_IS_UPDATE_CMP
	 * @return None
	 * @note 要先设置更新值(hasch_set_stim_cnt_update)再调用此函数触发更新
	 */
	void hasch_stim_cnt_update_ctr(uint32_t f_stimUpdateStatus)
	{
		if (f_stimUpdateStatus == SCHPSS_STIMCUC_NO_UPDATE_CMP)
		{
			hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STIMCUC_MASK);
			return;
		}
		if (f_stimUpdateStatus == SCHPSS_STIMCUC_IS_UPDATE_CMP)
		{
			hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STIMCUC_MASK);
			return;
		}

		LOCAL_PRINTF("ERR: hasch_stim_cnt_update_ctr Error\n\r");
		return;
	}
	/**
	 * @brief TSO TIMER (Beacon) 开始计时
	 * @return None
	 * @note 设置完 TTIM 后开始,计时才会正常工作
	 */
	void hasch_ttim_start(void)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_TTIMSTR_MASK);
	}
	/**
	 * @brief TSO TIMER (Beacon) 停止计时
	 * @return None
	 * @note 并不会清除TTIM计数值
	 */
	void hasch_ttim_stop(void)
	{
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_TTIMSTR_MASK);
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
	void hasch_ttim_set_mode(uint32_t f_tsoTimSyncMod)
	{
		if (f_tsoTimSyncMod == SCHPSS_TTIMMOD_NO_PULSE_SYNC_MODE)
		{
			hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_TTIMMOD_MASK);
			return;
		}
		if (f_tsoTimSyncMod == SCHPSS_TTIMMOD_IS_PULSE_SYNC_MODE)
		{
			hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_TTIMMOD_MASK);
			return;
		}

		LOCAL_PRINTF("ERR: hasch_ttim_set_mode Error\n\r");
		return;
	}
	/**
	 * @brief SYNC TIMER 开始计时
	 * @return None
	 * @note 设置完 STIM 后开始,计时才会正常工作
	 */
	void hasch_stim_start(void)
	{
		hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STIMSTR_MASK);
	}
	/**
	 * @brief SYNC TIMER 停止计时
	 * @return None
	 * @note 并不会清除STIM计数值
	 */
	void hasch_stim_stop(void)
	{
		hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STIMSTR_MASK);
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
	 * 		门限等相关参数
	 */
	void hasch_stim_set_mode(uint32_t f_syncTimSyncMod)
	{
		if (f_syncTimSyncMod == SCHPSS_STIMMOD_NO_SYNC_MODE)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_STIMMOD_MASK, SCHPSS_STIMMOD_NO_SYNC_MODE);
			return;
		}
		if (f_syncTimSyncMod == SCHPSS_STIMMOD_IS_ONLY_PULSE_SYNC_MODE)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_STIMMOD_MASK, SCHPSS_STIMMOD_IS_ONLY_PULSE_SYNC_MODE);
			return;
		}
		if (f_syncTimSyncMod == SCHPSS_STIMMOD_IS_ONLY_FORCE_SYNC_MODE)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_STIMMOD_MASK, SCHPSS_STIMMOD_IS_ONLY_FORCE_SYNC_MODE);
			return;
		}
		if (f_syncTimSyncMod == SCHPSS_STIMMOD_IS_BOTH_SYNC_MODE)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_STIMMOD_MASK, SCHPSS_STIMMOD_IS_BOTH_SYNC_MODE);
			return;
		}
		LOCAL_PRINTF("ERR: hasch_stim_set_mode Error\n\r");
		return;
	}
	/**
	 * @brief 设置CPU轮询脉冲
	 * @param f_cpuPollingStatus CPU轮询脉冲状态
	 *        有效参数:
	 *        - \b SCHPSS_CPUPP_NO_CPU_POLLING_PULSE
	 *        - \b SCHPSS_CPUPP_IS_CPU_POLLING_PULSE
	 * @return None
	 * @note 本信号主要用于PS配置到PL以达到同步调试的目的,并没有在PL逻辑中起到任何作用
	 */
	void hasch_cpu_polling_pulse_ctr(uint32_t f_cpuPollingStatus)
	{
		if (f_cpuPollingStatus == SCHPSS_CPUPP_NO_CPU_POLLING_PULSE)
		{
			hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_CPUPP_MASK);
			return;
		}
		if (f_cpuPollingStatus == SCHPSS_CPUPP_IS_CPU_POLLING_PULSE)
		{
			hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_CPUPP_MASK);
			return;
		}
		LOCAL_PRINTF("ERR: hasch_cpu_polling_pulse_ctr Error\n\r");
		return;
	}
	/**
	 * @brief 调度器配置完成信号控制(上升沿捕获信号)
	 * @param f_schCfgStatus 调度器配置状态
	 *        有效参数:
	 *        - \b SCHPSS_SCHCC_NO_SCH_CONFIG_CMP
	 *        - \b SCHPSS_SCHCC_IS_SCH_CONFIG_CMP
	 * @return None
	 * @note 本信号控制PL调度器的主状态机开启,是上升沿捕获信号,一般是在
	 * 		上电配置完成各种时隙长度后调用,一个脉冲开启HASCH主状态机
	 */
	void hasch_scheduler_config_ctr(uint32_t f_schCfgStatus)
	{
		if (f_schCfgStatus == SCHPSS_SCHCC_NO_SCH_CONFIG_CMP)
		{
			hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_SCHCC_MASK);
			return;
		}
		if (f_schCfgStatus == SCHPSS_SCHCC_IS_SCH_CONFIG_CMP)
		{
			hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_SCHCC_MASK);
			return;
		}
		LOCAL_PRINTF("ERR: hasch_scheduler_config_ctr Error\n\r");
		return;
	}
	/**
	 * @brief 更新时隙表信号控制(上升沿捕获信号)
	 * @param f_slotTableUpdateStatus 时隙表更新状态
	 *        有效参数:
	 *        - \b SCHPSS_STUC_NO_SLOT_TABLE_UPDATE_CMP
	 *        - \b SCHPSS_STUC_IS_SLOT_TABLE_UPDATE_CMP
	 * @return None
	 * @note 在向寄存器配置好256位时隙表后调用此函数通知PL时隙表已经更新
	 */
	void hasch_slot_table_update_ctr(uint32_t f_slotTableUpdateStatus)
	{
		if (f_slotTableUpdateStatus == SCHPSS_STUC_NO_SLOT_TABLE_UPDATE_CMP)
		{
			hasch_clear_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STUC_MASK);
			return;
		}
		if (f_slotTableUpdateStatus == SCHPSS_STUC_IS_SLOT_TABLE_UPDATE_CMP)
		{
			hasch_set_bit(CREG_SCHPSS_BASEADDR, SCHPSS_STUC_MASK);
			return;
		}
		LOCAL_PRINTF("ERR: hasch_slot_table_update_ctr Error\n\r");
		return;
	}
	/**
	 * @brief 帧预加载信号控制
	 * @param f_preloadStatus 帧预加载状态
	 *        有效参数:
	 *        - \b SCHPSS_FPSTS_NO_FRAME_TO_PRELOAD
	 *        - \b SCHPSS_FPSTS_IS_FRAME_PRELOAD_CMP
	 *        - \b SCHPSS_FPSTS_IS_FRAME_PRELOADING
	 * @return None
	 * @note 此信号用于向HASCH通知PS的帧预加载情况,一般在PS轮询到特定时间
	 * 		点后被调用,常在查看完发送队列后确定帧预加载状态
	 */
	void hasch_preload_status_ctr(uint32_t f_preloadStatus)
	{
		if (f_preloadStatus == SCHPSS_FPSTS_NO_FRAME_TO_PRELOAD)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_FPSTS_MASK, SCHPSS_FPSTS_NO_FRAME_TO_PRELOAD);
			return;
		}
		if (f_preloadStatus == SCHPSS_FPSTS_IS_FRAME_PRELOAD_CMP)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_FPSTS_MASK, SCHPSS_FPSTS_IS_FRAME_PRELOAD_CMP);
			return;
		}
		if (f_preloadStatus == SCHPSS_FPSTS_IS_FRAME_PRELOADING)
		{
			hasch_modify_reg(CREG_SCHPSS_BASEADDR, SCHPSS_FPSTS_MASK, SCHPSS_FPSTS_IS_FRAME_PRELOADING);
			return;
		}
		LOCAL_PRINTF("ERR: hasch_preload_status_ctr Error\n\r");
		return;
	}

	/**
	 * @brief cReg_SCHPLS - SGERR[4:2] 错误检测
	 * @return anos_hasch_err_t
	 * - \b e_hasch_ok
	 * - \b e_hasch_pulseValBiggerThanRat
	 * - \b e_hasch_pulseValBiggerThanCat
	 * - \b e_hasch_pulseValBiggerThanOA
	 * - \b e_hasch_pulseValBiggerThanGI
	 * - \b e_hasch_unknowErr
	 */
	anos_hasch_err_t hasch_get_larger_than_error(void)
	{
		uint32_t regTmp;
		uint32_t tmpVal;
		anos_hasch_err_t r;
		regTmp = hasch_read_reg(CREG_SCHPLS_BASEADDR);

		tmpVal = regTmp & SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK;
		switch (tmpVal)
		{
		case SCHPLS_SGERR_NO_PULSE_PERIOD_ERROR:
		{
			r = e_hasch_ok;
			break;
		}
		case SCHPLS_SGERR_LARGER_THAN_RAT_ERROR:
		{
			r = e_hasch_pulseValBiggerThanRat;
			break;
		}
		case SCHPLS_SGERR_LARGER_THAN_CAT_ERROR:
		{
			r = e_hasch_pulseValBiggerThanCat;
			break;
		}
		case SCHPLS_SGERR_LARGER_THAN_OA_ERROR:
		{
			r = e_hasch_pulseValBiggerThanOA;
			break;
		}
		case SCHPLS_SGERR_LARGER_THAN_GI_ERROR:
		{
			r = e_hasch_pulseValBiggerThanGI;
			break;
		}

		default:
		{
			r = e_hasch_unknowErr;
			break;
		}
		}
		return (r);
	}

	/**
	 * @brief Reg_SCHPLS - SGERR[1:0] 错误检测
	 * @return anos_hasch_err_t
	 * - \b e_hasch_ok
	 * - \b e_hasch_pulseValBiggerThanSlice
	 * - \b e_hasch_forceValBiggerThanSlice
	 * - \b e_hasch_unknowErr
	 */
	anos_hasch_err_t hasch_get_sync_error(void)
	{
		uint32_t regTmp;
		uint32_t tmpVal;
		anos_hasch_err_t r;
		regTmp = hasch_read_reg(CREG_SCHPLS_BASEADDR);

		tmpVal = regTmp & SCHPLS_SGERR_ERROR_SYNC_MASK;
		switch (tmpVal)
		{
		case SCHPLS_SGERR_NO_SYNC_ERROR:
		{
			r = e_hasch_ok;
			break;
		}
		case SCHPLS_SGERR_PULSE_PERIOD_LARGER_THAN_SLICE:
		{
			r = e_hasch_pulseValBiggerThanSlice;
			break;
		}
		case SCHPLS_SGERR_FORCE_UPDETA_LARGER_THAN_SLICE:
		{
			r = e_hasch_forceValBiggerThanSlice;
			break;
		}

		default:
		{
			r = e_hasch_unknowErr;
			break;
		}
		}
		return (r);
	}
	/**
	 * @brief cReg_SCHPLS - PSYNCERR 错误检测
	 * @return anos_hasch_err_t
	 * - \b e_hasch_ok
	 * - \b e_hasch_pusleValOutOfRange
	 * - \b e_hasch_pusleStateErr
	 * - \b e_hasch_unknowErr
	 */
	anos_hasch_err_t hasch_get_pulse_sync_error(void)
	{
		uint32_t regTmp;
		uint32_t tmpVal;
		anos_hasch_err_t r;
		regTmp = hasch_read_reg(CREG_SCHPLS_BASEADDR);

		tmpVal = regTmp & SCHPLS_PSYNCERR_MASK;
		switch (tmpVal)
		{
		case SCHPLS_PSYNCERR_NO_EXCEPTION:
		{
			r = e_hasch_ok;
			break;
		}
		case SCHPLS_PSYNCERR_LARGER_THAN_GATE:
		{
			r = e_hasch_pusleValOutOfRange;
			break;
		}
		case SCHPLS_PSYNCERR_FSM_ERROR:
		{
			r = e_hasch_pusleStateErr;
			break;
		}

		default:
		{
			r = e_hasch_unknowErr;
			break;
		}
		}
		return (r);
	}
	/**
	 * @brief 获取 现在时隙类型
	 * @return anos_hasch_cst_t
	 */
	anos_hasch_cst_t hasch_get_slot_type(void)
	{
		uint32_t regTmp;
		uint32_t tmpVal;
		anos_hasch_cst_t r;
		regTmp = hasch_read_reg(CREG_SCHPLS_BASEADDR);

		tmpVal = regTmp & SCHPLS_CST_MASK;
		switch (tmpVal)
		{
		case SCHPLS_CST_IS_RAT_SLOT:
		{
			r = e_cst_rat_slot;
			break;
		}
		case SCHPLS_CST_IS_GI0_SLOT:
		{
			r = e_cst_gi0_slot;
			break;
		}
		case SCHPLS_CST_IS_OA_SLOT:
		{
			r = e_cst_oa_slot;
			break;
		}
		case SCHPLS_CST_IS_GI1_SLOT:
		{
			r = e_cst_gi1_slot;
			break;
		}
		case SCHPLS_CST_IS_GIX_SLOT:
		{
			r = e_cst_gix_slot;
			break;
		}
		case SCHPLS_CST_IS_CAT_ACTIVE_SLOT:
		{
			r = e_cst_cat_active_slot;
			break;
		}
		case SCHPLS_CST_IS_CAT_INCATIVE_SLOT:
		{
			r = e_cst_cat_inactive_slot;
			break;
		}
		default:
		{
			r = e_cst_r1_slot;
			break;
		}
		}
		return (r);
	}

	/**
	 * @brief 获取 SYNC Timer 计时值
	 * @return uint64_t
	 */
	uint64_t hasch_get_stim_cnt(void)
	{
		uint64_t stimCntL32Bits;
		uint64_t stimCntH32Bits;
		uint64_t r;

		stimCntL32Bits = (uint64_t)hasch_read_reg(CREG_STCNT_BASEADDR);
		stimCntH32Bits = (uint64_t)hasch_read_reg(CREG_STCNT_BASEADDR + 4);
		r = stimCntL32Bits + (stimCntH32Bits << 32);
		return (r);
	}

	/**
	 * @brief 获取 TSO Timer 计时值
	 * @return uint64_t
	 */
	uint64_t hasch_get_ttim_cnt(void)
	{
		uint64_t ttimCntL32Bits;
		uint64_t ttimCntH32Bits;
		uint64_t r;

		ttimCntL32Bits = (uint64_t)hasch_read_reg(CREG_TSOTCNT_BASEADDR);
		ttimCntH32Bits = (uint64_t)hasch_read_reg(CREG_TSOTCNT_BASEADDR + 4);
		r = ttimCntL32Bits + (ttimCntH32Bits << 32);
		return (r);
	}
	/**
	 * @brief 向PL配置比特格式的时隙表
	 * @param uint8_t[HASCH_SLOT_MAXNUM] 	f_slotTable_ptr ID格式的时隙表指针
	 * @param uint8_t 						f_devID 本机ID
	 * @note ID(PS) -> Bit(PL)
	 */
	void hasch_set_slot_table_bit(uint8_t f_slotTable_ptr[HASCH_SLOT_MAXNUM], uint8_t f_devID)
	{
		uint8_t ix, jx;
		uint32_t regTmp;
		for (ix = 0; ix < 8; ix++) /*共8个寄存器*/
		{
			regTmp = 0;
			for (jx = 0; jx < 32; jx++) /*32位为一个寄存器*/
			{
				if (f_slotTable_ptr[ix * 32 + jx] == f_devID)
				{
					regTmp |= (0x00000001 << jx);
				}
			}
			hasch_write_reg((CREG_STAB_BASEADDR + ix * 4), regTmp);
		}
	}
	/**
	 * @brief 读取比特格式的时隙表
	 * @param uint32_t[8] 	f_slotTable_ptr Bit格式时隙表指针
	 * @return 返回值在传入参数 f_slotTable_ptr[8] 内
	 * @note Bit(PS) <- Bit(PL),每次会先清除 f_slotTable_ptr 后再
	 * 		读取 PL 实际时隙表值
	 */
	void hasch_get_slot_table_bit(uint32_t f_slotTable_ptr[8])
	{
		uint8_t ix, jx;
		uint32_t regTmp;

		for (ix = 0; ix < 8; ix++) /*先清零寄存器*/
		{
			f_slotTable_ptr[ix] = (uint32_t)0;
		}

		for (ix = 0; ix < 8; ix++) /*共8个寄存器*/
		{
			regTmp = hasch_read_reg((CREG_STAB_BASEADDR + ix * 4));
			for (jx = 0; jx < 32; jx++) /*32位为一个寄存器*/
			{
				if (~(~(regTmp & (0x00000001 << jx))))
				{
					f_slotTable_ptr[ix] |= (0x00000001 << jx);
				}
			}
			regTmp = 0;
		}
	}

	/**
	 * @brief 设置 SYNC Timer 计时时间
	 * @param f_cntVal uint64_t
	 * @note 只是设置2*32位寄存器,更新还需要 STIMCUC 信号脉冲才可以完成
	 */
	void hasch_set_stim_cnt_update(uint64_t f_cntVal)
	{
		uint32_t stimValL32Bits;
		uint32_t stimValH32Bits;
		stimValL32Bits = f_cntVal & 0xffffffff;
		stimValH32Bits = (f_cntVal >> 32) & 0xffffffff;
		hasch_write_reg(CREG_STCNTU_BASEADDR, stimValL32Bits);
		hasch_write_reg(CREG_STCNTU_BASEADDR + 4, stimValH32Bits);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
