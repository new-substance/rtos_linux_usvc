//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU					██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-04 15:10:14
 * File Name: xbsp_marvell_88e1512.h
 * Module Name: Marvell Tech 88E1512 PHY芯片驱动
 * Target Devices: *
 * Tool Versions: Vivado 2021.2
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-04
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_MV88E1512_H_PROTECT
#define __XBSP_MV88E1512_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xbsp_phy_802_3.h"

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

	/*------------------------------------*\
			   Marvell 专用寄存器定义
	\*------------------------------------*/

	//* 页面定义

#define MV88E1512_PAGE_COPPER0 0x00 // 铜缆 0页面
#define MV88E1512_PAGE_FIBER1 0x01	// 光纤 1页面
#define MV88E1512_PAGE_MAC2 0x02	// MAC控制 2页面
#define MV88E1512_PAGE_MMD3 0x03	// MMD 3页面

	//! 扩展页寄存器地址 (页面 0 - 铜缆) //t_alert

#define MV88E1512_REG_COPPER_SPEC_STATUS 0x11 // 铜缆特定状态寄存器
#define MV88E1512_REG_IT_ENABLE 0x12		  // 中断使能寄存器
#define MV88E1512_REG_IT_STATUS 0x13		  // 中断状态寄存器
#define MV88E1512_REG_PAGE_ADDR 0x16		  // 页面地址寄存器

	//* MV88E1512_REG_COPPER_SPEC_STATUS

	/**
	 * @brief 铜缆特定状态寄存器1掩码 (bits15-0)
	 * @param mv88e1512_copper_specific_status1_mask_t
	 *        - \b e_copper_status1_speed_mask                  // 速度
	 *        - \b e_copper_status1_duplex_mask                 // 双工模式
	 *        - \b e_copper_status1_page_received_mask          // 页面接收
	 *        - \b e_copper_status1_speed_duplex_resolved_mask  // 速度和双工模式已解析
	 *        - \b e_copper_status1_copper_link_mask            // 铜缆链接(实时)
	 *        - \b e_copper_status1_transmit_pause_enabled_mask // 发送暂停启用
	 *        - \b e_copper_status1_receive_pause_enabled_mask  // 接收暂停启用
	 *        - \b e_copper_status1_mdi_crossover_status_mask   // MDI交叉状态
	 *        - \b e_copper_status1_copper_energy_detect_status_mask // 铜缆能量检测状态
	 *        - \b e_copper_status1_global_link_status_mask     // 全局链接状态
	 *        - \b e_copper_status1_polarity_mask               // 极性(实时)
	 *        - \b e_copper_status1_jabber_mask                 // 干扰(实时)
	 */
	typedef enum
	{
		e_copper_status1_speed_mask = ANOS_BIT14 | ANOS_BIT15,	  // [15:14] 速度
		e_copper_status1_duplex_mask = ANOS_BIT13,				  // [13] 双工模式
		e_copper_status1_page_received_mask = ANOS_BIT12,		  // [12] 页面接收
		e_copper_status1_speed_duplex_resolved_mask = ANOS_BIT11, // [11] 速度和双工模式已解析
		e_copper_status1_copper_link_mask = ANOS_BIT10,			  // [10] 铜缆链接(实时)
		e_copper_status1_transmit_pause_enabled_mask = ANOS_BIT9, // [9] 发送暂停启用
		e_copper_status1_receive_pause_enabled_mask = ANOS_BIT8,  // [8] 接收暂停启用
		// Bit [7] 保留
		e_copper_status1_mdi_crossover_status_mask = ANOS_BIT6, // [6] MDI交叉状态
		// Bit [5] 保留
		e_copper_status1_copper_energy_detect_status_mask = ANOS_BIT4, // [4] 铜缆能量检测状态
		e_copper_status1_global_link_status_mask = ANOS_BIT3,		   // [3] 全局链接状态
		// Bit [2] 保留
		e_copper_status1_polarity_mask = ANOS_BIT1, // [1] 极性(实时)
		e_copper_status1_jabber_mask = ANOS_BIT0	// [0] 干扰(实时)
	} mv88e1512_copper_specific_status1_mask_t;

	/**
	 * @brief 铜缆状态寄存器1中的速度配置 (bits15-14)
	 * @param mv88e1512_copper_status1_speed_cfg_t
	 *        - \b e_copper_status1_speed_10mbps      // 10 Mbps
	 *        - \b e_copper_status1_speed_100mbps     // 100 Mbps
	 *        - \b e_copper_status1_speed_1000mbps    // 1000 Mbps
	 *        - \b e_copper_status1_speed_reserved    // 保留值
	 */
	typedef enum
	{
		e_copper_status1_speed_10mbps = (0x0 << 14),   // [15:14] 10 Mbps
		e_copper_status1_speed_100mbps = (0x1 << 14),  // [15:14] 100 Mbps
		e_copper_status1_speed_1000mbps = (0x2 << 14), // [15:14] 1000 Mbps
		e_copper_status1_speed_reserved = (0x3 << 14)  // [15:14] 保留值
	} mv88e1512_copper_status1_speed_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的双工模式配置 (bit13)
	 * @param mv88e1512_copper_status1_duplex_cfg_t
	 *        - \b e_copper_status1_duplex_half       // 半双工
	 *        - \b e_copper_status1_duplex_full       // 全双工
	 */
	typedef enum
	{
		e_copper_status1_duplex_half = (0x0 << 13), // [13] 半双工
		e_copper_status1_duplex_full = (0x1 << 13)	// [13] 全双工
	} mv88e1512_copper_status1_duplex_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的页面接收状态 (bit12)
	 * @param mv88e1512_copper_status1_page_received_cfg_t
	 *        - \b e_copper_status1_page_not_received  // 页面未接收
	 *        - \b e_copper_status1_page_received      // 页面已接收
	 */
	typedef enum
	{
		e_copper_status1_page_not_received = (0x0 << 12), // [12] 页面未接收
		e_copper_status1_page_received = (0x1 << 12)	  // [12] 页面已接收
	} mv88e1512_copper_status1_page_received_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的解析状态配置 (bit11)
	 * @param mv88e1512_copper_status1_speed_duplex_resolved_cfg_t
	 *        - \b e_copper_status1_speed_duplex_not_resolved  // 未解析
	 *        - \b e_copper_status1_speed_duplex_resolved      // 已解析
	 */
	typedef enum
	{
		e_copper_status1_speed_duplex_not_resolved = (0x0 << 11), // [11] 未解析
		e_copper_status1_speed_duplex_resolved = (0x1 << 11)	  // [11] 已解析
	} mv88e1512_copper_status1_speed_duplex_resolved_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的实时链路状态 (bit10)
	 * @param mv88e1512_copper_status1_copper_link_cfg_t
	 *        - \b e_copper_status1_copper_link_down  // 链路断开
	 *        - \b e_copper_status1_copper_link_up    // 链路连接
	 */
	typedef enum
	{
		e_copper_status1_copper_link_down = (0x0 << 10), // [10] 链路断开
		e_copper_status1_copper_link_up = (0x1 << 10)	 // [10] 链路连接
	} mv88e1512_copper_status1_copper_link_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的发送暂停配置 (bit9)
	 * @param mv88e1512_copper_status1_transmit_pause_cfg_t
	 *        - \b e_copper_status1_transmit_pause_disabled  // 发送暂停禁用
	 *        - \b e_copper_status1_transmit_pause_enabled   // 发送暂停启用
	 */
	typedef enum
	{
		e_copper_status1_transmit_pause_disabled = (0x0 << 9), // [9] 发送暂停禁用
		e_copper_status1_transmit_pause_enabled = (0x1 << 9)   // [9] 发送暂停启用
	} mv88e1512_copper_status1_transmit_pause_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的接收暂停配置 (bit8)
	 * @param mv88e1512_copper_status1_receive_pause_cfg_t
	 *        - \b e_copper_status1_receive_pause_disabled  // 接收暂停禁用
	 *        - \b e_copper_status1_receive_pause_enabled   // 接收暂停启用
	 */
	typedef enum
	{
		e_copper_status1_receive_pause_disabled = (0x0 << 8), // [8] 接收暂停禁用
		e_copper_status1_receive_pause_enabled = (0x1 << 8)	  // [8] 接收暂停启用
	} mv88e1512_copper_status1_receive_pause_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的MDI交叉状态配置 (bit6)
	 * @param mv88e1512_copper_status1_mdi_crossover_cfg_t
	 *        - \b e_copper_status1_mdi   // MDI模式
	 *        - \b e_copper_status1_mdix  // MDIX模式
	 */
	typedef enum
	{
		e_copper_status1_mdi = (0x0 << 6), // [6] MDI模式
		e_copper_status1_mdix = (0x1 << 6) // [6] MDIX模式
	} mv88e1512_copper_status1_mdi_crossover_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的能量检测状态 (bit4)
	 * @param mv88e1512_copper_status1_energy_detect_cfg_t
	 *        - \b e_copper_status1_energy_active  // 活跃状态
	 *        - \b e_copper_status1_energy_sleep   // 休眠状态
	 */
	typedef enum
	{
		e_copper_status1_energy_active = (0x0 << 4), // [4] 活跃状态
		e_copper_status1_energy_sleep = (0x1 << 4)	 // [4] 休眠状态
	} mv88e1512_copper_status1_energy_detect_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的全局链路状态 (bit3)
	 * @param mv88e1512_copper_status1_global_link_cfg_t
	 *        - \b e_copper_status1_global_link_down  // 全局链路断开
	 *        - \b e_copper_status1_global_link_up    // 全局链路连接
	 */
	typedef enum
	{
		e_copper_status1_global_link_down = (0x0 << 3), // [3] 全局链路断开
		e_copper_status1_global_link_up = (0x1 << 3)	// [3] 全局链路连接
	} mv88e1512_copper_status1_global_link_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的极性状态 (bit1)
	 * @param mv88e1512_copper_status1_polarity_cfg_t
	 *        - \b e_copper_status1_polarity_normal   // 正常极性
	 *        - \b e_copper_status1_polarity_reversed // 反转极性
	 */
	typedef enum
	{
		e_copper_status1_polarity_normal = (0x0 << 1),	// [1] 正常极性
		e_copper_status1_polarity_reversed = (0x1 << 1) // [1] 反转极性
	} mv88e1512_copper_status1_polarity_cfg_t;

	/**
	 * @brief 铜缆状态寄存器1中的干扰检测状态 (bit0)
	 * @param mv88e1512_copper_status1_jabber_cfg_t
	 *        - \b e_copper_status1_jabber_no        // 无干扰
	 *        - \b e_copper_status1_jabber_detected  // 检测到干扰
	 */
	typedef enum
	{
		e_copper_status1_jabber_no = (0x0 << 0),	  // [0] 无干扰
		e_copper_status1_jabber_detected = (0x1 << 0) // [0] 检测到干扰
	} mv88e1512_copper_status1_jabber_cfg_t;

	//* MV88E1512_REG_IT_ENABLE

	/**
	 * @brief 铜缆特定中断使能寄存器掩码 (bits15-0)
	 * @param mv88e1512_it_enable_mask_t
	 *        - \b e_it_enable_auto_neg_error_mask       // 自协商错误中断使能
	 *        - \b e_it_enable_speed_changed_mask        // 速度改变中断使能
	 *        - \b e_it_enable_duplex_changed_mask       // 双工改变中断使能
	 *        - \b e_it_enable_page_received_mask        // 页面接收中断使能
	 *        - \b e_it_enable_auto_neg_completed_mask   // 自协商完成中断使能
	 *        - \b e_it_enable_link_status_changed_mask  // 链接状态改变中断使能
	 *        - \b e_it_enable_symbol_error_mask         // 符号错误中断使能
	 *        - \b e_it_enable_false_carrier_mask        // 虚假载波中断使能
	 *        - \b e_it_enable_mdi_crossover_changed_mask // MDI交叉改变中断使能
	 *        - \b e_it_enable_copper_energy_detect_mask // 铜缆能量检测中断使能
	 *        - \b e_it_enable_flp_exchange_complete_mask // FLP交换完成但无链接中断使能
	 *        - \b e_it_enable_polarity_changed_mask     // 极性改变中断使能
	 *        - \b e_it_enable_jabber_mask               // 干扰中断使能
	 */
	typedef enum
	{
		e_it_enable_auto_neg_error_mask = ANOS_BIT15,	   // [15] 自协商错误中断使能
		e_it_enable_speed_changed_mask = ANOS_BIT14,	   // [14] 速度改变中断使能
		e_it_enable_duplex_changed_mask = ANOS_BIT13,	   // [13] 双工改变中断使能
		e_it_enable_page_received_mask = ANOS_BIT12,	   // [12] 页面接收中断使能
		e_it_enable_auto_neg_completed_mask = ANOS_BIT11,  // [11] 自协商完成中断使能
		e_it_enable_link_status_changed_mask = ANOS_BIT10, // [10] 链接状态改变中断使能
		e_it_enable_symbol_error_mask = ANOS_BIT9,		   // [9] 符号错误中断使能
		e_it_enable_false_carrier_mask = ANOS_BIT8,		   // [8] 虚假载波中断使能
		// Bit [7] 保留
		e_it_enable_mdi_crossover_changed_mask = ANOS_BIT6, // [6] MDI交叉改变中断使能
		// Bit [5] 保留
		e_it_enable_copper_energy_detect_mask = ANOS_BIT4,	// [4] 铜缆能量检测中断使能
		e_it_enable_flp_exchange_complete_mask = ANOS_BIT3, // [3] FLP交换完成但无链接中断使能
		// Bit [2] 保留
		e_it_enable_polarity_changed_mask = ANOS_BIT1, // [1] 极性改变中断使能
		e_it_enable_jabber_mask = ANOS_BIT0			   // [0] 干扰中断使能
	} mv88e1512_it_enable_mask_t;

	/**
	 * @brief 自协商错误中断使能配置 (bit15)
	 * @param mv88e1512_it_enable_auto_neg_error_cfg_t
	 *        - \b e_it_enable_auto_neg_error_disable // 中断禁用
	 *        - \b e_it_enable_auto_neg_error_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_auto_neg_error_disable = (0x0 << 15), // [15] 中断禁用
		e_it_enable_auto_neg_error_enable = (0x1 << 15)	  // [15] 中断使能
	} mv88e1512_it_enable_auto_neg_error_cfg_t;

	/**
	 * @brief 速度改变中断使能配置 (bit14)
	 * @param mv88e1512_it_enable_speed_changed_cfg_t
	 *        - \b e_it_enable_speed_changed_disable // 中断禁用
	 *        - \b e_it_enable_speed_changed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_speed_changed_disable = (0x0 << 14), // [14] 中断禁用
		e_it_enable_speed_changed_enable = (0x1 << 14)	 // [14] 中断使能
	} mv88e1512_it_enable_speed_changed_cfg_t;

	/**
	 * @brief 双工改变中断使能配置 (bit13)
	 * @param mv88e1512_it_enable_duplex_changed_cfg_t
	 *        - \b e_it_enable_duplex_changed_disable // 中断禁用
	 *        - \b e_it_enable_duplex_changed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_duplex_changed_disable = (0x0 << 13), // [13] 中断禁用
		e_it_enable_duplex_changed_enable = (0x1 << 13)	  // [13] 中断使能
	} mv88e1512_it_enable_duplex_changed_cfg_t;

	/**
	 * @brief 页面接收中断使能配置 (bit12)
	 * @param mv88e1512_it_enable_page_received_cfg_t
	 *        - \b e_it_enable_page_received_disable // 中断禁用
	 *        - \b e_it_enable_page_received_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_page_received_disable = (0x0 << 12), // [12] 中断禁用
		e_it_enable_page_received_enable = (0x1 << 12)	 // [12] 中断使能
	} mv88e1512_it_enable_page_received_cfg_t;

	/**
	 * @brief 自协商完成中断使能配置 (bit11)
	 * @param mv88e1512_it_enable_auto_neg_completed_cfg_t
	 *        - \b e_it_enable_auto_neg_completed_disable // 中断禁用
	 *        - \b e_it_enable_auto_neg_completed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_auto_neg_completed_disable = (0x0 << 11), // [11] 中断禁用
		e_it_enable_auto_neg_completed_enable = (0x1 << 11)	  // [11] 中断使能
	} mv88e1512_it_enable_auto_neg_completed_cfg_t;

	/**
	 * @brief 链接状态改变中断使能配置 (bit10)
	 * @param mv88e1512_it_enable_link_status_changed_cfg_t
	 *        - \b e_it_enable_link_status_changed_disable // 中断禁用
	 *        - \b e_it_enable_link_status_changed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_link_status_changed_disable = (0x0 << 10), // [10] 中断禁用
		e_it_enable_link_status_changed_enable = (0x1 << 10)   // [10] 中断使能
	} mv88e1512_it_enable_link_status_changed_cfg_t;

	/**
	 * @brief 符号错误中断使能配置 (bit9)
	 * @param mv88e1512_it_enable_symbol_error_cfg_t
	 *        - \b e_it_enable_symbol_error_disable // 中断禁用
	 *        - \b e_it_enable_symbol_error_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_symbol_error_disable = (0x0 << 9), // [9] 中断禁用
		e_it_enable_symbol_error_enable = (0x1 << 9)   // [9] 中断使能
	} mv88e1512_it_enable_symbol_error_cfg_t;

	/**
	 * @brief 虚假载波中断使能配置 (bit8)
	 * @param mv88e1512_it_enable_false_carrier_cfg_t
	 *        - \b e_it_enable_false_carrier_disable // 中断禁用
	 *        - \b e_it_enable_false_carrier_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_false_carrier_disable = (0x0 << 8), // [8] 中断禁用
		e_it_enable_false_carrier_enable = (0x1 << 8)	// [8] 中断使能
	} mv88e1512_it_enable_false_carrier_cfg_t;

	/**
	 * @brief MDI交叉改变中断使能配置 (bit6)
	 * @param mv88e1512_it_enable_mdi_crossover_changed_cfg_t
	 *        - \b e_it_enable_mdi_crossover_changed_disable // 中断禁用
	 *        - \b e_it_enable_mdi_crossover_changed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_mdi_crossover_changed_disable = (0x0 << 6), // [6] 中断禁用
		e_it_enable_mdi_crossover_changed_enable = (0x1 << 6)	// [6] 中断使能
	} mv88e1512_it_enable_mdi_crossover_changed_cfg_t;

	/**
	 * @brief 铜缆能量检测中断使能配置 (bit4)
	 * @param mv88e1512_it_enable_copper_energy_detect_cfg_t
	 *        - \b e_it_enable_copper_energy_detect_disable // 中断禁用
	 *        - \b e_it_enable_copper_energy_detect_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_copper_energy_detect_disable = (0x0 << 4), // [4] 中断禁用
		e_it_enable_copper_energy_detect_enable = (0x1 << 4)   // [4] 中断使能
	} mv88e1512_it_enable_copper_energy_detect_cfg_t;

	/**
	 * @brief FLP交换完成但无链接中断使能配置 (bit3)
	 * @param mv88e1512_it_enable_flp_exchange_complete_cfg_t
	 *        - \b e_it_enable_flp_exchange_complete_disable // 中断禁用
	 *        - \b e_it_enable_flp_exchange_complete_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_flp_exchange_complete_disable = (0x0 << 3), // [3] 中断禁用
		e_it_enable_flp_exchange_complete_enable = (0x1 << 3)	// [3] 中断使能
	} mv88e1512_it_enable_flp_exchange_complete_cfg_t;

	/**
	 * @brief 极性改变中断使能配置 (bit1)
	 * @param mv88e1512_it_enable_polarity_changed_cfg_t
	 *        - \b e_it_enable_polarity_changed_disable // 中断禁用
	 *        - \b e_it_enable_polarity_changed_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_polarity_changed_disable = (0x0 << 1), // [1] 中断禁用
		e_it_enable_polarity_changed_enable = (0x1 << 1)   // [1] 中断使能
	} mv88e1512_it_enable_polarity_changed_cfg_t;

	/**
	 * @brief 干扰中断使能配置 (bit0)
	 * @param mv88e1512_it_enable_jabber_cfg_t
	 *        - \b e_it_enable_jabber_disable // 中断禁用
	 *        - \b e_it_enable_jabber_enable  // 中断使能
	 */
	typedef enum
	{
		e_it_enable_jabber_disable = (0x0 << 0), // [0] 中断禁用
		e_it_enable_jabber_enable = (0x1 << 0)	 // [0] 中断使能
	} mv88e1512_it_enable_jabber_cfg_t;

	//* MV88E1512_REG_IT_STATUS

	/**
	 * @brief 铜缆中断状态寄存器掩码 (bits15-0)
	 * @param mv88e1512_it_status_mask_t
	 *        - \b e_it_status_auto_neg_error_mask        // 铜缆自协商错误
	 *        - \b e_it_status_speed_changed_mask         // 铜缆速度改变
	 *        - \b e_it_status_duplex_changed_mask        // 铜缆双工改变
	 *        - \b e_it_status_page_received_mask         // 铜缆页面接收
	 *        - \b e_it_status_auto_neg_completed_mask    // 铜缆自协商完成
	 *        - \b e_it_status_link_status_changed_mask   // 铜缆链接状态改变
	 *        - \b e_it_status_symbol_error_mask          // 铜缆符号错误
	 *        - \b e_it_status_false_carrier_mask         // 铜缆虚假载波
	 *        - \b e_it_status_mdi_crossover_changed_mask // MDI交叉改变
	 *        - \b e_it_status_copper_energy_detect_changed_mask // 铜缆能量检测改变
	 *        - \b e_it_status_flp_exchange_complete_mask // FLP交换完成但无链接
	 *        - \b e_it_status_polarity_changed_mask      // 极性改变
	 *        - \b e_it_status_jabber_mask                // 干扰
	 */
	typedef enum
	{
		e_it_status_auto_neg_error_mask = ANOS_BIT15,	   // [15] 铜缆自协商错误
		e_it_status_speed_changed_mask = ANOS_BIT14,	   // [14] 铜缆速度改变
		e_it_status_duplex_changed_mask = ANOS_BIT13,	   // [13] 铜缆双工改变
		e_it_status_page_received_mask = ANOS_BIT12,	   // [12] 铜缆页面接收
		e_it_status_auto_neg_completed_mask = ANOS_BIT11,  // [11] 铜缆自协商完成
		e_it_status_link_status_changed_mask = ANOS_BIT10, // [10] 铜缆链接状态改变
		e_it_status_symbol_error_mask = ANOS_BIT9,		   // [9] 铜缆符号错误
		e_it_status_false_carrier_mask = ANOS_BIT8,		   // [8] 铜缆虚假载波
		// Bit [7] 保留
		e_it_status_mdi_crossover_changed_mask = ANOS_BIT6, // [6] MDI交叉改变
		// Bit [5] 保留
		e_it_status_copper_energy_detect_changed_mask = ANOS_BIT4, // [4] 铜缆能量检测改变
		e_it_status_flp_exchange_complete_mask = ANOS_BIT3,		   // [3] FLP交换完成但无链接
		// Bit [2] 保留
		e_it_status_polarity_changed_mask = ANOS_BIT1, // [1] 极性改变
		e_it_status_jabber_mask = ANOS_BIT0			   // [0] 干扰
	} mv88e1512_it_status_mask_t;

	/**
	 * @brief 铜缆自协商错误状态配置 (bit15)
	 * @param mv88e1512_it_status_auto_neg_error_cfg_t
	 *        - \b e_it_auto_neg_no_error  // 无自协商错误
	 *        - \b e_it_auto_neg_error     // 自协商错误
	 */
	typedef enum
	{
		e_it_auto_neg_no_error = (0x0 << 15), // [15] 无自协商错误
		e_it_auto_neg_error = (0x1 << 15)	  // [15] 自协商错误
	} mv88e1512_it_status_auto_neg_error_cfg_t;

	/**
	 * @brief 铜缆速度改变状态配置 (bit14)
	 * @param mv88e1512_it_status_speed_changed_cfg_t
	 *        - \b e_it_speed_not_changed  // 速度未改变
	 *        - \b e_it_speed_changed      // 速度已改变
	 */
	typedef enum
	{
		e_it_speed_not_changed = (0x0 << 14), // [14] 速度未改变
		e_it_speed_changed = (0x1 << 14)	  // [14] 速度已改变
	} mv88e1512_it_status_speed_changed_cfg_t;

	/**
	 * @brief 铜缆双工改变状态配置 (bit13)
	 * @param mv88e1512_it_status_duplex_changed_cfg_t
	 *        - \b e_it_duplex_not_changed  // 双工未改变
	 *        - \b e_it_duplex_changed      // 双工已改变
	 */
	typedef enum
	{
		e_it_duplex_not_changed = (0x0 << 13), // [13] 双工未改变
		e_it_duplex_changed = (0x1 << 13)	   // [13] 双工已改变
	} mv88e1512_it_status_duplex_changed_cfg_t;

	/**
	 * @brief 铜缆页面接收状态配置 (bit12)
	 * @param mv88e1512_it_status_page_received_cfg_t
	 *        - \b e_it_page_not_received  // 页面未接收
	 *        - \b e_it_page_received      // 页面已接收
	 */
	typedef enum
	{
		e_it_page_not_received = (0x0 << 12), // [12] 页面未接收
		e_it_page_received = (0x1 << 12)	  // [12] 页面已接收
	} mv88e1512_it_status_page_received_cfg_t;

	/**
	 * @brief 铜缆自协商完成状态配置 (bit11)
	 * @param mv88e1512_it_status_auto_neg_completed_cfg_t
	 *        - \b e_it_auto_neg_not_completed  // 自协商未完成
	 *        - \b e_it_auto_neg_completed      // 自协商已完成
	 */
	typedef enum
	{
		e_it_auto_neg_not_completed = (0x0 << 11), // [11] 自协商未完成
		e_it_auto_neg_completed = (0x1 << 11)	   // [11] 自协商已完成
	} mv88e1512_it_status_auto_neg_completed_cfg_t;

	/**
	 * @brief 铜缆链接状态改变配置 (bit10)
	 * @param mv88e1512_it_status_link_status_changed_cfg_t
	 *        - \b e_it_link_status_not_changed  // 链接状态未改变
	 *        - \b e_it_link_status_changed      // 链接状态已改变
	 */
	typedef enum
	{
		e_it_link_status_not_changed = (0x0 << 10), // [10] 链接状态未改变
		e_it_link_status_changed = (0x1 << 10)		// [10] 链接状态已改变
	} mv88e1512_it_status_link_status_changed_cfg_t;

	/**
	 * @brief 铜缆符号错误状态配置 (bit9)
	 * @param mv88e1512_it_status_symbol_error_cfg_t
	 *        - \b e_it_symbol_no_error  // 无符号错误
	 *        - \b e_it_symbol_error     // 符号错误
	 */
	typedef enum
	{
		e_it_symbol_no_error = (0x0 << 9), // [9] 无符号错误
		e_it_symbol_error = (0x1 << 9)	   // [9] 符号错误
	} mv88e1512_it_status_symbol_error_cfg_t;

	/**
	 * @brief 铜缆虚假载波状态配置 (bit8)
	 * @param mv88e1512_it_status_false_carrier_cfg_t
	 *        - \b e_it_no_false_carrier  // 无虚假载波
	 *        - \b e_it_false_carrier     // 虚假载波
	 */
	typedef enum
	{
		e_it_no_false_carrier = (0x0 << 8), // [8] 无虚假载波
		e_it_false_carrier = (0x1 << 8)		// [8] 虚假载波
	} mv88e1512_it_status_false_carrier_cfg_t;

	/**
	 * @brief MDI交叉改变状态配置 (bit6)
	 * @param mv88e1512_it_status_mdi_crossover_changed_cfg_t
	 *        - \b e_it_mdi_crossover_not_changed  // MDI交叉未改变
	 *        - \b e_it_mdi_crossover_changed      // MDI交叉已改变
	 */
	typedef enum
	{
		e_it_mdi_crossover_not_changed = (0x0 << 6), // [6] MDI交叉未改变
		e_it_mdi_crossover_changed = (0x1 << 6)		 // [6] MDI交叉已改变
	} mv88e1512_it_status_mdi_crossover_changed_cfg_t;

	/**
	 * @brief 铜缆能量检测改变状态配置 (bit4)
	 * @param mv88e1512_it_status_copper_energy_detect_changed_cfg_t
	 *        - \b e_it_energy_detect_not_changed  // 能量检测状态未改变
	 *        - \b e_it_energy_detect_changed      // 能量检测状态已改变
	 */
	typedef enum
	{
		e_it_energy_detect_not_changed = (0x0 << 4), // [4] 能量检测状态未改变
		e_it_energy_detect_changed = (0x1 << 4)		 // [4] 能量检测状态已改变
	} mv88e1512_it_status_copper_energy_detect_changed_cfg_t;

	/**
	 * @brief FLP交换完成但无链接状态配置 (bit3)
	 * @param mv88e1512_it_status_flp_exchange_complete_cfg_t
	 *        - \b e_it_flp_no_event   // 无事件检测到
	 *        - \b e_it_flp_completed  // FLP交换完成但链接未建立
	 */
	typedef enum
	{
		e_it_flp_no_event = (0x0 << 3), // [3] 无事件检测到
		e_it_flp_completed = (0x1 << 3) // [3] FLP交换完成但链接未建立
	} mv88e1512_it_status_flp_exchange_complete_cfg_t;

	/**
	 * @brief 极性改变状态配置 (bit1)
	 * @param mv88e1512_it_status_polarity_changed_cfg_t
	 *        - \b e_it_polarity_not_changed  // 极性未改变
	 *        - \b e_it_polarity_changed      // 极性已改变
	 */
	typedef enum
	{
		e_it_polarity_not_changed = (0x0 << 1), // [1] 极性未改变
		e_it_polarity_changed = (0x1 << 1)		// [1] 极性已改变
	} mv88e1512_it_status_polarity_changed_cfg_t;

	/**
	 * @brief 干扰状态配置 (bit0)
	 * @param mv88e1512_it_status_jabber_cfg_t
	 *        - \b e_it_jabber_none      // 无干扰
	 *        - \b e_it_jabber_detected  // 检测到干扰
	 */
	typedef enum
	{
		e_it_jabber_none = (0x0 << 0),	  // [0] 无干扰
		e_it_jabber_detected = (0x1 << 0) // [0] 检测到干扰
	} mv88e1512_it_status_jabber_cfg_t;

	//! 扩展页寄存器地址 (页面 1 - 光纤) //t_alert
	// 一般不使用此配置

	//! 扩展页寄存器地址 (页面 2 - MAC) //t_alert

#define MV88E1512_REG_RGMII_TIMING_CTRL 0x15

	//* MV88E1512_REG_RGMII_TIMING_CTRL

	/**
	 * @brief RGMII时序及铜缆控制掩码 (bits15-0)
	 * @param mv88e1512_rgmii_timing_ctrl_mask_t
	 *        - \b e_copper_loopback_mask        // 铜缆环回使能
	 *        - \b e_mac_speed_lsb_mask          // MAC速度LSB(位13)
	 *        - \b e_mac_speed_msb_mask          // MAC速度MSB(位6)
	 *        - \b e_rgmii_rx_timing_mask        // 接收时钟同步模式
	 *        - \b e_rgmii_tx_timing_mask        // 发送时钟延迟使能
	 *        - \b e_block_carrier_ext_mask      // 载波扩展功能开关
	 *        - \b e_reserved_high_mask          // 高位保留
	 *        - \b e_reserved_mid_mask           // 中间保留
	 *        - \b e_reserved_low_mask           // 低位保留
	 */
	typedef enum
	{
		// [14] 铜缆环回控制
		e_copper_loopback_mask = ANOS_BIT14,  // 铜缆环回使能
											  // [13:6] MAC接口速度控制 (LSB:13, MSB:6)
		e_mac_speed_lsb_mask = ANOS_BIT13,	  // MAC速度LSB(位13)
		e_mac_speed_msb_mask = ANOS_BIT6,	  // MAC速度MSB(位6)
											  // [5] RGMII接收时序控制
		e_rgmii_rx_timing_mask = ANOS_BIT5,	  // 接收时钟同步模式
											  // [4] RGMII发送时序控制
		e_rgmii_tx_timing_mask = ANOS_BIT4,	  // 发送时钟延迟使能
											  // [3] 载波扩展块控制
		e_block_carrier_ext_mask = ANOS_BIT3, // 载波扩展功能开关
											  // 保留位
											  // [15], [12:7], [2:0] 保留区域(需置0或保留原值)
		e_reserved_high_mask = ANOS_BIT15,	  // 高位保留
		e_reserved_mid_mask = ANOS_BIT7 | ANOS_BIT8 | ANOS_BIT9 |
							  ANOS_BIT10 | ANOS_BIT11 | ANOS_BIT12, // 中间保留
		e_reserved_low_mask = ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2		// 低位保留
	} mv88e1512_rgmii_timing_ctrl_mask_t;

	/**
	 * @brief 铜缆环回控制配置 (bit14)
	 * @param mv88e1512_rgmii_copper_loopback_cfg_t
	 *        - \b e_copper_loopback_disable  // 正常操作
	 *        - \b e_copper_loopback_enable   // 启用MDI到MDI的环回
	 */
	typedef enum
	{
		e_copper_loopback_disable = (0x0 << 14), // [14] 正常操作
		e_copper_loopback_enable = (0x1 << 14)	 // [14] 启用MDI到MDI的环回
	} mv88e1512_rgmii_copper_loopback_cfg_t;

	/**
	 * @brief 默认MAC接口速度配置 (bits13,6)
	 * @note 修改此字段需配合寄存器0强制速度设置,并随后执行软件复位以生效
	 * @param mv88e1512_rgmii_mac_speed_cfg_t
	 *        - \b e_mac_speed_10mbps   // 10 Mbps
	 *        - \b e_mac_speed_100mbps  // 100 Mbps
	 *        - \b e_mac_speed_1000mbps // 1000 Mbps
	 */
	typedef enum
	{
		e_mac_speed_10mbps = (0x0 << 13) | (0x0 << 6),	// [13,6] 10 Mbps (00)
		e_mac_speed_100mbps = (0x1 << 13) | (0x0 << 6), // [13,6] 100 Mbps (01)
		e_mac_speed_1000mbps = (0x0 << 13) | (0x1 << 6) // [13,6] 1000 Mbps (10)
	} mv88e1512_rgmii_mac_speed_cfg_t;

	/**
	 * @brief RGMII接收时序控制配置 (bit5)
	 * @note 修改此字段需执行软件复位以生效
	 * @param mv88e1512_rgmii_rx_timing_cfg_t
	 *        - \b e_rgmii_rx_timing_data_transition  // 数据转换时接收时钟转换
	 *        - \b e_rgmii_rx_timing_data_stable      // 数据稳定时接收时钟转换
	 */
	typedef enum
	{
		e_rgmii_rx_timing_data_transition = (0x0 << 5), // [5] 数据转换时接收时钟转换
		e_rgmii_rx_timing_data_stable = (0x1 << 5)		// [5] 数据稳定时接收时钟转换
	} mv88e1512_rgmii_rx_timing_cfg_t;

	/**
	 * @brief RGMII发送时序控制配置 (bit4)
	 * @note 修改此字段需执行软件复位以生效
	 * @param mv88e1512_rgmii_tx_timing_cfg_t
	 *        - \b e_rgmii_tx_timing_no_delay  // 发送时钟无内部延迟
	 *        - \b e_rgmii_tx_timing_delay     // 发送时钟内部延迟
	 */
	typedef enum
	{
		e_rgmii_tx_timing_no_delay = (0x0 << 4), // [4] 发送时钟无内部延迟
		e_rgmii_tx_timing_delay = (0x1 << 4)	 // [4] 发送时钟内部延迟
	} mv88e1512_rgmii_tx_timing_cfg_t;

	/**
	 * @brief 载波扩展块控制配置 (bit3)
	 * @param mv88e1512_rgmii_block_carrier_ext_cfg_t
	 *        - \b e_block_carrier_ext_disable  // 禁用载波扩展
	 *        - \b e_block_carrier_ext_enable   // 启用载波扩展
	 */
	typedef enum
	{
		e_block_carrier_ext_disable = (0x0 << 3), // [3] 禁用载波扩展
		e_block_carrier_ext_enable = (0x1 << 3)	  // [3] 启用载波扩展
	} mv88e1512_rgmii_block_carrier_ext_cfg_t;

	//! 扩展页寄存器地址 (页面 3 - MMD3) //t_alert

#define MV88E1512_REG_LED_FUNC_CTRL 0x16 // LED Function Control Register (0x16)
#define MV88E1512_REG_LED_POLARITY 0x17	 // LED Polarity Control (0x17)
#define MV88E1512_REG_LED_TIM_CTRL 0x18	 // LED Timer Control (0x18)

	//* LED 功能控制寄存器 掩码
	typedef enum
	{
		// R [15:12]

		// LED[2:0] 功能选择 (每LED占4 bits)
		e_led_func_led2_mask = ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10 | ANOS_BIT11, // [11:8] LED2 功能
		e_led_func_led1_mask = ANOS_BIT4 | ANOS_BIT5 | ANOS_BIT6 | ANOS_BIT7,	// [7:4] LED1 功能
		e_led_func_led0_mask = ANOS_BIT0 | ANOS_BIT1 | ANOS_BIT2 | ANOS_BIT3,	// [3:0] LED0 功能
	} mv88e1512_led_func_ctrl_mask_t;

	//* MV88E1512_REG_LED_FUNC_CTRL

	/**
	 * @brief LED0功能控制配置 (bits3-0)
	 * @param mv88e1512_led0_func_ctrl_cfg_t
	 *        - \b e_mv88e1512_led0_fun_mode0  // LED亮表示连接,灭表示无连接
	 *        - \b e_mv88e1512_led0_fun_mode1  // LED亮表示连接,闪烁表示活动,灭表示无连接
	 *        - \b e_mv88e1512_led0_fun_mode2  // 速度指示模式
	 *        - \b e_mv88e1512_led0_fun_mode3  // LED亮表示活动,灭表示无活动
	 *        - \b e_mv88e1512_led0_fun_mode4  // LED闪烁表示活动,灭表示无活动
	 *        - \b e_mv88e1512_led0_fun_mode5  // LED亮表示数据发送,灭表示无发送
	 *        - \b e_mv88e1512_led0_fun_mode6  // LED在铜缆连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led0_fun_mode7  // LED仅在1000Mbps连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led0_fun_mode8  // 强制关闭LED
	 *        - \b e_mv88e1512_led0_fun_mode9  // 强制开启LED
	 *        - \b e_mv88e1512_led0_fun_modea  // 强制高阻态(Hi-Z)
	 *        - \b e_mv88e1512_led0_fun_modeb  // 强制持续闪烁
	 *        - \b e_mv88e1512_led0_fun_modec  // 模式1(双LED协同工作)
	 *        - \b e_mv88e1512_led0_fun_moded  // 模式2(双LED速率指示)
	 *        - \b e_mv88e1512_led0_fun_modee  // 模式3(交替显示链路和活动状态)
	 *        - \b e_mv88e1512_led0_fun_modef  // 模式4(厂商自定义模式)
	 */
	typedef enum
	{

		e_mv88e1512_led0_fun_mode0 = (0x0 << 0), // 0000: LED亮表示连接,灭表示无连接
		e_mv88e1512_led0_fun_mode1 = (0x1 << 0), // 0001: LED亮表示连接,闪烁表示活动,灭表示无连接
		e_mv88e1512_led0_fun_mode2 = (0x2 << 0), // 0010: 速度指示模式:
												 //       - 1000Mbps: 3次闪烁/周期
												 //       - 100Mbps:  2次闪烁/周期
												 //       - 10Mbps:   1次闪烁/周期
												 //       - 无连接:   无闪烁
		e_mv88e1512_led0_fun_mode3 = (0x3 << 0), // 0011: LED亮表示活动,灭表示无活动
		e_mv88e1512_led0_fun_mode4 = (0x4 << 0), // 0100: LED闪烁表示活动,灭表示无活动
		e_mv88e1512_led0_fun_mode5 = (0x5 << 0), // 0101: LED亮表示数据发送,灭表示无发送
		e_mv88e1512_led0_fun_mode6 = (0x6 << 0), // 0110: LED在铜缆连接时亮,其他情况灭
		e_mv88e1512_led0_fun_mode7 = (0x7 << 0), // 0111: LED仅在1000Mbps连接时亮,其他情况灭
		e_mv88e1512_led0_fun_mode8 = (0x8 << 0), // 1000: 强制关闭LED
		e_mv88e1512_led0_fun_mode9 = (0x9 << 0), // 1001: 强制开启LED
		e_mv88e1512_led0_fun_modea = (0xa << 0), // 1010: 强制高阻态(Hi-Z)
		e_mv88e1512_led0_fun_modeb = (0xb << 0), // 1011: 强制持续闪烁
		e_mv88e1512_led0_fun_modec = (0xc << 0), // 1100: 模式1(双LED协同工作,需参考手册第82页)
		e_mv88e1512_led0_fun_moded = (0xd << 0), // 1101: 模式2(双LED速率指示,需外接双色LED)
		e_mv88e1512_led0_fun_modee = (0xe << 0), // 1110: 模式3(交替显示链路和活动状态)
		e_mv88e1512_led0_fun_modef = (0xf << 0)	 // 1111: 模式4(厂商自定义模式)

	} mv88e1512_led0_func_ctrl_cfg_t;

	//* MV88E1512_REG_LED_POLARITY

	/**
	 * @brief LED1功能控制配置 (bits7-4)
	 * @note 特殊条件:当 P3_R16_B[3:2] 位设为 2'b11 时,P3_R16_B[7:4] 位的配置将失效
	 * @param mv88e1512_led1_func_ctrl_cfg_t
	 *        - \b e_mv88e1512_led1_fun_mode0  // LED亮表示接收数据,灭表示无接收
	 *        - \b e_mv88e1512_led1_fun_mode1  // LED亮表示连接,闪烁表示活动,灭表示无连接
	 *        - \b e_mv88e1512_led1_fun_mode2  // LED亮表示连接,闪烁表示接收活动,灭表示无连接
	 *        - \b e_mv88e1512_led1_fun_mode3  // LED亮表示活动,灭表示无活动
	 *        - \b e_mv88e1512_led1_fun_mode4  // LED闪烁表示活动,灭表示无活动
	 *        - \b e_mv88e1512_led1_fun_mode5  // LED在100Mbps/光纤连接时亮
	 *        - \b e_mv88e1512_led1_fun_mode6  // LED在100/1000Mbps连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led1_fun_mode7  // LED仅在100Mbps连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led1_fun_mode8  // 强制关闭LED
	 *        - \b e_mv88e1512_led1_fun_mode9  // 强制开启LED
	 *        - \b e_mv88e1512_led1_fun_modea  // 强制高阻态(Hi-Z)
	 *        - \b e_mv88e1512_led1_fun_modeb  // 强制持续闪烁
	 */
	typedef enum
	{
		// l1 特殊条件:当 P3_R16_B[3:2] 位设为 2'b11 时,P3_R16_B[7:4] 位的配置将失效
		e_mv88e1512_led1_fun_mode0 = (0x0 << 4), // 0000: LED亮表示接收数据,灭表示无接收
		e_mv88e1512_led1_fun_mode1 = (0x1 << 4), // 0001: LED亮表示连接,闪烁表示活动,灭表示无连接
		e_mv88e1512_led1_fun_mode2 = (0x2 << 4), // 0010: LED亮表示连接,闪烁表示接收活动,灭表示无连接
		e_mv88e1512_led1_fun_mode3 = (0x3 << 4), // 0011: LED亮表示活动,灭表示无活动
		e_mv88e1512_led1_fun_mode4 = (0x4 << 4), // 0100: LED闪烁表示活动,灭表示无活动
		e_mv88e1512_led1_fun_mode5 = (0x5 << 4), // 0101: LED在100Mbps/光纤连接时亮
		e_mv88e1512_led1_fun_mode6 = (0x6 << 4), // 0110: LED在100/1000Mbps连接时亮,其他情况灭
		e_mv88e1512_led1_fun_mode7 = (0x7 << 4), // 0111: LED仅在100Mbps连接时亮,其他情况灭
		e_mv88e1512_led1_fun_mode8 = (0x8 << 4), // 1000: 强制关闭LED
		e_mv88e1512_led1_fun_mode9 = (0x9 << 4), // 1001: 强制开启LED
		e_mv88e1512_led1_fun_modea = (0xa << 4), // 1010: 强制高阻态(Hi-Z)
		e_mv88e1512_led1_fun_modeb = (0xb << 4)	 // 1011: 强制持续闪烁
												 // c ~ f 保留值(请勿使用)
	} mv88e1512_led1_func_ctrl_cfg_t;

	//* MV88E1512_REG_LED_TIM_CTRL

	/**
	 * @brief LED2功能控制配置 (bits11-8)
	 * @param mv88e1512_led2_func_ctrl_cfg_t
	 *        - \b e_mv88e1512_led2_fun_mode0  // LED亮表示连接,灭表示无连接
	 *        - \b e_mv88e1512_led2_fun_mode1  // LED亮表示连接,闪烁表示数据活动,灭表示无连接
	 *        - \b e_mv88e1512_led2_fun_mode2  // LED亮表示全双工,闪烁表示冲突检测,灭表示半双工
	 *        - \b e_mv88e1512_led2_fun_mode3  // LED亮表示数据活动,灭表示无活动
	 *        - \b e_mv88e1512_led2_fun_mode4  // LED闪烁表示数据活动,灭表示无活动
	 *        - \b e_mv88e1512_led2_fun_mode5  // LED亮表示数据发送中,灭表示无发送
	 *        - \b e_mv88e1512_led2_fun_mode6  // LED在10/1000Mbps连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led2_fun_mode7  // LED仅在10Mbps连接时亮,其他情况灭
	 *        - \b e_mv88e1512_led2_fun_mode8  // 强制关闭LED
	 *        - \b e_mv88e1512_led2_fun_mode9  // 强制开启LED
	 *        - \b e_mv88e1512_led2_fun_modea  // 强制高阻态(Hi-Z)
	 *        - \b e_mv88e1512_led2_fun_modeb  // 强制持续闪烁
	 */
	typedef enum
	{
		e_mv88e1512_led2_fun_mode0 = (0x0 << 8), // 0000: LED亮表示连接,灭表示无连接
		e_mv88e1512_led2_fun_mode1 = (0x1 << 8), // 0001: LED亮表示连接,闪烁表示数据活动,灭表示无连接
		e_mv88e1512_led2_fun_mode2 = (0x2 << 8), // 0010: LED亮表示全双工,闪烁表示冲突检测,灭表示半双工
		e_mv88e1512_led2_fun_mode3 = (0x3 << 8), // 0011: LED亮表示数据活动,灭表示无活动
		e_mv88e1512_led2_fun_mode4 = (0x4 << 8), // 0100: LED闪烁表示数据活动,灭表示无活动
		e_mv88e1512_led2_fun_mode5 = (0x5 << 8), // 0101: LED亮表示数据发送中,灭表示无发送
		e_mv88e1512_led2_fun_mode6 = (0x6 << 8), // 0110: LED在10/1000Mbps连接时亮,其他情况灭
		e_mv88e1512_led2_fun_mode7 = (0x7 << 8), // 0111: LED仅在10Mbps连接时亮,其他情况灭
		e_mv88e1512_led2_fun_mode8 = (0x8 << 8), // 1000: 强制关闭LED
		e_mv88e1512_led2_fun_mode9 = (0x9 << 8), // 1001: 强制开启LED
		e_mv88e1512_led2_fun_modea = (0xa << 8), // 1010: 强制高阻态(Hi-Z)
		e_mv88e1512_led2_fun_modeb = (0xb << 8)	 // 1011: 强制持续闪烁
												 // c ~ f 保留值(请勿使用)
	} mv88e1512_led2_func_ctrl_cfg_t;

	//* LED 极性控制寄存器 掩码
	typedef enum
	{
		e_led_pol_led1_percentage_mask = ANOS_BIT12 | ANOS_BIT13 | ANOS_BIT14 | ANOS_BIT15,
		e_led_pol_led0_percentage_mask = ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10 | ANOS_BIT11,
		e_led_pol_led2_mask = ANOS_BIT4 | ANOS_BIT5, // [5:4] LED2 极性 掩码
		e_led_pol_led1_mask = ANOS_BIT2 | ANOS_BIT3, // [3:2] LED1 极性 掩码
		e_led_pol_led0_mask = ANOS_BIT0 | ANOS_BIT1	 // [1:0] LED0 极性 掩码
													 // R [7:6]
	} mv88e1512_led_polarity_mask_t;

	/**
	 * @brief LED混合百分比配置 (LED0: bits11-8)
	 * @param mv88e1512_led_mix_percentage_cfg_t
	 *        - \b e_led_mix_0       // 0%
	 *        - \b e_led_mix_12_5    // 12.5%
	 *        - \b e_led_mix_25      // 25%
	 *        - \b e_led_mix_37_5    // 37.5%
	 *        - \b e_led_mix_50      // 50%
	 *        - \b e_led_mix_62_5    // 62.5%
	 *        - \b e_led_mix_75      // 75%
	 *        - \b e_led_mix_87_5    // 87.5%
	 *        - \b e_led_mix_100     // 100%
	 *        - \b e_led_mix_reserved // 保留值(请勿使用)
	 */
	typedef enum
	{
		// LED0 混合百分比配置 (bits11-8)
		e_led0_mix_0 = (0x0 << 8),		 // [11:8] 0% 混合比例
		e_led0_mix_12_5 = (0x1 << 8),	 // [11:8] 12.5% 混合比例
		e_led0_mix_25 = (0x2 << 8),		 // [11:8] 25% 混合比例
		e_led0_mix_37_5 = (0x3 << 8),	 // [11:8] 37.5% 混合比例
		e_led0_mix_50 = (0x4 << 8),		 // [11:8] 50% 混合比例(双色LED最大推荐值)
		e_led0_mix_62_5 = (0x5 << 8),	 // [11:8] 62.5% 混合比例
		e_led0_mix_75 = (0x6 << 8),		 // [11:8] 75% 混合比例
		e_led0_mix_87_5 = (0x7 << 8),	 // [11:8] 87.5% 混合比例
		e_led0_mix_100 = (0x8 << 8),	 // [11:8] 100% 混合比例
		e_led0_mix_reserved = (0x9 << 8) // [11:8] 保留值(0x9-0xF)
	} mv88e1512_led0_mix_percentage_cfg_t;

	/**
	 * @brief LED混合百分比配置 (LED1: bits15-12)
	 * @param mv88e1512_led_mix_percentage_cfg_t
	 *        - \b e_led_mix_0       // 0%
	 *        - \b e_led_mix_12_5    // 12.5%
	 *        - \b e_led_mix_25      // 25%
	 *        - \b e_led_mix_37_5    // 37.5%
	 *        - \b e_led_mix_50      // 50%
	 *        - \b e_led_mix_62_5    // 62.5%
	 *        - \b e_led_mix_75      // 75%
	 *        - \b e_led_mix_87_5    // 87.5%
	 *        - \b e_led_mix_100     // 100%
	 *        - \b e_led_mix_reserved // 保留值(请勿使用)
	 */
	typedef enum
	{
		// LED1 混合百分比配置 (bits15-12)
		e_led1_mix_0 = (0x0 << 12),		   // [15:12] 0% 混合比例
		e_led1_mix_12_5 = (0x1 << 12),	   // [15:12] 12.5% 混合比例
		e_led1_mix_25 = (0x2 << 12),	   // [15:12] 25% 混合比例
		e_led1_mix_37_5 = (0x3 << 12),	   // [15:12] 37.5% 混合比例
		e_led1_mix_50 = (0x4 << 12),	   // [15:12] 50% 混合比例(双色LED最大推荐值)
		e_led1_mix_62_5 = (0x5 << 12),	   // [15:12] 62.5% 混合比例
		e_led1_mix_75 = (0x6 << 12),	   // [15:12] 75% 混合比例
		e_led1_mix_87_5 = (0x7 << 12),	   // [15:12] 87.5% 混合比例
		e_led1_mix_100 = (0x8 << 12),	   // [15:12] 100% 混合比例
		e_led1_mix_reserved = (0x9 << 12), // [15:12] 保留值(0x9-0xF)
	} mv88e1512_led1_mix_percentage_cfg_t;

	/**
	 * @brief LED极性配置模板 (适用于LED0/1/2)
	 * @param _name 枚举名前缀
	 * @param _shift 位偏移量
	 *        - \b e_led0_low_active  // 低电平有效
	 *        - \b e_led0_high_active  // 高电平有效
	 *        - \b e_led0_low_tristate  // 低电平有效,关闭时高阻
	 *        - \b e_led0_high_tristate  // 高电平有效,关闭时高阻
	 */
	typedef enum
	{
		e_led0_low_active = (0x0 << 0),
		e_led0_high_active = (0x1 << 0),
		e_led0_low_tristate = (0x2 << 0),
		e_led0_high_tristate = (0x3 << 0)
	} mv88e1512_led0_polarity_cfg_t;
	typedef enum
	{
		e_led1_low_active = (0x0 << 2),
		e_led1_high_active = (0x1 << 2),
		e_led1_low_tristate = (0x2 << 2),
		e_led1_high_tristate = (0x3 << 2)
	} mv88e1512_led1_polarity_cfg_t;
	typedef enum
	{
		e_led2_low_active = (0x0 << 4),
		e_led2_high_active = (0x1 << 4),
		e_led2_low_tristate = (0x2 << 4),
		e_led2_high_tristate = (0x3 << 4)
	} mv88e1512_led2_polarity_cfg_t;

	//* LED 计时控制寄存器 掩码

	typedef enum
	{
		e_forceINT_mask = ANOS_BIT15,							// [15]
		e_duration_mask = ANOS_BIT12 | ANOS_BIT13 | ANOS_BIT14, // [14:12]
		e_itPolarity_mask = ANOS_BIT11,							// [11]
		e_blinkRate_mask = ANOS_BIT8 | ANOS_BIT9 | ANOS_BIT10,	// [10:8]
		e_itEnable_mask = ANOS_BIT7,							// [7]
		// R [6:4]
		e_speedOffPulse_mask = ANOS_BIT2 | ANOS_BIT3, // [3:2]
		e_speedOnPulse_mask = ANOS_BIT0 | ANOS_BIT1	  // [1:0]

	} mv88e1512_led_timer_mask_t;

	/**
	 * @brief 脉冲拉伸配置 (bits14-12) e_duration_mask
	 * @param mv88e1512_led_pulse_stretch_cfg_t
	 *        - \b e_pulse_stretch_none // 无脉冲拉伸
	 *        - \b e_pulse_stretch_21_42ms // 21-42ms
	 *        - \b e_pulse_stretch_42_84ms
	 *        - \b e_pulse_stretch_84_170ms
	 *        - \b e_pulse_stretch_170_340ms
	 *        - \b e_pulse_stretch_340_670ms
	 *        - \b e_pulse_stretch_670_1_3s
	 *        - \b e_pulse_stretch_1_3_2_7s
	 */
	typedef enum
	{
		e_pulse_stretch_none = (0x0 << 12),
		e_pulse_stretch_21_42ms = (0x1 << 12),
		e_pulse_stretch_42_84ms = (0x2 << 12),
		e_pulse_stretch_84_170ms = (0x3 << 12),
		e_pulse_stretch_170_340ms = (0x4 << 12),
		e_pulse_stretch_340_670ms = (0x5 << 12),
		e_pulse_stretch_670_1_3s = (0x6 << 12),
		e_pulse_stretch_1_3_2_7s = (0x7 << 12)
	} mv88e1512_led_pulse_stretch_cfg_t;

	/**
	 * @brief 中断极性配置 (bit11)
	 * @param mv88e1512_led_it_polarity_cfg_t
	 *        - \b e_it_pol_active_high // 高电平有效
	 *        - \b e_it_pol_active_low  // 低电平有效
	 * @return e_itPolarity_mask
	 */
	typedef enum
	{
		e_it_pol_active_high = (0x0 << 11),
		e_it_pol_active_low = (0x1 << 11)
	} mv88e1512_led_it_polarity_cfg_t;

	/**
	 * @brief 闪烁速率配置 (bits10-8)
	 * @param mv88e1512_led_blink_rate_cfg_t
	 *        - \b e_blink_rate_42ms  // 42ms周期
	 *        - \b e_blink_rate_84ms  // 84ms周期
	 *        - \b e_blink_rate_170ms // 170ms周期
	 *        - \b e_blink_rate_340ms // 340ms周期
	 *        - \b e_blink_rate_670ms // 670ms周期(后续值为保留)
	 * @return e_blinkRate_mask
	 */
	typedef enum
	{
		e_blink_rate_42ms = (0x0 << 8),
		e_blink_rate_84ms = (0x1 << 8),
		e_blink_rate_170ms = (0x2 << 8),
		e_blink_rate_340ms = (0x3 << 8),
		e_blink_rate_670ms = (0x4 << 8)
	} mv88e1512_led_blink_rate_cfg_t;

	// 速度指示灯脉冲周期 (bits3-2)
	typedef enum
	{
		e_off_pulse_period_84ms = (0x0 << 2), // 84ms
		e_off_pulse_period_170ms = (0x1 << 2),
		e_off_pulse_period_340ms = (0x2 << 2),
		e_off_pulse_period_670ms = (0x3 << 2)
	} mv88e1512_led_off_pulse_period_cfg_t;

	// 速度指示灯脉冲周期 (bits1-0)
	typedef enum
	{
		e_on_pulse_period_84ms = 0x0, // 84ms
		e_on_pulse_period_170ms = 0x1,
		e_on_pulse_period_340ms = 0x2,
		e_on_pulse_period_670ms = 0x3
	} mv88e1512_led_on_pulse_period_cfg_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern xbsp_phy_ctrld_t g_mv88e1512CtrdPS;
	extern xbsp_phy_ctrld_t g_mv88e1512CtrdPL;

	//* 扩展功能API

	extern anos_err_t XBSP_MV88E1512_Init(xbsp_phy_ctrld_t *f_dev_ptr,
										  uint32_t f_phyAddr,
										  xbsp_phy_mdio_read_fun_ptr f_readFun,
										  xbsp_phy_mdio_write_fun_ptr f_writeFun,
										  xbsp_phy_delayms_fun_ptr f_delayFun);

	extern anos_err_t XBSP_MV88E1512_Set_Led_Func(xbsp_phy_ctrld_t *f_dev_ptr,
												  mv88e1512_led0_func_ctrl_cfg_t led0_cfg,
												  mv88e1512_led1_func_ctrl_cfg_t led1_cfg,
												  mv88e1512_led2_func_ctrl_cfg_t led2_cfg);

	extern anos_err_t XBSP_MV88E1512_Set_Led_Polarity(xbsp_phy_ctrld_t *f_dev_ptr,
													  mv88e1512_led0_polarity_cfg_t led0_pol,
													  mv88e1512_led1_polarity_cfg_t led1_pol,
													  mv88e1512_led2_polarity_cfg_t led2_pol,
													  mv88e1512_led0_mix_percentage_cfg_t led0_mix,
													  mv88e1512_led1_mix_percentage_cfg_t led1_mix);

	extern anos_err_t XBSP_MV88E1512_Set_Led_Timer(xbsp_phy_ctrld_t *f_dev_ptr,
												   mv88e1512_led_pulse_stretch_cfg_t f_stretch_cfg,
												   mv88e1512_led_blink_rate_cfg_t f_blink_cfg,
												   mv88e1512_led_it_polarity_cfg_t f_it_pol_cfg,
												   anos_bool_t f_it_en_cfg,
												   mv88e1512_led_off_pulse_period_cfg_t f_off_pulse_cfg,
												   mv88e1512_led_on_pulse_period_cfg_t f_on_pulse_cfg);

	/**
	 * @brief 执行 PHY 软复位
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
/**/ #define xbsp_mv88e1512_soft_reset(f_dev_ptr, f_timeOut) xbsp_phy_soft_reset((f_dev_ptr), (f_timeOut))
	/**
	 * @brief 设置 PHY 速度和双工模式(不使用自动协商)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_speed 速度(10, 100, 1000 Mbps)
	 * @param f_isFullDuplex 是否全双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
/**/ #define xbsp_mv88e1512_set_speed_duplex(f_dev_ptr, f_speed, f_isFullDuplex) xbsp_phy_set_speed_duplex((f_dev_ptr), (f_speed), (f_isFullDuplex))
	/**
	 * @brief 启用 PHY 自动协商并设置通告能力
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_anar_advertise ANAR 通告能力(xbsp_anar_mask_t 的组合,用于 10/100M 能力)
	 * @param is_adv1000fd 是否通告 1000M 全双工
	 * @param is_adv1000hd 是否通告 1000M 半双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
/**/ #define xbsp_mv88e1512_autoneg_enable(f_dev_ptr, f_anar_advertise, is_adv1000fd, is_adv1000hd) xbsp_phy_autoneg_enable((f_dev_ptr),        \
																															(f_anar_advertise), \
																															(is_adv1000fd),     \
																															(is_adv1000hd))
	/**
	 * @brief 获取 PHY 链接状态
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_speed_ptr 返回当前速度(10/100/1000 Mbps)
	 * @param f_fullDuplex_ptr 返回是否全双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
/**/ #define xbsp_mv88e1512_get_link_status(f_dev_ptr, f_speed_ptr, f_fullDuplex_ptr) xbsp_phy_get_link_status((f_dev_ptr), (f_speed_ptr), (f_fullDuplex_ptr))

	extern anos_err_t xbsp_mv88e1512_enable_loopback(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_loopbackSpeed);
	// extern anos_err_t xbsp_mv88e1512_config_fiber_mode(xbsp_phy_ctrld_t *f_dev_ptr, anos_bool_t f_isFiber);
	extern anos_err_t xbsp_mv88e1512_set_rgmii_delay(xbsp_phy_ctrld_t *f_dev_ptr,
													 anos_bool_t f_isTxDelay,
													 anos_bool_t f_isRxDelay);
	// extern anos_err_t xbsp_mv88e1512_handle_interrupt(xbsp_phy_ctrld_t *f_dev_ptr);
	extern anos_err_t xbsp_mv88e1512_wait_real_link_up(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_timeOut);
	extern uint32_t XBSP_MV88E1512_Get_Speed(xbsp_phy_ctrld_t *f_dev_ptr);
	extern void XBSP_MV88E1512_Dump(xbsp_phy_ctrld_t *f_dev_ptr, anos_bool_t f_isVerbose);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_MARVELL_88E1512_H_PROTECT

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