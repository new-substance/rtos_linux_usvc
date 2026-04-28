//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:46:13
 * File Name: xbsp_lmac_rx_sr.h
 * Module Name: xbsp configuration register
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * 底层 配置收端状态寄存器 控制组件
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
#ifndef __HA_LMAC_RX_REG_H_PROTECT
#define __HA_LMAC_RX_REG_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "xbsp_creg.h"
#include "anos_ha_lmacdef.h"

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

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

#define CREG_HA_RX_SCIM_BASEADDR XPAR_H_Z7_CTRL_MATRIX_H_DMA_DATA_CTR_RX_M_RX_SCIM_LMAC_BASEADDR
#define CREG_HA_RX_INFO_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR)			 // .PS(R) PL(W) CAT接收端状态上报寄存器 寄存器体积: 32 Bits (1 * 32Bits)
// #define CREG_HA_RX_COMMAND_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR + 4)		 // .PS(W) PL(R) CAT接收端命令寄存器 寄存器体积: 32 Bits (1 * 32Bits)
// #define CREG_HA_RX_ERROR_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR + 8)		 // .PS(R) PL(W) 接收端错误上报寄存器 寄存器体积: 32 Bits (1 * 32Bits)
// #define CREG_HA_RX_ERR_CLC_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR + 12)	 // .PS(W) PL(R) 接收端错误中断清除寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_HA_RX_BEACON_CFG_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR + 4)	 // .PS(W) PL(R) 接收端 BEACON 信息配置寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_HA_RX_BEACON_READY_REG_ADDR (CREG_HA_RX_SCIM_BASEADDR + 8) // .PS(R) PL(W) 接收端 BEACON READY 寄存器 寄存器体积: 32 Bits (1 * 32Bits)

// 收端 FIFO 剩余容量掩码
#define CREG_HA_RX_LEFT_CAPACITY_MASK (ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3 | ANOS_BIT4 | ANOS_BIT5 | \
							   ANOS_BIT6 | ANOS_BIT7 | ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10 | ANOS_BIT11 | \
							   ANOS_BIT12 | ANOS_BIT13)
// 收端 FIFO 剩余容量偏移
#define CREG_HA_RX_LEFT_CAPACITY_OFFSET (0U)

// 收端 FIFO 空状态掩码
#define CREG_HA_RX_FIFO_EMPTY_MASK (ANOS_BIT16)

// 收端 FIFO 满状态掩码
#define CREG_HA_RX_FIFO_FULL_MASK (ANOS_BIT17)

// // 收端 可以接收上报信息掩码
// #define CREG_HA_RX_INFO_REQUIRE_MASK (ANOS_BIT0)

// // 收端 确认上报信息掩码
// #define CREG_HA_RX_INFO_ACKNOWLEDGE_MASK (ANOS_BIT1)

// // 收端 获取上报长度掩码
// #define CREG_HA_RX_GET_LENGTH_MASK (ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3 | ANOS_BIT4 | ANOS_BIT5 | ANOS_BIT6 | \
// 								 ANOS_BIT7 | ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10 | ANOS_BIT11)

// // 收端 错误代码掩码(BIT0-BIT7)
// #define CREG_HA_RX_ERROR_MASK (ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3 | ANOS_BIT4 | ANOS_BIT5 | ANOS_BIT6 | ANOS_BIT7)

// // 收端 中断清除操作掩码(BIT0)
// #define CREG_HA_RX_CLEAR_INTC_MASK (ANOS_BIT0)

// 收端 BEACON READY 掩码
#define CREG_HA_RX_BEACON_READY_MASK (ANOS_BIT0)

// 收端 BEACON 配置 BSSID 高32位掩码
#define CREG_HA_RX_BSSID_CFG_HIGH_MASK  (0x0000ffff)

// 收端 BEACON 配置 BSSID 高32位偏移
#define C_REG_HA_RX_BSSID_CFG_HIGH_OFFSET (32U)

// 收端 BEACON 配置 BSSID 按字节偏移
#define CRAG_HA_RX_BSSID_CFG_BYTE_OFFSET (8U)

// 收端 BEACON 配置 LEVEL 偏移
#define CREG_HA_RX_LEVEL_CFG_OFFSET (16U)

#define anos_ha_lmac_rx_write_reg(register, value) XBSP_CReg_WriteReg32((anos_xreg32_t *)(register), (anos_xreg32_t)value)
#define anos_ha_lmac_rx_read_reg(register) XBSP_CReg_ReadReg32((anos_xreg32_t *)register)
#define anos_ha_lmac_rx_read_bit(register, bit) XBSP_CReg_ReadBit32((anos_xreg32_t *)register, (anos_xreg32_t)bit)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	// /**
	//  * @brief ANOS_HA_Get_Rx_Len
	//  * @param none
	//  * @return uint16_t
	//  * @note 获取收端上传的接收数据包的长度
	//  */
	// ANOS_INLINE uint16_t ANOS_HA_Get_Rx_Len(void)
	// {
	// 	return (uint16_t)(anos_ha_lmac_rx_read_reg(CREG_HA_RX_INFO_REG_ADDR) & CREG_HA_RX_GET_LENGTH_MASK);
	// }

	/**
	 * @brief ANOS_HA_Get_Rx_Left_Capacity
	 * @param none
	 * @return uint8_t
	 * @note 获取收端 FIFO 剩余容量
	 */
	ANOS_INLINE uint8_t ANOS_HA_Get_Rx_Left_Capacity(void)
	{
		return (uint8_t)((anos_ha_lmac_rx_read_reg(CREG_HA_RX_INFO_REG_ADDR) & CREG_HA_RX_LEFT_CAPACITY_MASK) >> CREG_HA_RX_LEFT_CAPACITY_OFFSET);
	}

	/**
	 * @brief ANOS_HA_Is_Rx_FIFO_Empty
	 * @param none
	 * @return anos_bool_t
	 * @note 获取收端 FIFO 的 prog_empty 端口状态
	 */
	ANOS_INLINE anos_bool_t ANOS_HA_Is_Rx_FIFO_Empty(void)
	{
		if (anos_ha_lmac_rx_read_bit(CREG_HA_RX_INFO_REG_ADDR, CREG_HA_RX_FIFO_EMPTY_MASK) != 0)
		{
			return ANOS_TRUE;
		}
		else
		{
			return ANOS_FALSE;
		}
	}

	/**
	 * @brief ANOS_HA_Is_Rx_FIFO_Full
	 * @param none
	 * @return anos_bool_t
	 * @note 获取收端 FIFO 的 prog_full 端口状态
	 */
	ANOS_INLINE anos_bool_t ANOS_HA_Is_Rx_FIFO_Full(void)
	{
		if (anos_ha_lmac_rx_read_bit(CREG_HA_RX_INFO_REG_ADDR, CREG_HA_RX_FIFO_FULL_MASK) != 0)
		{
			return ANOS_TRUE;
		}
		else
		{
			return ANOS_FALSE;
		}
	}

	// /**
	//  * @brief ANOS_HA_Set_Rx_Require_Status
	//  * @param none
	//  * @return void
	//  * @note 设置状态为可以接收收端上报信息
	//  */
	// ANOS_INLINE void ANOS_HA_Set_Rx_Require_Status(void)
	// {
	// 	anos_ha_lmac_rx_write_reg(CREG_HA_RX_COMMAND_REG_ADDR, CREG_HA_RX_INFO_REQUIRE_MASK);
	// }

	// /**
	//  * @brief ANOS_HA_Set_Rx_Ack_Status
	//  * @param none
	//  * @return void
	//  * @note 设置状态为确认收端上报信息
	//  */
	// ANOS_INLINE void ANOS_HA_Set_Rx_Ack_Status(void)
	// {
	// 	anos_ha_lmac_rx_write_reg(CREG_HA_RX_COMMAND_REG_ADDR, CREG_HA_RX_INFO_ACKNOWLEDGE_MASK);
	// }

	// /**
	//  * @brief ANOS_HA_Get_Rx_Err_Code
	//  * @return uint8_t 错误代码(BIT0-BIT7有效)
	//  * @note 读取接收端错误状态寄存器,返回当前错误代码
	//  */
	// ANOS_INLINE uint8_t ANOS_HA_Get_Rx_Err_Code(void)
	// {
	// 	return (uint8_t)anos_ha_lmac_rx_read_reg(CREG_HA_RX_ERROR_REG_ADDR);
	// }

	// /**
	//  * @brief ANOS_HA_Rx_It_Clear
	//  * @note 清除接收端错误中断标志(写清除寄存器BIT0)
	//  */
	// ANOS_INLINE void ANOS_HA_Rx_It_Clear(void)
	// {
	// 	anos_ha_lmac_rx_write_reg(CREG_HA_RX_ERR_CLC_REG_ADDR, CREG_HA_RX_CLEAR_INTC_MASK);
	// }

	/**
	 * @brief ANOS_HA_Rx_Beacon_Read_Ready_Reg
	 * @return uint32_t READY 状态
	 * @note PL收端 BEACON 配置 FIFO 是否 READY
	 */
	ANOS_INLINE uint32_t ANOS_HA_Rx_Beacon_Read_Ready_Reg(void)
	{
		return (uint32_t)anos_ha_lmac_rx_read_reg(CREG_HA_RX_BEACON_READY_REG_ADDR);
	}

	/**
	 * @brief ANOS_HA_Rx_Beacon_Cfg_Data
	 * @note 配置接收端 BEACON 信息
	 */
	ANOS_INLINE void ANOS_HA_Rx_Beacon_Cfg_Data(uint8_t *f_bssid_t, uint8_t f_level)
	{
		uint32_t i;
		uint32_t data_low;
		uint32_t data_high;
		uint64_t bssid;
		bssid = 0;
		for (i = 0; i < ANOS_LOW_MAC_ADDR_MAXLEN; i++)
		{
			bssid = bssid << CRAG_HA_RX_BSSID_CFG_BYTE_OFFSET;
			bssid = bssid | f_bssid_t[i];
		}
		data_low = (uint32_t)bssid;
		data_high = (((uint32_t)(bssid >> C_REG_HA_RX_BSSID_CFG_HIGH_OFFSET)) & CREG_HA_RX_BSSID_CFG_HIGH_MASK) | (((uint32_t)(f_level)) << CREG_HA_RX_LEVEL_CFG_OFFSET);

		// while (1)
		// {
		// 	i = ANOS_HA_Rx_Beacon_Read_Ready_Reg();
		// 	if (i == CREG_HA_RX_BEACON_READY_MASK)
		// 		break;
		// }

		anos_ha_lmac_rx_write_reg(CREG_HA_RX_BEACON_CFG_REG_ADDR, data_low);

		// while (1)
		// {
		// 	i = ANOS_HA_Rx_Beacon_Read_Ready_Reg();
		// 	if (i == CREG_HA_RX_BEACON_READY_MASK)
		// 		break;
		// }
		anos_ha_lmac_rx_write_reg(CREG_HA_RX_BEACON_READY_REG_ADDR, data_high);
		return;
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_CAT_LMAC_RX_SR_H_PROTECT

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
