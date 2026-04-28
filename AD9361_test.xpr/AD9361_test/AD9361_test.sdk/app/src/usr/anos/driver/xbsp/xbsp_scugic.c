//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-26 13:21:34
 * File Name: xbsp_scugic.c
 * Module Name: xbsp_scugic
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-26
 * ------------------
 * Description:
 * SCUGIC操作和初始化驱动,其余各外设的初始化均在其对应驱动内完成,这里仅初始化GIC和各种
 * 外设中断,因为要初始化外设中断,注意要在初始化完外设后调用
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_scugic.h"
#include "xbsp_sgdma.h"
#include "xscugic.h"
#include "xparameters.h"
#include "xil_io.h"
#include "anoscore.h"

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

#define GIC_DIST_BASE 0xF8F01000U
#define GIC_ICDIPTR_BASE (GIC_DIST_BASE + 0x800U)
#define GIC_SPI_INT_ID_START 32U
#define GIC_TARGET_CPU1_MASK 0x02U

	XScuGic g_scugic;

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
				Related referential function body
	\*-------------------------------------------------------*/

	/**
	 * @brief XBSP_SCUGIC_Init
	 * @return None
	 * @note 必须在所有外设中断注册前调用!
	 */
	anos_err_t XBSP_SCUGIC_Init(void)
	{
		// GIC Init
		anos_err_t r = 0;
		XScuGic_Config *tmp_gicCfg;
		tmp_gicCfg = XScuGic_LookupConfig(XPAR_SCUGIC_0_DEVICE_ID);
		if (NULL == tmp_gicCfg)
		{
			return ANOS_ERROR;
		}

		r = XScuGic_CfgInitialize(&g_scugic, tmp_gicCfg, tmp_gicCfg->CpuBaseAddress);
		if (r != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}
		Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT,
									 (Xil_ExceptionHandler)XScuGic_InterruptHandler,
									 &g_scugic);
		return ANOS_EOK;
	}

	void XBSP_SCUGIC_Route_SPI_To_CPU1(u32 IntrId)
	{
		u32 RegOffset;
		u32 MaskShift;
		u32 RegValue;

		if (IntrId < GIC_SPI_INT_ID_START)
		{
			return;
		}

		RegOffset = GIC_ICDIPTR_BASE + (IntrId & ~0x3U);
		MaskShift = (IntrId & 0x3U) * 8U;

		_critical_sec_start(gic_route_irq);
		RegValue = Xil_In32(RegOffset);
		RegValue &= ~(0xFFU << MaskShift);
		RegValue |= (GIC_TARGET_CPU1_MASK << MaskShift);
		Xil_Out32(RegOffset, RegValue);
		_critical_sec_end(gic_route_irq);
	}

	int XBSP_SCUGIC_Connect_Route_SPI(XScuGic *InstancePtr,
									  u32 Int_Id,
									  Xil_InterruptHandler Handler,
									  void *CallBackRef)
	{
		int status;

		status = XScuGic_Connect(InstancePtr, Int_Id, Handler, CallBackRef);
		if (status != XST_SUCCESS)
		{
			return status;
		}

		XBSP_SCUGIC_Route_SPI_To_CPU1(Int_Id);
		return XST_SUCCESS;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
