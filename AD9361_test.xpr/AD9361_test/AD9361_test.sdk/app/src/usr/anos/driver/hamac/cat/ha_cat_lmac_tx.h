//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:46:13
 * File Name: xbsp_lmac_tx_er.h
 * Module Name: xbsp configuration register
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * CAT发送端错误状态寄存器控制组件
 * 提供对发送端错误状态寄存器的配置与访问接口
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
#ifndef __HA_CAT_LMAC_TX_H_PROTECT
#define __HA_CAT_LMAC_TX_H_PROTECT

/*---------------------------*\
		  Include
\*---------------------------*/
#include "xbsp_creg.h" // 包含寄存器操作基础组件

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
#define DEBUG_LOCAL_LOG_OUTPUT 1 // 本地调试日志输出控制
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF // 启用系统日志输出
#else
#define LOCAL_PRINTF // 禁用日志输出
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/


// 寄存器基地址定义
#define CREG_CAT_TX_REG_BASEADDR XPAR_H_HA_SCIM_H_SCIM_CAT_LMAC_M_CAT_TX_SCIM_LMAC_BASEADDR // 发送端错误模块基地址
#define CREG_CAT_TX_ER_CODE_ADDR (CREG_CAT_TX_REG_BASEADDR)									// PS(R) PL(W) 错误代码寄存器地址(只读) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_CAT_TX_SR_ADDR (CREG_CAT_TX_REG_BASEADDR + 4)									// PS(R) PL(W) CAT发端信息上报寄存器(只读) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_CAT_TX_ER_INTC_CLEAR_ADDR (CREG_CAT_TX_REG_BASEADDR + 8)						// PS(W) PL(R) 中断清除寄存器地址(可写) 寄存器体积: 32 Bits (1 * 32Bits)

// 错误代码掩码(BIT0-BIT7)
#define CREG_CAT_TX_ERROR_MASK (ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3 | ANOS_BIT4 | ANOS_BIT5 | ANOS_BIT6 | ANOS_BIT7)
// 中断清除操作掩码(BIT0)
#define CREG_CAT_TX_CLEAR_INTC_MASK (ANOS_BIT0)

// 寄存器位域掩码
#define CREG_CAT_TX_SR_FIFO_LEFT_MASK (ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3 | ANOS_BIT4 | ANOS_BIT5 | ANOS_BIT6 | ANOS_BIT7 | \
									   ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10 | ANOS_BIT11 | ANOS_BIT12 | ANOS_BIT13 | ANOS_BIT14 | ANOS_BIT15) // 剩余容量位域(BIT0-BIT15)

#define CREG_CAT_TX_FIFO_EMPTY_MASK (ANOS_BIT16) // 空状态标志位

#define CREG_CAT_TX_FIFO_FULL_MASK (ANOS_BIT17) // 满状态标志位

// 寄存器操作宏
/**
 * @brief 写寄存器宏
 * @param register 寄存器地址
 * @param value 写入的32位值
 */
#define cat_tx_reg_write_reg(register, value) XBSP_CReg_WriteReg32((anos_xreg32_t *)(register), (anos_xreg32_t)value)

/**
 * @brief 读寄存器宏
 * @param register 寄存器地址
 * @return 读取的32位寄存器值
 */
#define cat_tx_reg_read_reg(register) XBSP_CReg_ReadReg32((anos_xreg32_t *)register)

/**
 * @brief 读取寄存器指定位
 * @param register 寄存器地址
 * @param bit 位掩码
 * @return 读取的位状态(0或非0)
 */
#define cat_tx_reg_read_bit(register, bit) XBSP_CReg_ReadBit32((anos_xreg32_t *)register, (anos_xreg32_t)bit)

	/*-------------------------------------------------------*\
						Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Referential function definition
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS_CAT_Get_Tx_Err_Code
	 * @return uint8_t 错误代码(BIT0-BIT7有效)
	 * @note 读取发送端错误状态寄存器,返回当前错误代码
	 */
	ANOS_INLINE uint8_t ANOS_CAT_Get_Tx_Err_Code(void)
	{
		return (uint8_t)cat_tx_reg_read_reg(CREG_CAT_TX_ER_CODE_ADDR);
	}

	/**
	 * @brief ANOS_CAT_Tx_It_Clear
	 * @note 清除发送端错误中断标志(写清除寄存器BIT0)
	 */
	ANOS_INLINE void ANOS_CAT_Tx_It_Clear(void)
	{
		cat_tx_reg_write_reg(CREG_CAT_TX_ER_INTC_CLEAR_ADDR, CREG_CAT_TX_CLEAR_INTC_MASK);
	}

	/**
	 * @brief 获取发送FIFO剩余容量
	 * @return uint16_t 剩余可写入字节数(0-65535)
	 * @note 读取寄存器的低16位获取FIFO剩余空间
	 */
	ANOS_INLINE uint16_t ANOS_CAT_Get_Tx_FIFO_Left(void)
	{
		return (uint16_t)cat_tx_reg_read_reg(CREG_CAT_TX_SR_ADDR);
	}

	/**
	 * @brief 检测FIFO空状态
	 * @return anos_bool_t
	 *         - ANOS_TRUE: FIFO处于空状态
	 *         - ANOS_FALSE: FIFO非空
	 * @note 通过读取BIT16状态判断prog_empty信号
	 */
	ANOS_INLINE anos_bool_t ANOS_CAT_Is_Tx_FIFO_Empty(void)
	{
		return (cat_tx_reg_read_bit(CREG_CAT_TX_SR_ADDR, CREG_CAT_TX_FIFO_EMPTY_MASK) != 0) ? ANOS_TRUE : ANOS_FALSE;
	}

	/**
	 * @brief 检测FIFO满状态
	 * @return anos_bool_t
	 *         - ANOS_TRUE: FIFO处于满状态
	 *         - ANOS_FALSE: FIFO未满
	 * @note 通过读取BIT17状态判断prog_full信号
	 */
	ANOS_INLINE anos_bool_t ANOS_CAT_Is_Tx_FIFO_Full(void)
	{
		return (cat_tx_reg_read_bit(CREG_CAT_TX_SR_ADDR, CREG_CAT_TX_FIFO_FULL_MASK) != 0) ? ANOS_TRUE : ANOS_FALSE;
	}

	extern anos_err_t _anos_cat_lmac_tx_err_it_init(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_CAT_LMAC_TX_H_PROTECT
