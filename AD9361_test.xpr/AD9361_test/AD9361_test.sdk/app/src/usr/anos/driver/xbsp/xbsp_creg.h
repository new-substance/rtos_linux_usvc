//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:46:13
 * File Name: xbsp_creg.h
 * Module Name: xbsp configuration register
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * 底层 配置寄存器 控制组件
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_CREG_H_PROTECT
#define __XBSP_CREG_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xil_io.h"
#include "xparameters.h"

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

// 各SCI模块定义最大可用地址数目
#define XBSP_CREG_SCIM_HA_SCH_REG_MUXNUN (32U)
#define XBSP_CREG_SCIM_RAT_LMAC_REG_MUXNUN (32U)
#define XBSP_CREG_SCIM_RAT_PHY_REG_MUXNUN (32U)
#define XBSP_CREG_SCIM_CAT_LMAC_REG_MUXNUN (32U)
#define XBSP_CREG_SCIM_CAT_PHY_REG_MUXNUN (32U)
// 每个寄存器Bit数
#define XBSP_CREG_WIDTH (32U)

// 混合接入 同步配置互联基地址
#define XBSP_CREG_SCIM_HA_SCH_BASEADDR XPAR_H_HA_SCIM_H_HA_SCH_M_HA_SCH_TOP_BASEADDR
// RAT LOWMAC 同步配置互联基地址
#define XBSP_CREG_SCIM_RAT_LMAC_BASEADDR XPAR_H_HA_SCIM_M_SCIM_RAT_LMAC_BASEADDR
// RAT PHY 同步配置互联基地址
#define XBSP_CREG_SCIM_RAT_PHY_BASEADDR XPAR_H_HA_SCIM_M_SCIM_RAT_PHY_BASEADDR
// CAT LOWMAC 同步配置互联基地址
#define XBSP_CREG_SCIM_CAT_LMAC_BASEADDR XPAR_H_HA_SCIM_M_SCIM_CAT_LMAC_BASEADDR
// CAT PHY 同步配置互联基地址
#define XBSP_CREG_SCIM_CAT_PHY_BASEADDR XPAR_H_HA_SCIM_M_SCIM_CAT_PHY_BASEADDR

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t XBSP_Creg_Init(void);

	/**
	 * @brief XBSP_CReg_SetBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 置位32位寄存器中的某一位
	 */
	ANOS_INLINE void XBSP_CReg_SetBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		anos_xreg32_t tmpVal = Xil_In32(f_regAddr);
		Xil_Out32(f_regAddr, (tmpVal | f_bit));
	}

	/**
	 * @brief XBSP_CReg_ClearBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 清除32位寄存器中的某一位
	 */
	ANOS_INLINE void XBSP_CReg_ClearBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		anos_xreg32_t tmpVal = Xil_In32(f_regAddr);
		Xil_Out32(f_regAddr, (tmpVal & (~f_bit)));
	}

	/**
	 * @brief XBSP_CReg_ReadBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return anos_xreg32_t
	 * @note 读取32位寄存器中的某一比特,返回掩码值,全0或f_bit位为1
	 */
	ANOS_INLINE anos_xreg32_t XBSP_CReg_ReadBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		return ((anos_xreg32_t)((Xil_In32(f_regAddr)) & (f_bit)));
	}

	/**
	 * @brief XBSP_CReg_ReadBit32_Bool
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return anos_bool_t
	 * @note 读取32位寄存器中的某一比特,返回bool值
	 */
	ANOS_INLINE anos_bool_t XBSP_CReg_ReadBit32_Bool(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		return (!(!((Xil_In32(f_regAddr)) & (f_bit))));
	}

	/**
	 * @brief XBSP_CReg_WriteReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_val anos_xreg32_t
	 * @return None
	 * @note 直接写入32位寄存器
	 */
	ANOS_INLINE void XBSP_CReg_WriteReg32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_val)
	{
		Xil_Out32(f_regAddr, f_val);
	}

	/**
	 * @brief ANOS_XrBit_bool32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_val anos_xreg32_t
	 * @return anos_xreg32_t
	 * @note 直接读取32位寄存器
	 */
	ANOS_INLINE anos_xreg32_t XBSP_CReg_ReadReg32(anos_xreg32_t *f_regAddr)
	{
		return ((anos_xreg32_t)(Xil_In32(f_regAddr)));
	}

	/**
	 * @brief XBSP_CReg_ClearReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @return None
	 * @note 直接清零32位寄存器
	 */
	ANOS_INLINE void XBSP_CReg_ClearReg32(anos_xreg32_t *f_regAddr)
	{
		Xil_Out32(f_regAddr, 0x00000000);
	}

	/**
	 * @brief XBSP_CReg_ModifyReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针(地址)
	 * @param f_clearMask anos_xreg32_t 清零掩码
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @param f_setMask anos_xreg32_t 置位掩码
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 自由配置32位寄存器
	 */
	ANOS_INLINE void XBSP_CReg_ModifyReg32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_clearMask, anos_xreg32_t f_setMask)
	{
		XBSP_CReg_WriteReg32((f_regAddr), (((XBSP_CReg_ReadReg32(f_regAddr)) & (~(f_clearMask))) | (f_setMask)));
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_CREG_H_PROTECT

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
