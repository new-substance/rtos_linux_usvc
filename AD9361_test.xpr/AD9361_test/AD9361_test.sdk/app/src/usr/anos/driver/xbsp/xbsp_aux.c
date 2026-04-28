//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-10 14:04:08
 * File Name: xbsp_aux.c
 * Module Name: ANOS Aux API
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-10
 * ------------------
 * Description:
 * ANOS PL 辅助模块 API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_aux.h"
#include "xbsp_creg.h"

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
	 * @brief 设置混合接入调度器允许 Beacon 更新
	 * @param f_isEnable 是否允许 Beacon 更新的标志
	 *        有效参数:
	 *        - \b ANOS_TRUE: 启用 Beacon 更新
	 *        - \b ANOS_FALSE: 禁用 Beacon 更新
	 * @return anos_err_t
	 *        - \b ANOS_EOK: 操作成功
	 *        - \b ANOS_ERROR: 参数无效
	 * @note 该函数通过修改 XBSP_AAIO_REG_2_ADDR 寄存器中的 Beacon
	 * 		更新位来控制混合接入调度器的 Beacon 更新功能.
	 */
	anos_err_t XBSP_Aux_Set_HASCH_Beacon_Update(anos_bool_t f_isEnable)
	{
		if (f_isEnable == ANOS_TRUE)
		{
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, ANOS_NULL, XBSP_AUX_HASCH_BEACON_UPDATE_MASK);
			return ANOS_EOK;
		}

		if (f_isEnable == ANOS_FALSE)
		{
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_HASCH_BEACON_UPDATE_MASK, ANOS_NULL);
			return ANOS_EOK;
		}

		return ANOS_ERROR;
	}

	/**
	 * @brief 获取混合接入调度器 Beacon 更新状态
	 * @param None
	 * @return anos_bool_t
	 *        - \b ANOS_TRUE: Beacon 更新已启用
	 *        - \b ANOS_FALSE: Beacon 更新未启用
	 * @note 该函数通过读取 XBSP_AAIO_REG_2_ADDR 寄存器中的 Beacon
	 * 		更新标志位来获取混合接入调度器的 Beacon 更新状态.
	 */
	anos_bool_t XBSP_Aux_Get_HASCH_Beacon_Update(void)
	{
		return (XBSP_CReg_ReadBit32_Bool(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_HASCH_BEACON_UPDATE_MASK));
	}

	/**
	 * @brief 通知 PL AD9361 配置完成
	 * @param f_is9361CfgOK AD9361 配置完成的标志
	 *        有效参数:
	 *        - \b ANOS_TRUE: AD9361 配置完成
	 *        - \b ANOS_FALSE: AD9361 配置未完成
	 * @return anos_err_t
	 *        - \b ANOS_EOK: 操作成功
	 *        - \b ANOS_ERROR: 参数无效
	 * @note 该函数通过修改 XBSP_AAIO_REG_2_ADDR 寄存器中的 AD9361 配置
	 * 		完成位来通知 PL 硬件 AD9361 的配置状态.
	 */
	anos_err_t XBSP_Aux_Set_AD9361_Cfg_Done(anos_bool_t f_is9361CfgOK)
	{
		if (f_is9361CfgOK == ANOS_TRUE)
		{
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, ANOS_NULL, XBSP_AUX_AD9361_CFG_DONE_MASK);
			return ANOS_EOK;
		}

		if (f_is9361CfgOK == ANOS_FALSE)
		{
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_AD9361_CFG_DONE_MASK, ANOS_NULL);
			return ANOS_EOK;
		}

		return ANOS_ERROR;
	}

	/**
	 * @brief 获取 AD9361 配置完成状态
	 * @param None
	 * @return anos_bool_t
	 *        - \b ANOS_TRUE: AD9361 配置已完成
	 *        - \b ANOS_FALSE: AD9361 配置未完成
	 * @note 该函数通过读取 XBSP_AAIO_REG_2_ADDR 寄存器中的 AD9361 配置完成标志位
	 * 		来获取 AD9361 的配置状态.
	 */
	anos_bool_t XBSP_Aux_Get_AD9361_Cfg_Done(void)
	{
		return (XBSP_CReg_ReadBit32_Bool(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_AD9361_CFG_DONE_MASK));
	}

	/**
	 * @brief 设置 PL SGDMA 工作模式
	 * @param f_dmaMode SGDMA 工作模式
	 *        有效参数:
	 *        - \b XBSP_AUX_SGDMA_WORK_MOD: MAC 数据 -> DMA1(Rx) 工作模式
	 *        - \b XBSP_AUX_SGDMA_RAT_ECHO_MOD: DMA0(RAT Tx) -> DMA1(Rx) 测试模式
	 *        - \b XBSP_AUX_SGDMA_CAT_ECHO_MOD: DMA2(CAT Tx) -> DMA1(Rx) 测试模式
	 * @return anos_err_t
	 *        - \b ANOS_EOK: 操作成功
	 * @note 该函数通过修改 XBSP_AAIO_REG_2_ADDR 寄存器中的 SGDMA 工作模式位来
	 * 		设置 PL 的 SGDMA 工作模式.默认情况下,若输入无效参数,将设置为
	 * 		XBSP_AUX_SGDMA_WORK_MOD 模式.
	 * 注:
	 *  00 MAC Data -> DMA1(Rx) Work Mod
	 *	01 DMA0(RAT Tx) -> DMA1(Rx) Test Mod
	 *	10 DMA2(CAT Tx) -> DMA1(Rx) Test Mod
	 *	11 R
	 */
	anos_err_t XBSP_Aux_Set_SGDMA_Work_Mod(uint32_t f_dmaMode)
	{
		switch (f_dmaMode)
		{
		case XBSP_AUX_SGDMA_WORK_MOD:
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_SGDMA_WORK_MOD_MASK, XBSP_AUX_SGDMA_WORK_MOD);
			break;
		case XBSP_AUX_SGDMA_RAT_ECHO_MOD:
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_SGDMA_WORK_MOD_MASK, XBSP_AUX_SGDMA_RAT_ECHO_MOD);
			break;
		case XBSP_AUX_SGDMA_CAT_ECHO_MOD:
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_SGDMA_WORK_MOD_MASK, XBSP_AUX_SGDMA_CAT_ECHO_MOD);
			break;

		default:
			XBSP_CReg_ModifyReg32(XBSP_AAIO_REG_2_ADDR, XBSP_AUX_SGDMA_WORK_MOD_MASK, XBSP_AUX_SGDMA_WORK_MOD);
			break;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 获取 PL SGDMA 工作模式
	 * @param None
	 * @return uint32_t
	 *        - \b XBSP_AUX_SGDMA_WORK_MOD: MAC 数据 -> DMA1(Rx) 工作模式
	 *        - \b XBSP_AUX_SGDMA_RAT_ECHO_MOD: DMA0(RAT Tx) -> DMA1(Rx) 测试模式
	 *        - \b XBSP_AUX_SGDMA_CAT_ECHO_MOD: DMA2(CAT Tx) -> DMA1(Rx) 测试模式
	 * @note 该函数通过读取 XBSP_AAIO_REG_2_ADDR 寄存器中的 SGDMA 工作模式位来获取当前 SGDMA 工作模式.
	 */
	uint32_t XBSP_Aux_Get_SGDMA_Work_Mod(void)
	{
		uint32_t tmpRegVal;

		tmpRegVal = XBSP_CReg_ReadReg32(XBSP_AAIO_REG_2_ADDR);
		return (tmpRegVal & XBSP_AUX_SGDMA_WORK_MOD_MASK);
	}

	/**
	 * @brief 获取 PL reset 好标志
	 * @param None
	 * @return anos_bool_t
	 *        - \b ANOS_TRUE: PL reset 完成
	 *        - \b ANOS_FALSE: PL reset 未完成
	 * @note 该函数通过读取 XBSP_AAIO_REG_0_ADDR 寄存器中的 PL reset 好
	 * 		标志位来判断 PL 的复位状态.
	 */
	anos_bool_t XBSP_Aux_Get_PL_Reset_Good(void)
	{
		return (XBSP_CReg_ReadBit32_Bool(XBSP_AAIO_REG_0_ADDR, XBSP_AUX_PL_RESET_GOOD_MASK));
	}

#ifdef __cplusplus
}
#endif // Compatible C++