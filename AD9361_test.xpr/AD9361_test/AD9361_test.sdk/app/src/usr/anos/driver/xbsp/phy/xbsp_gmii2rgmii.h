//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-31 20:47:27
 * File Name: xbsp_gmii2rgmii.h
 * Module Name: XBSP GMII To RGMII
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-31
 * ------------------
 * Description:
 * GMII To RGMII 驱动API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_GMII2RGMII_H_PROTECT
#define __XBSP_GMII2RGMII_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xbsp_emacps.h"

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

/**
 * @brief PL 转接器 PHY地址
 * @note 和PLIP核配置相关,默认9
 */
#define XBSP_G2R_PHY_ADDR (9U)

/**
 * @brief PL 转接器 PHY默认延时值
 * @note 默认 200 (unit)
 */
#define XBSP_G2R_PHY_DELAY_DEFAULT (10U)

	/**
	 * @brief 定义GMII到RGMII核的PHY寄存器地址
	 *        该枚举类型用于指定GMII到RGMII核中与外部PHY相关的寄存器地址,
	 *        通过MDIO接口访问这些寄存器以配置或读取外部PHY的状态和速度信息.
	 * @param xbsp_g2r_phy_reg_addr_t
	 *        有效参数:
	 *        - \b e_g2r_phy_reg_core_control   : 核心控制寄存器,用于复位和速度选择
	 *        - \b e_g2r_phy_reg_phy_id         : 外部PHY地址寄存器,用于配置外部PHY的ID
	 *        - \b e_REG_PHY_STATUS_ID          : 外部PHY状态寄存器ID
	 *        - \b e_REG_PHY_STATUS_CONTENTS    : 外部PHY状态寄存器内容
	 *        - \b e_REG_PHY_SPEED_ID           : 外部PHY速度位寄存器ID
	 *        - \b e_REG_PHY_SPEED_POS          : 外部PHY速度位位置
	 *        - \b e_REG_PHY_SPEED_CONTENTS     : 外部PHY速度位寄存器内容
	 */
	typedef enum
	{
		e_g2r_phy_reg_core_control = 0x10,	  // 核心控制寄存器,用于复位和速度选择
		e_g2r_phy_reg_phy_id = 0x11,		  // 外部PHY地址寄存器,用于配置外部PHY的ID
		e_g2r_phy_reg_status_id = 0x12,		  // 外部PHY状态寄存器ID,用于配置状态寄存器地址和自动协商监控
		e_g2r_phy_reg_status_contents = 0x13, // 外部PHY状态寄存器内容,存储监听到的状态数据(只读)
		e_g2r_phy_reg_speed_id = 0x14,		  // 外部PHY速度位寄存器ID,用于指定速度寄存器地址
		e_g2r_phy_reg_speed_pos = 0x15,		  // 外部PHY速度位位置,定义各速度状态位在寄存器中的位置
		e_g2r_phy_reg_speed_contents = 0x16	  // 外部PHY速度位寄存器内容,存储监听到的速度数据(只读)
	} xbsp_g2r_phy_reg_addr_t;

	/**
	 * @brief 定义GMII到RGMII核的速度选择枚举
	 * @param xbsp_g2r_speed_t
	 *        有效参数:
	 *        - \b e_g2r_speed_10mbps    : 10 Mb/s
	 *        - \b e_g2r_speed_100mbps   : 100 Mb/s
	 *        - \b e_g2r_speed_1000mbps  : 1000 Mb/s
	 */
	typedef enum
	{
		e_g2r_speed_10mbps = 0x0000,  // Bit 6=0, Bit 13=0
		e_g2r_speed_100mbps = 0x2000, // Bit 6=0, Bit 13=1
		e_g2r_speed_1000mbps = 0x0040 // Bit 6=1, Bit 13=0
	} xbsp_g2r_speed_t;

	/**
	 * @brief AN状态监听使能枚举
	 * @param xbsp_g2r_an_monitor_t
	 *        有效参数:
	 *        - \b e_g2r_an_monitor_disable
	 *        - \b e_g2r_an_monitor_enable
	 */
	typedef enum
	{
		e_g2r_an_monitor_disable = 0,
		e_g2r_an_monitor_enable = 1
	} xbsp_g2r_an_monitor_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t xbsp_g2r_configure_core_control(xbsp_emacps_devd_t *f_emacps_d_ptr,
													  uint8_t f_phyAddr,
													  uint8_t f_isReset,
													  xbsp_g2r_speed_t f_speed);
	extern anos_err_t xbsp_g2r_configure_phy_id(xbsp_emacps_devd_t *f_emacps_d_ptr,
												uint8_t f_phyAddr,
												uint8_t f_extPhyId);
	extern anos_err_t xbsp_g2r_configure_status_id(xbsp_emacps_devd_t *f_emacps_d_ptr,
												   uint8_t f_phyAddr,
												   xbsp_g2r_an_monitor_t an_enable,
												   uint8_t an_complete_pos,
												   uint8_t status_reg_addr);
	extern anos_err_t xbsp_g2r_configure_speed_pos(xbsp_emacps_devd_t *f_emacps_d_ptr,
												   uint8_t f_phyAddr,
												   uint8_t speed_10_pos,
												   uint8_t speed_100_pos,
												   uint8_t speed_1g_pos);
	extern anos_err_t xbsp_g2r_configure_speed_id(xbsp_emacps_devd_t *f_emacps_d_ptr,
												  uint8_t f_phyAddr,
												  uint8_t speed_reg_addr);

	extern anos_err_t xbsp_g2r_read_core_control(xbsp_emacps_devd_t *f_emacps_d_ptr,
												 uint8_t f_phyAddr,
												 uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_phy_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_status_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_status_contents(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_speed_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_speed_pos(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);
	extern anos_err_t xbsp_g2r_read_speed_contents(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr);

	extern anos_err_t XBSP_G2R_ETH1_MV88E1512_Config(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr);
	extern anos_err_t XBSP_G2R_Dump(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_GMII2RGMII_H_PROTECT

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