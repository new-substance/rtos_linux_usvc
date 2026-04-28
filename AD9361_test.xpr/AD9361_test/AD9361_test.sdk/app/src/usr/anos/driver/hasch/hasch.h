//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-12-31 11:56:54
 * File Name: hasch.h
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
 * 注意:
 *	1. TSO Timer(TTIM)计数寄存器是只读的,PS无法配置,是由PL调度模块维护的一个计时器
 *		仅可以通过改变有效时隙的个数(清0)使TTIM回到纯RAT计数状态
 *	2. Sync Timer(STIM)计数寄存器是只读的,但是PS可以异步配置
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __HASCH_H_PROTECT
#define __HASCH_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xbsp_creg.h"
#include "xbsp_fclk.h"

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

#define HASCH_WORK_FREQ (100000000U) //(Hz) HASCH 工作时钟 default: 100MHz

//* HA SCH配置寄存器定义
#define CREG_SCH_PS_STATUS_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 0)			  //. PS(W) PL(R) 同步计时器PS状态 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_SCH_PL_STATUS_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 4)			  //. PS(R) PL(W) 同步计时器PL状态 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_RAT_SLICE_TIME_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 8)		  //. PS(W) PL(R) RAT时隙长度(us) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_CAT_SLICE_TIME_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 12)		  //. PS(W) PL(R) CAT时隙长度(us) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_OA_SLICE_TIME_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 16)		  //. PS(W) PL(R) OA时隙长度(us) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_GI_SLICE_TIME_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 20)		  //. PS(W) PL(R) 保护时隙长度(us) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_VALID_SLICE_NUM_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 24)		  //. PS(W) PL(R) 有效时隙个数 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_RAT_TRANS_DELAY_LEAD_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 28)	  //. PS(W) PL(R) RAT传输时延提前量(T) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_CAT_TRANS_DELAY_LEAD_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 32)	  //. PS(W) PL(R) CAT传输时延提前量(T) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_SYNC_TIM_CNT_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 36)			  //. PS(R) PL(W) 同步计时器计数(T) 寄存器体积: 64 Bits (2 * 32Bits)
#define CREG_TSO_TIM_CNT_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 44)			  //. PS(R) PL(W) 时间片偏移计时器计数(T) 寄存器体积: 64 Bits (2 * 32Bits)
#define CREG_SLICE_TABLE_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 52)			  //. PS(W) PL(R) 使能时隙表 寄存器体积: 256 Bits (8 * 32Bits)
#define CREG_MOD_CTR_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 84)				  //. PS(W) PL(R) 模块控制字 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_FORCE_CLOCK_OFFSET_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 88)	  //. PS(W) PL(R) 强制时钟偏移控制字(T) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_PULSE_SYNCER_INTERVAL_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 92)  //. PS(W) PL(R) 脉冲同步器计数间隔(T) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_PULSE_SYNCER_DIFFERNCE_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 96) //. PS(W) PL(R) 脉冲同步器差值门限(T) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_SYNC_TIM_CNT_UPADTE_BASEADDR (XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR + 100)	  //. PS(W) PL(R) 同步计时器计数更新(T) 寄存器体积: 64 Bits (2 * 32Bits)

//* PS(W) PL(R) 同步计时器PS状态
#define CREG_SCHPSS_BASEADDR CREG_SCH_PS_STATUS_BASEADDR
// l2 SCHPSS 寄存器比特定义
#define SCHPSS_HAEITE_MASK (ANOS_BIT31) // 混合接入错误中断使能 Hybrid Access Error Interrupt Enable
/* */ #define SCHPSS_HAEITE_DISABLE (SCHPSS_HAEITE_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_HAEITE_ENABLE (SCHPSS_HAEITE_MASK & ANOS_BIT31)

#define SCHPSS_HAEITCLR_MASK (ANOS_BIT30) // 混合接入错误中断清除 Hybrid Access Error Interrupt Clear
/* */ #define SCHPSS_HAEITCLR_NO_CLEAR (SCHPSS_HAEITCLR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_HAEITCLR_CLEAR (SCHPSS_HAEITCLR_MASK & ANOS_BIT30)

#define SCHPSS_HASFITE_MASK (ANOS_BIT29) // 混合接入时间片完成中断使能 Hybrid Access Slice Finish Interrupt Enable
/* */ #define SCHPSS_HASFITE_DISABLE (SCHPSS_HASFITE_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_HASFITE_ENABLE (SCHPSS_HASFITE_MASK & ANOS_BIT29)

#define SCHPSS_HASFITCLR_MASK (ANOS_BIT28) // 混合接入时间片完成中断清除 Hybrid Access Slice Finish Interrupt Clear
/* */ #define SCHPSS_HASFITCLR_NO_CLEAR (SCHPSS_HASFITCLR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_HASFITCLR_CLEAR (SCHPSS_HASFITCLR_MASK & ANOS_BIT28)

#define SCHPSS_OASE_MASK (ANOS_BIT11) // 仅接入时隙使能 Only Access Slot Enable
/* */ #define SCHPSS_OASE_DISABLE (SCHPSS_OASE_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_OASE_ENABLE (SCHPSS_OASE_MASK & ANOS_BIT11)

#define SCHPSS_STIMCUC_MASK (ANOS_BIT10) // 同步计时器计数值配置完成 Sync Timer Count Update Complete
/* */ #define SCHPSS_STIMCUC_NO_UPDATE_CMP (SCHPSS_STIMCUC_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_STIMCUC_IS_UPDATE_CMP (SCHPSS_STIMCUC_MASK & ANOS_BIT10)

#define SCHPSS_TTIMSTR_MASK (ANOS_BIT9) // TSO计时器开始 TSO Timer Start
/* */ #define SCHPSS_TTIMSTR_TSOTIM_STOP (SCHPSS_TTIMSTR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_TTIMSTR_TSOTIM_START (SCHPSS_TTIMSTR_MASK & ANOS_BIT9)

#define SCHPSS_TTIMMOD_MASK (ANOS_BIT8) // TSO计时器同步模式 TSO Timer Sync Mode
/* */ #define SCHPSS_TTIMMOD_NO_PULSE_SYNC_MODE (SCHPSS_TTIMMOD_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_TTIMMOD_IS_PULSE_SYNC_MODE (SCHPSS_TTIMMOD_MASK & ANOS_BIT8)

#define SCHPSS_STIMSTR_MASK (ANOS_BIT7) // 同步计时器开始 Sync Timer Start
/* */ #define SCHPSS_STIMSTR_SYNCTIM_STOP (SCHPSS_STIMSTR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_STIMSTR_SYNCTIM_START (SCHPSS_STIMSTR_MASK & ANOS_BIT7)

#define SCHPSS_STIMMOD_MASK (ANOS_BIT6 | ANOS_BIT5) // 同步计时器同步模式 Sync Timer Sync Mode
/* */ #define SCHPSS_STIMMOD_NO_SYNC_MODE (SCHPSS_STIMMOD_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_STIMMOD_IS_ONLY_PULSE_SYNC_MODE (SCHPSS_STIMMOD_MASK & ANOS_BIT5)
/* */ #define SCHPSS_STIMMOD_IS_ONLY_FORCE_SYNC_MODE (SCHPSS_STIMMOD_MASK & ANOS_BIT6)
/* */ #define SCHPSS_STIMMOD_IS_BOTH_SYNC_MODE (SCHPSS_STIMMOD_MASK & (ANOS_BIT6 | ANOS_BIT5))

#define SCHPSS_CPUPP_MASK (ANOS_BIT4) // CPU轮询脉冲 CPU Polling Pulse方便查看CPU轮询与PL时隙表的同步情况
/* */ #define SCHPSS_CPUPP_NO_CPU_POLLING_PULSE (SCHPSS_CPUPP_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_CPUPP_IS_CPU_POLLING_PULSE (SCHPSS_CPUPP_MASK & ANOS_BIT4)

#define SCHPSS_SCHCC_MASK (ANOS_BIT3) // 调度器配置完成 Scheduler Config Complete用于触发调度器重配置
/* */ #define SCHPSS_SCHCC_NO_SCH_CONFIG_CMP (SCHPSS_SCHCC_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_SCHCC_IS_SCH_CONFIG_CMP (SCHPSS_SCHCC_MASK & ANOS_BIT3)

#define SCHPSS_STUC_MASK (ANOS_BIT2) // 时隙表配置完成 Slot Table Update Complete用于触发时隙表更新
/* */ #define SCHPSS_STUC_NO_SLOT_TABLE_UPDATE_CMP (SCHPSS_STUC_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_STUC_IS_SLOT_TABLE_UPDATE_CMP (SCHPSS_STUC_MASK & ANOS_BIT2)

#define SCHPSS_FPSTS_MASK (ANOS_BIT1 | ANOS_BIT0) // 帧预加载状态 Frame Preload Status
/* */ #define SCHPSS_FPSTS_NO_FRAME_TO_PRELOAD (SCHPSS_FPSTS_MASK & ANOS_BIT_NULL)
/* */ #define SCHPSS_FPSTS_IS_FRAME_PRELOAD_CMP (SCHPSS_FPSTS_MASK & ANOS_BIT0)
/* */ #define SCHPSS_FPSTS_IS_FRAME_PRELOADING (SCHPSS_FPSTS_MASK & ANOS_BIT1)

//* PS(R) PL(W) 同步计时器PL状态
#define CREG_SCHPLS_BASEADDR CREG_SCH_PL_STATUS_BASEADDR //! Read Only
// l2 SCHPLS 寄存器比特定义
#define SCHPLS_HAEIT_MASK (ANOS_BIT31) // 混合接入错误中断 Hybrid Access Schduler Error Interrupt
/* */ #define SCHPLS_HAEIT_NO_IT (SCHPLS_HAEIT_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_HAEIT_IS_IT (SCHPLS_HAEIT_MASK & ANOS_BIT31)

#define SCHPLS_BTORERR_MASK (ANOS_BIT15) // Beacon 时间超限错误代码 Beacon Time Out of Range Error Code
/* */ #define SCHPLS_BTORERR_NO_TIMEOUT (SCHPLS_BTORERR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_BTORERR_IS_TIMEOUT (SCHPLS_BTORERR_MASK & ANOS_BIT15)

#define SCHPLS_BTERR_MASK (ANOS_BIT14) // Beacon 超时错误代码 Beacon Timeout Error Code
/* */ #define SCHPLS_BTERR_NO_TIMEOUT (SCHPLS_BTERR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_BTERR_IS_TIMEOUT (SCHPLS_BTERR_MASK & ANOS_BIT14)

#define SCHPLS_SGERR_MASK (ANOS_BIT13 | ANOS_BIT12 | ANOS_BIT11 | ANOS_BIT10 | ANOS_BIT9 | ANOS_BIT8) // 时隙生成器错误代码 Slot Generator Error Code
/* */ #define SCHPLS_SGERR_ERROR_SOLT_MASK (ANOS_BIT13)
/*		*/ #define SCHPLS_SGERR_NO_ERROR_SOLT (SCHPLS_SGERR_ERROR_SOLT_MASK & ANOS_BIT_NULL)
/*		*/ #define SCHPLS_SGERR_IS_ERROR_SOLT (SCHPLS_SGERR_ERROR_SOLT_MASK & ANOS_BIT13)

/* */ #define SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK (ANOS_BIT12 | ANOS_BIT11 | ANOS_BIT10)
/*		*/ #define SCHPLS_SGERR_NO_PULSE_PERIOD_ERROR (SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK & ANOS_BIT_NULL)
/*		*/ #define SCHPLS_SGERR_LARGER_THAN_RAT_ERROR (SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK & ANOS_BIT10)
/*		*/ #define SCHPLS_SGERR_LARGER_THAN_CAT_ERROR (SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK & ANOS_BIT11)
/*		*/ #define SCHPLS_SGERR_LARGER_THAN_OA_ERROR (SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK & (ANOS_BIT10 | ANOS_BIT11))
/*		*/ #define SCHPLS_SGERR_LARGER_THAN_GI_ERROR (SCHPLS_SGERR_ERROR_PULSE_PERIOD_MASK & ANOS_BIT12)

/* */ #define SCHPLS_SGERR_ERROR_SYNC_MASK (ANOS_BIT9 | ANOS_BIT8)
/*		*/ #define SCHPLS_SGERR_NO_SYNC_ERROR (SCHPLS_SGERR_ERROR_SYNC_MASK & ANOS_BIT_NULL)
/*		*/ #define SCHPLS_SGERR_PULSE_PERIOD_LARGER_THAN_SLICE (SCHPLS_SGERR_ERROR_SYNC_MASK & ANOS_BIT8)
/*		*/ #define SCHPLS_SGERR_FORCE_UPDETA_LARGER_THAN_SLICE (SCHPLS_SGERR_ERROR_SYNC_MASK & ANOS_BIT9)

#define SCHPLS_STIMERR_MASK (ANOS_BIT7) // 同步计时器错误代码 Sync Timer Error Code
/* */ #define SCHPLS_STIMERR_SYNC_TIM_NO_OVERFLOW (SCHPLS_STIMERR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_STIMERR_SYNC_TIM_IS_OVERFLOW (SCHPLS_STIMERR_MASK & ANOS_BIT7)

#define SCHPLS_PSYNCERR_MASK (ANOS_BIT6 | ANOS_BIT5) // 脉冲同步错误代码 Pulse Sync Error Code
/* */ #define SCHPLS_PSYNCERR_NO_EXCEPTION (SCHPLS_PSYNCERR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_PSYNCERR_LARGER_THAN_GATE (SCHPLS_PSYNCERR_MASK & ANOS_BIT5)
/* */ #define SCHPLS_PSYNCERR_FSM_ERROR (SCHPLS_PSYNCERR_MASK & ANOS_BIT6)

#define SCHPLS_CST_MASK (ANOS_BIT4 | ANOS_BIT3 | ANOS_BIT2) // 现在时隙类型 Current Slot Type
/* */ #define SCHPLS_CST_IS_RAT_SLOT (SCHPLS_CST_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_CST_IS_GI0_SLOT (SCHPLS_CST_MASK & ANOS_BIT2)
/* */ #define SCHPLS_CST_IS_OA_SLOT (SCHPLS_CST_MASK & ANOS_BIT3)
/* */ #define SCHPLS_CST_IS_GI1_SLOT (SCHPLS_CST_MASK & (ANOS_BIT2 | ANOS_BIT3))
/* */ #define SCHPLS_CST_IS_GIX_SLOT (SCHPLS_CST_MASK & ANOS_BIT4)
/* */ #define SCHPLS_CST_IS_CAT_ACTIVE_SLOT (SCHPLS_CST_MASK & (ANOS_BIT4 | ANOS_BIT2))
/* */ #define SCHPLS_CST_IS_CAT_INCATIVE_SLOT (SCHPLS_CST_MASK & (ANOS_BIT4 | ANOS_BIT3))

#define SCHPLS_FPERR_MASK (ANOS_BIT1 | ANOS_BIT0) // 帧预加载错误代码 Frame Preload Error Code
/* */ #define SCHPLS_FPERR_NO_EXCEPTION (SCHPLS_FPERR_MASK & ANOS_BIT_NULL)
/* */ #define SCHPLS_FPERR_PRELOAD_TIMEOUT (SCHPLS_FPERR_MASK & ANOS_BIT0)

//* PS(W) PL(R) RAT时隙长度(us @100MHz)
#define CREG_RAST_BASEADDR CREG_RAT_SLICE_TIME_BASEADDR

//* PS(W) PL(R) CAT时隙长度(us @100MHz)
#define CREG_CAST_BASEADDR CREG_CAT_SLICE_TIME_BASEADDR

//* PS(W) PL(R) OA时隙长度(us @100MHz)
#define CREG_OAST_BASEADDR CREG_OA_SLICE_TIME_BASEADDR

//* PS(W) PL(R) 保护时隙长度(us @100MHz)
#define CREG_GIST_BASEADDR CREG_GI_SLICE_TIME_BASEADDR

//* PS(W) PL(R) 有效时隙个数
#define CREG_VSN_BASEADDR CREG_VALID_SLICE_NUM_BASEADDR

//* PS(W) PL(R) RAT传输时延提前量(T)
#define CREG_RATDL_BASEADDR CREG_RAT_TRANS_DELAY_LEAD_BASEADDR

//* PS(W) PL(R) CAT传输时延提前量(T)
#define CREG_CATDL_BASEADDR CREG_CAT_TRANS_DELAY_LEAD_BASEADDR

//* PS(R) PL(W) 同步计时器计数(T)
#define CREG_STCNT_BASEADDR CREG_SYNC_TIM_CNT_BASEADDR //! Read Only

//* PS(R) PL(W) 时间片偏移计时器计数(T)
#define CREG_TSOTCNT_BASEADDR CREG_TSO_TIM_CNT_BASEADDR //! Read Only

//* PS(W) PL(R) 使能时隙表
#define CREG_STAB_BASEADDR CREG_SLICE_TABLE_BASEADDR

//* PS(W) PL(R) 模块控制字 (暂时未实现)
#define CREG_MCTR_BASEADDR CREG_MOD_CTR_BASEADDR

//* PS(W) PL(R) 强制时钟偏移控制字(T) (暂时未实现)
#define CREG_FCO_BASEADDR CREG_FORCE_CLOCK_OFFSET_BASEADDR

//* PS(W) PL(R) 脉冲同步器计数间隔(T)
#define CREG_PSI_BASEADDR CREG_PULSE_SYNCER_INTERVAL_BASEADDR

//* PS(W) PL(R) 脉冲同步器差值门限(T)
#define CREG_PSD_BASEADDR CREG_PULSE_SYNCER_DIFFERNCE_BASEADDR

//* PS(W) PL(R) 同步计时器计数更新(T)
#define CREG_STCNTU_BASEADDR CREG_SYNC_TIM_CNT_UPADTE_BASEADDR

#define HASCH_SLOT_MAXNUM 256

	/**
	 * @brief HASCH 阻塞等待
	 * @param waitCnt uint32_t PL等待周期数(不准确)
	 * @return None
	 */
	ANOS_INLINE void hasch_block_wait(uint32_t waitCnt)
	{
		uint32_t delayIx = (uint32_t)((XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / XBSP_FCLK0_FREQ + 1) * waitCnt);
		while (delayIx > 0 && delayIx <= (uint32_t)((XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / XBSP_FCLK0_FREQ + 1) * waitCnt)) // <=的条件是防止溢出,基本不会发生
		{
			delayIx--;
		}
		return;
	}

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	//* SCHPSS 寄存器 控制函数

	extern void hasch_ha_error_it_enable(void);								   // SCHPSS - HAEITE
	extern void hasch_ha_error_it_disable(void);							   // SCHPSS - HAEITE
	extern void hasch_ha_error_it_clear(uint32_t f_delay);					   // SCHPSS - HAEITCLR
	extern void hasch_ha_slice_fin_it_enable(void);							   // SCHPSS - HASFITE
	extern void hasch_ha_slice_fin_it_disable(void);						   // SCHPSS - HASFITE
	extern void hasch_ha_slice_fin_it_clear(uint32_t f_delay);				   // SCHPSS - HASFITCLR
	extern void hasch_oa_slot_enable(void);									   // SCHPSS - OASE
	extern void hasch_oa_slot_disable(void);								   // SCHPSS - OASE
	extern void hasch_ttim_update_enable(void);								   // AAIO
	extern void hasch_ttim_update_disable(void);							   // AAIO
	extern void hasch_stim_cnt_update_ctr(uint32_t f_stimUpdateStatus);		   // SCHPSS - STIMCUC
	extern void hasch_ttim_start(void);										   // SCHPSS - TTIMSTR
	extern void hasch_ttim_stop(void);										   // SCHPSS - TTIMSTR
	extern void hasch_ttim_set_mode(uint32_t f_tsoTimSyncMod);				   // SCHPSS - TTIMMOD
	extern void hasch_stim_start(void);										   // SCHPSS - STIMSTR
	extern void hasch_stim_stop(void);										   // SCHPSS - STIMSTR
	extern void hasch_stim_set_mode(uint32_t f_syncTimSyncMod);				   // SCHPSS - STIMMOD
	extern void hasch_cpu_polling_pulse_ctr(uint32_t f_cpuPollingStatus);	   // SCHPSS - CPUPP
	extern void hasch_scheduler_config_ctr(uint32_t f_schCfgStatus);		   // SCHPSS - SCHCC
	extern void hasch_slot_table_update_ctr(uint32_t f_slotTableUpdateStatus); // SCHPSS - STUC
	extern void hasch_preload_status_ctr(uint32_t f_preloadStatus);			   // SCHPSS - FPSTS

	//* SCHPLS 寄存器 控制函数

	/**
	 * @brief HASCH 错误(警告)代码
	 * @param anos_hasch_err_t
	 *        有效参数:
	 *        - \b e_hasch_ok 无错误或警告
	 *        - \b e_hasch_gotErrIt 中断错误信号位
	 *        - \b e_hasch_beaconOutOfRange  收到超时限Beacon (在RAT时间之外的Beacon)
	 *        - \b e_hasch_beaconTimeout Beacon更新超时 (当强制更新时间和脉冲同步更新冲突时,会让强制更新退避5个时钟再更新,如果超时则会有此警告,但这种情况极少发生)
	 *        - \b e_hasch_gotErrSlot PL运行到了错误的时隙 (正常工作状态下不肯出现)
	 *        - \b e_hasch_pulseValBiggerThanRat 脉冲更新值大于 RAT 时隙计数值 [错误]
	 *        - \b e_hasch_pulseValBiggerThanCat 脉冲更新值大于 CAT 时隙计数值 [错误]
	 *        - \b e_hasch_pulseValBiggerThanOA 脉冲更新值大于 OA 时隙计数值 [错误]
	 *        - \b e_hasch_pulseValBiggerThanGI 脉冲更新值大于 GI 时隙计数值 [警告]
	 *        - \b e_hasch_pulseValBiggerThanSlice 脉冲同步绝对值大于周期 [严重警告]
	 *        - \b e_hasch_forceValBiggerThanSlice 强制更新绝对值大于周期 [错误]
	 *        - \b e_hasch_stimOverflow 计时器溢出异常 [错误] (正常情况下5400年溢出一次 @100MHz)
	 *        - \b e_hasch_pusleValOutOfRange 脉冲同步模块 M_Pulse_Sync 计算出的同步差值超过了给定门限(此时PL不会将这个差值更新)
	 *        - \b e_hasch_pusleStateErr 脉冲同步模块 M_Pulse_Sync 出现了未知状态(正常情况下不可能)
	 *        - \b e_hasch_preloadTimeout 检测到帧预加载响应超时
	 *        - \b e_hasch_unknowErr 未知错误
	 * @note 为了赶时间警告和错误都使用了同一个中断,且只设置了总的中断使能
	 * 		除了以上情况外的其他值均为未定义错误(e_hasch_unknowErr)
	 * 		此外注意这个寄存器是只读的,所有状态都是PL上报的
	 */
	typedef enum
	{
		e_hasch_ok = 0,
		// cReg_SCHPLS - HAEIT
		e_hasch_gotErrIt,
		// cReg_SCHPLS - BTORERR
		e_hasch_beaconOutOfRange,
		// cReg_SCHPLS - BTERR
		e_hasch_beaconTimeout,
		// cReg_SCHPLS - SGERR[5:5]
		e_hasch_gotErrSlot,
		// cReg_SCHPLS - SGERR[4:2]
		e_hasch_pulseValBiggerThanRat,
		e_hasch_pulseValBiggerThanCat,
		e_hasch_pulseValBiggerThanOA,
		e_hasch_pulseValBiggerThanGI,
		// cReg_SCHPLS - SGERR[1:0]
		e_hasch_pulseValBiggerThanSlice,
		e_hasch_forceValBiggerThanSlice,
		// cReg_SCHPLS - STIMERR
		e_hasch_stimOverflow,
		// cReg_SCHPLS - PSYNCERR
		e_hasch_pusleValOutOfRange,
		e_hasch_pusleStateErr,
		// cReg_SCHPLS - FPERR
		e_hasch_preloadTimeout,
		// Other
		e_hasch_unknowErr
	} anos_hasch_err_t;

	/**
	 * @brief 现在时隙类型枚举
	 * @param anos_hasch_cst_t (详见 多跳组网状态机与帧结构.vsdx 时间片时隙划分)
	 *        有效参数:
	 *        - \b e_cst_rat_slot
	 *        - \b e_cst_gi0_slot
	 *        - \b e_cst_oa_slot
	 *        - \b e_cst_gi1_slot
	 *        - \b e_cst_gix_slot
	 *        - \b e_cst_cat_active_slot
	 *        - \b e_cst_cat_inactive_slot
	 *        - \b e_cst_r1_slot
	 * @return None
	 * @note 枚举值与PL宏定义一一对应
	 * 	e_cst_rat_slot <-> CST_RAT_SLOT (3'b000)
	 * 	e_cst_gi0_slot <-> CST_GI0_SLOT (3'b001)
	 * 	e_cst_oa_slot <-> CST_OA_SLOT (3'b010)
	 * 	e_cst_gi1_slot <-> CST_GI1_SLOT (3'b011)
	 * 	e_cst_gix_slot <-> CST_GIX_SLOT (3'b100)
	 * 	e_cst_cat_active_slot <-> CST_CAT_ACTIVE_SLOT (3'b101)
	 * 	e_cst_cat_inactive_slot <-> CST_CAT_INACTIVE_SLOT (3'b110)
	 * 	e_cst_r1_slot <-> CST_R1_SLOT (3'b111)
	 */
	typedef enum
	{
		e_cst_rat_slot = 0,
		e_cst_gi0_slot = 1,
		e_cst_oa_slot = 2,
		e_cst_gi1_slot = 3,
		e_cst_gix_slot = 4,
		e_cst_cat_active_slot = 5,
		e_cst_cat_inactive_slot = 6,
		e_cst_r1_slot = 7
	} anos_hasch_cst_t;

/**/ #define hasch_is_got_err_interrupt() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_HAEIT_MASK)	 // cReg_SCHPLS - HAEIT
/**/ #define hasch_is_beacon_out_of_range() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_BTORERR_MASK) // cReg_SCHPLS - BTORERR
/**/ #define hasch_is_beacon_timeout() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_BTERR_MASK)		 // cReg_SCHPLS - BTERR
/**/ #define hasch_is_error_slot() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_SGERR_ERROR_SOLT_MASK) // cReg_SCHPLS - SGERR[5:5]
	extern anos_hasch_err_t hasch_get_larger_than_error(void);																	 // cReg_SCHPLS - SGERR[4:2]
	extern anos_hasch_err_t hasch_get_sync_error(void);																			 // cReg_SCHPLS - SGERR[1:0]
/**/ #define hasch_is_stim_overflow() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_STIMERR_MASK)		 // cReg_SCHPLS - STIMERR
	extern anos_hasch_err_t hasch_get_pulse_sync_error(void);																	 // cReg_SCHPLS - PSYNCERR
	extern anos_hasch_cst_t hasch_get_slot_type(void);																			 // cReg_SCHPLS - CST
/**/ #define hasch_is_preload_error() XBSP_CReg_ReadBit32_Bool((anos_xreg32_t *)CREG_SCHPLS_BASEADDR, SCHPLS_FPERR_MASK)		 // cReg_SCHPLS - FPERR

	//* 其他寄存器 控制函数

/**/ #define hasch_set_rat_period(f_ratPeriodInUs) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_RAST_BASEADDR, f_ratPeriodInUs) // 设置 rat 时隙的长度(us)
/**/ #define hasch_get_rat_period() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_RAST_BASEADDR)								  // 获取 rat 时隙的长度(us)
/**/ #define hasch_set_cat_period(f_catPeriodInUs) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_CAST_BASEADDR, f_catPeriodInUs) // 设置 cat 时隙的长度(us)
/**/ #define hasch_get_cat_period() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_CAST_BASEADDR)								  // 获取 cat 时隙的长度(us)
/**/ #define hasch_set_oa_period(f_oaPeriodInUs) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_OAST_BASEADDR, f_oaPeriodInUs)	  // 设置 oa 时隙的长度(us)
/**/ #define hasch_get_oa_period() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_OAST_BASEADDR)									  // 获取 oa 时隙的长度(us)
/**/ #define hasch_set_gi_period(f_giPeriodInUs) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_GIST_BASEADDR, f_giPeriodInUs)	  // 设置 gi 时隙的长度(us)
/**/ #define hasch_get_gi_period() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_GIST_BASEADDR)									  // 获取 gi 时隙的长度(us)

/**/ #define hasch_set_valid_slot_num(f_vsn) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_VSN_BASEADDR, f_vsn)					 // 设置有效时隙个数(vsn:0~256)
/**/ #define hasch_get_valid_slot_num() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_VSN_BASEADDR)									 // 获取有效时隙个数
/**/ #define hasch_set_rat_trans_lead(f_ratLeadInCnt) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_RATDL_BASEADDR, f_ratLeadInCnt) // 设置RAT传输提前量(保护)
/**/ #define hasch_get_rat_trans_lead() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_RATDL_BASEADDR)								 // 获取RAT传输提前量(保护)
/**/ #define hasch_set_cat_trans_lead(f_catLeadInCnt) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_CATDL_BASEADDR, f_catLeadInCnt) // 设置CAT传输提前量(保护)
/**/ #define hasch_get_cat_trans_lead() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_CATDL_BASEADDR)								 // 获取CAT传输提前量(保护)

	extern uint64_t hasch_get_stim_cnt(void); // 获取 STIM 64位计数值 // cReg_STCNT PS Read Only
	extern uint64_t hasch_get_ttim_cnt(void); // 获取 TTIM 64位计数值 // cReg_TSOTCNT PS Read Only
	extern void hasch_set_slot_table_bit(uint8_t f_slotTable_ptr[HASCH_SLOT_MAXNUM], uint8_t f_devID);
	extern void hasch_get_slot_table_bit(uint32_t f_slotTable_ptr[8]);

/**/ #define hasch_set_pulse_sync_interval(f_psiInCnt) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_PSI_BASEADDR, f_psiInCnt) // 设置脉冲同步器周期长度
/**/ #define hasch_get_pulse_sync_interval() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_PSI_BASEADDR)						// 获取脉冲同步器周期长度
/**/ #define hasch_set_pulse_sync_diff(f_psdInCnt) XBSP_CReg_WriteReg32((anos_xreg32_t *)CREG_PSD_BASEADDR, f_psdInCnt)		// 设置脉冲同步器偏差门限
/**/ #define hasch_get_pulse_sync_diff() XBSP_CReg_ReadReg32((anos_xreg32_t *)CREG_PSD_BASEADDR)							// 获取脉冲同步器偏差门限

	extern void hasch_set_stim_cnt_update(uint64_t f_cntVal);

	//* 常用API

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HASCH_H_PROTECT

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