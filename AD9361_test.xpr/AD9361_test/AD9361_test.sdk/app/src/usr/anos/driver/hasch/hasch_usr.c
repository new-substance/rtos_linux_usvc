//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-11 16:19:22
 * File Name: hasch_usr.c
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
 * 注意:
 * 1. ILA中对应时隙的序号:
 *		CST_RAT_SLOT (3'b000)
 *		CST_GI0_SLOT (3'b001)
 *		CST_OA_SLOT (3'b010)
 *		CST_GI1_SLOT (3'b011)
 *		CST_GIX_SLOT (3'b100)
 *		CST_CAT_ACTIVE_SLOT (3'b101)
 *		CST_CAT_INACTIVE_SLOT (3'b110)
 *		CST_R1_SLOT (3'b111)
 * 2. //!要配置自身时隙和VSN后时隙表才能正常工作!
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "hasch_usr.h"
#include "xbsp_scugic.h"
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

	// 上层用户时隙表 以ID形式存在
	uint8_t g_slot_table_inID[HASCH_SLOT_MAXNUM] = {0};

	// 本机时隙表 以01比特形式存在
	uint8_t g_slot_table_inBit[HASCH_SLOT_MAXNUM / XBSP_CREG_WIDTH] = {0};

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
	 * @brief 初始化 HASCH
	 * @param uint8_t 						f_devID 本机ID
	 *        有效参数:
	 *        - \b 0-254 (255为无效ID)
	 * @return anos_err_t
	 * @note 初始化中会配置空的时隙表,具体配置如下:
	 * 		时隙表:						空
	 * 		错误中断:					使能(测试时关闭,如有需要可以注释开启)
	 * 		时间片完成中断:				使能(测试时关闭,如有需要可以注释开启)
	 * 		OA时隙:						不使能
	 * 		TTIM模式:					不进行脉冲同步
	 * 		STIM模式:					仅强制更新同步
	 * 		rat 时隙的长度(us):			ANOS_RAT_PERIOD_IN_US_DEFAULT
	 * 		cat 时隙的长度(us):			ANOS_CAT_PERIOD_IN_US_DEFAULT
	 * 		oa 时隙的长度(us):			ANOS_OA_PERIOD_IN_US_DEFAULT
	 * 		gi 时隙的长度(us):			ANOS_GI_PERIOD_IN_US_DEFAULT
	 * 		vsn 有效时隙个数:			0(仅RAT)
	 * 		RAT传输提前量(保护)(T):		ANOS_RAT_LEAD_IN_CNT_DEFAULT
	 * 		CAT传输提前量(保护)(T):		ANOS_CAT_LEAD_IN_CNT_DEFAULT
	 * 		TTIM最终状态:				开启
	 * 		STIM最终状态:				开启
	 * 		CPU测试脉冲:				1个
	 *
	 */
	anos_err_t HASCH_Init(uint8_t f_devID)
	{
		anos_err_t r;

		//* 中断初始化
		// Error IT
		XScuGic_SetPriorityTriggerType(&g_scugic,
									   HASCH_ERROR_INTROUT_INTR,
									   0xe0,
									   0x01); // 设置较低中断优先级
		r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic,
										  HASCH_ERROR_INTROUT_INTR,
										  (Xil_InterruptHandler)HASCH_Error_It_Handler,
										  ANOS_NULL);
		if (__anos_unlikely(r != XST_SUCCESS))
		{
			LOCAL_PRINTF("ERR: HASCH Connect Err Interrupt Error\n\r");
			return ANOS_ERROR;
		}
		XScuGic_Enable(&g_scugic, HASCH_ERROR_INTROUT_INTR);
		HASCH_Error_It_Enable();
		// Slice Finish It
		XScuGic_SetPriorityTriggerType(&g_scugic,
									   HASCH_TIME_SLICE_FINISH_INTROUT_INTR,
									   0xe0,
									   0x03); // 设置较低中断优先级
		r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic,
										  HASCH_TIME_SLICE_FINISH_INTROUT_INTR,
										  (Xil_InterruptHandler)HASCH_Slice_Fin_It_Handler,
										  ANOS_NULL);
		anos_clear_ttick_itmask();
		if (__anos_unlikely(r != XST_SUCCESS))
		{
			LOCAL_PRINTF("ERR: HASCH Connect Slice Fin Interrupt Error\n\r");
			return ANOS_ERROR;
		}
		XScuGic_Enable(&g_scugic, HASCH_TIME_SLICE_FINISH_INTROUT_INTR);
		HASCH_Slice_Fin_It_Enable();

		// HASCH_Error_It_Disable();	  // * 测试时关闭,如有需要可以注释开启
		HASCH_Slice_Fin_It_Disable(); // * 测试时关闭,如有需要可以注释开启

		//* S&T Timer初始化
		HASCH_Config_TTIM(SCHPSS_TTIMMOD_NO_PULSE_SYNC_MODE);
		HASCH_Config_STIM(SCHPSS_STIMMOD_IS_ONLY_FORCE_SYNC_MODE);
		HASCH_Update_STIM(0);
		HASCH_OA_Slot_Disable();
		// HASCH_OA_Slot_Enable();
		HASCH_Beacon_Update_Enable();
		// HASCH_Beacon_Update_Disable();

		//* 时隙控制器和时隙表初始化(发送更新命令)
		r = HASCH_Config_Slot(ANOS_RAT_PERIOD_IN_US_DEFAULT,
							  ANOS_CAT_PERIOD_IN_US_DEFAULT,
							  ANOS_OA_PERIOD_IN_US_DEFAULT,
							  ANOS_GI_PERIOD_IN_US_DEFAULT,
							  ANOS_VSN_DEFAULT,
							  ANOS_RAT_LEAD_IN_CNT_DEFAULT,
							  ANOS_CAT_LEAD_IN_CNT_DEFAULT);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: HASCH Config_Slot Error!\n\r");
			return ANOS_ERROR;
		}

		//* 开启相关计时器
		HASCH_STIM_Start();
		HASCH_TTIM_Start();
		//* CPU脉冲测试
		HASCH_CPU_Polling_Pulse(1); // debug

		LOCAL_PRINTF("INF: HASCH Init OK!\n\r");
		return ANOS_EOK;
	}

	/**
	 * @brief HASCH调度器初始化测试函数,必须在初始化后才可以调用
	 * @note 此函数会生成一个01交替的使能时隙表并且向下配置20个可用时隙以供调度
	 * 		然后会读取时bit隙表,可以在debug内查看
	 */
	void HASCH_Init_Test(void)
	{
		uint8_t tmpSlotTableInID[256];
		uint32_t bitTable_tmp[8];

		// 生成ID格式的时隙表
		memset((void *)tmpSlotTableInID, 0, sizeof(tmpSlotTableInID));
		// // uint32_t ix = 0;
		// // for (ix = 0; ix < HASCH_SLOT_MAXNUM; ix++)
		// // {
		// // 	if (ix % 2 == 0)
		// // 	{
		// // 		tmpSlotTableInID[ix] = ANOS_DEVICE_ID;
		// // 	}
		// // 	else
		// // 	{
		// // 		tmpSlotTableInID[ix] = ANOS_DEVICE_INVALID_ID;
		// //         tmpSlotTableInID[ix] = ANOS_DEVICE_ID;
		// // 	}
		// // }
		tmpSlotTableInID[1] = ANOS_DEVICE_ID;
		tmpSlotTableInID[0] = ANOS_DEVICE_INVALID_ID;

		// tmpSlotTableInID[0] = ANOS_DEVICE_ID;
		// 配置时隙表和VSN
		HASCH_Set_Slot_Table_Bit((uint8_t *)tmpSlotTableInID, ANOS_DEVICE_ID, ANOS_VSN_DEFAULT);
		// 读取测试
		HASCH_Get_Slot_Table_Bit(bitTable_tmp);
	}

	/**
	 * @brief 配置时隙相关参数
	 * @param f_ratPeriodInUs rat 时隙的长度(us)
	 * @param f_catPeriodInUs cat 时隙的长度(us)
	 * @param f_oaPeriodInUs oa 时隙的长度(us)
	 * @param f_giPeriodInUs gi 时隙的长度(us)
	 * @param f_vsn 设置有效时隙个数(此函数中一般为0)
	 * @param f_ratLeadInCnt RAT传输提前量(保护)(T)
	 * @param f_catLeadInCnt CAT传输提前量(保护)(T)
	 * @return anos_err_t
	 * @note 一般是初始化时调用此函数,所以VSN一般是0,调用此
	 * 		函数后还要调用 HASCH_Set_Slot_Table_Bit 状态机才会开始
	 */
	anos_err_t HASCH_Config_Slot(uint32_t f_ratPeriodInUs,
								 uint32_t f_catPeriodInUs,
								 uint32_t f_oaPeriodInUs,
								 uint32_t f_giPeriodInUs,
								 uint32_t f_vsn,
								 uint32_t f_ratLeadInCnt,
								 uint32_t f_catLeadInCnt)
	{

		ANOS_DASSERT((f_giPeriodInUs + f_oaPeriodInUs) < f_ratPeriodInUs,
					 "ERR: OA + GI0 Period >= RAT Period !\n\r",
					 ANOS_ERROR);

		hasch_set_rat_period(f_ratPeriodInUs);
		hasch_set_cat_period(f_catPeriodInUs);
		hasch_set_oa_period(f_oaPeriodInUs);
		hasch_set_gi_period(f_giPeriodInUs);
		hasch_set_valid_slot_num(f_vsn);
		hasch_set_rat_trans_lead(f_ratLeadInCnt);
		hasch_set_cat_trans_lead(f_catLeadInCnt);
		// 发送更新信号
		hasch_scheduler_config_ctr(SCHPSS_SCHCC_NO_SCH_CONFIG_CMP);
		hasch_block_wait(1);
		hasch_scheduler_config_ctr(SCHPSS_SCHCC_IS_SCH_CONFIG_CMP);
		hasch_block_wait(1);
		hasch_scheduler_config_ctr(SCHPSS_SCHCC_NO_SCH_CONFIG_CMP);
		return ANOS_EOK;
	}
	/**
	 * @brief 强制更新 SYNC Timer 计数值
	 * @param f_stimInCnt uint32_t (T)
	 * @return None
	 * @note 未测试
	 */
	void HASCH_Update_STIM(uint64_t f_stimInCnt)
	{
		hasch_set_stim_cnt_update(f_stimInCnt);
		// 发送更新信号
		hasch_stim_cnt_update_ctr(SCHPSS_STIMCUC_NO_UPDATE_CMP);
		hasch_block_wait(1);
		hasch_stim_cnt_update_ctr(SCHPSS_STIMCUC_IS_UPDATE_CMP);
		hasch_block_wait(1);
		hasch_stim_cnt_update_ctr(SCHPSS_STIMCUC_NO_UPDATE_CMP);
		return;
	}
	/**
	 * @brief 向PL配置比特格式的时隙表
	 * @param uint8_t[HASCH_SLOT_MAXNUM] 	f_slotTableInID_ptr ID格式的时隙表指针
	 * @param uint8_t 						f_devID 本机ID
	 * @param uint32_t 						f_vsn 有效时隙个数//!(有效时隙个数决定了超帧的格式,每次上电前应当固定,禁止修改)
	 * @note ID(PS) -> Bit(PL)
	 */
	void HASCH_Set_Slot_Table_Bit(uint8_t f_slotTableInID_ptr[HASCH_SLOT_MAXNUM],
								  uint8_t f_devID,
								  uint32_t f_vsn)
	{
		hasch_set_slot_table_bit(f_slotTableInID_ptr, f_devID);
		hasch_set_valid_slot_num(f_vsn);
		// 发送更新信号
		hasch_slot_table_update_ctr(SCHPSS_STUC_NO_SLOT_TABLE_UPDATE_CMP);
		hasch_block_wait(1);
		hasch_slot_table_update_ctr(SCHPSS_STUC_IS_SLOT_TABLE_UPDATE_CMP);
		hasch_block_wait(1);
		hasch_slot_table_update_ctr(SCHPSS_STUC_NO_SLOT_TABLE_UPDATE_CMP);
		hasch_block_wait(10);
	}
	/**
	 * @brief 读取比特格式的时隙表
	 * @param uint32_t[8] 	f_slotTableInBit_ptr Bit格式时隙表指针
	 * @return 返回值在传入参数 f_slotTable_ptr[8] 内
	 * @note Bit(PS) <- Bit(PL)
	 */
	void HASCH_Get_Slot_Table_Bit(uint32_t const f_slotTableInBit_ptr[HASCH_SLOT_MAXNUM / XBSP_CREG_WIDTH])
	{
		hasch_get_slot_table_bit(f_slotTableInBit_ptr);
		return;
	}

	/**
	 * @brief HASCH 错误中断服务句柄
	 * @note 主要用于处理所有各种错误或警告情况
	 */
	__anos_weak void HASCH_Error_It_Handler(void *param)
	{
		LOCAL_PRINTF("ERR: In HASCH_Error_It\n\r");
		//  hasch_is_got_err_interrupt
		if (hasch_is_beacon_out_of_range())
		{
			LOCAL_PRINTF("ERR: Beacon out of range!\n\r");
		}
		else if (hasch_is_beacon_timeout())
		{
			LOCAL_PRINTF("ERR: Beacon time out!\n\r");
		}
		else if (hasch_is_error_slot())
		{
			LOCAL_PRINTF("ERR: Error slot!\n\r");
		}
		else if (hasch_get_larger_than_error() != e_hasch_ok)
		{
			LOCAL_PRINTF("ERR: Get larger sync count!\n\r");
		}
		else if (hasch_get_sync_error() != e_hasch_ok)
		{
			LOCAL_PRINTF("ERR: Sync error!\n\r");
		}
		else if (hasch_is_stim_overflow())
		{
			LOCAL_PRINTF("ERR: Stim overflow!\n\r");
		}
		else if (hasch_get_pulse_sync_error() != e_hasch_ok)
		{
			LOCAL_PRINTF("ERR: Pulse sync error!\n\r");
		}
		else if (hasch_is_preload_error())
		{
			LOCAL_PRINTF("ERR: Preload error!\n\r");
		}
		//* IT Fin
		HASCH_Error_It_Clear();
	}

	/**
	 * @brief HASCH 时间片完成中断服务句柄
	 */
	__anos_weak void HASCH_Slice_Fin_It_Handler(void *param)
	{
		anos_add_ttick();
		LOCAL_PRINTF("LOG: In HASCH_Slice_Fin_It\n\r");

		//* IT Fin
		HASCH_Slice_Fin_It_Clear();
	}

#ifdef __cplusplus
}
#endif // Compatible C++
