//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-04 15:08:04
 * File Name: xbsp_phy_802_3.h
 * Module Name: XBSP 802.3标准物理层定义
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-04
 * ------------------
 * Description:
 * 802.3标准物理层定义 用来辅助 PS 端 PHY 芯片配置
 *
 * 实现了一个符合 IEEE 802.3 Clause 22 标准的 PHY 驱动,支持初
 * 始化 软复位 手动设置速度/双工 自动协商 链接状态查询和环回模式
 * 使用了函数指针抽象 MDIO 操作
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_PHYDEF_802_3_H_PROTECT
#define __XBSP_PHYDEF_802_3_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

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

//* 不同厂家PHY ID

/**
 * @brief 美满科技 ID1
 * @note
 *	l2 1. Marvell Technology (美满电子科技)
 * 		代表型号:88E1512 88E1111
 * 		PHYIDR1: 0x0141
 * 		PHYIDR2: 0x0E90
 * 		完整OUI: (0x0141 << 6) | (0x0E90 >> 10) = 0x5041
 * 		型号: (0x0E90 >> 4) & 0x3F = 0xE9 → 对应88E151x系列
 * 		修订号: 0x0
 * 		Board ADRV9361-7035 Used This Type
 *		MARVELL - 88E1512 : MDC_Max = 12MHz
 */
#define XBSP_PHY_ID_MARVELL_TECH 0x0141

/**
 * @brief 德州仪器 ID1
 * @note
 * 	l2 2. Texas Instruments (德州仪器)
 *  	代表型号:DP83867 DP83848
 *  	PHYIDR1: 0x2000
 *  	PHYIDR2: 0xA2F1 (以DP83867为例)
 *  	完整OUI: (0x2000 << 6) | (0xA2F1 >> 10) = 0x8000
 *  	型号: (0xA2F1 >> 4) & 0x3F = 0x28B → 对应DP83867
 *  	修订号: 0x1
 */
#define XBSP_PHY_ID_TEXAS_INSTRUMENTS 0x2000

/**
 * @brief 瑞昱半导体 ID1
 * @note
 *	l2 3. Realtek (瑞昱半导体)
 *		代表型号:RTL8211F RTL8201
 *		PHYIDR1: 0x001C
 *		PHYIDR2: 0xC916 (以RTL8211F为例)
 *		完整OUI: (0x001C << 6) | (0xC916 >> 10) = 0x0007
 *		型号: (0xC916 >> 4) & 0x3F = 0x321 → 对应RTL8211F
 *		修订号: 0x6
 */
#define XBSP_PHY_ID_REALTEK 0x001C

	//* 速率定义

#define XBSP_PHY_SPEED_1000 (1000U)
#define XBSP_PHY_SPEED_100 (100U)
#define XBSP_PHY_SPEED_10 (10U)

	/**
	 * @brief XBSP PHY 层类型
	 * @param xbsp_phy_type_t
	 *        有效参数:
	 *        - \b e_phyType_none // 无类型
	 *        - \b e_phyType_ti // 德州仪器
	 *        - \b e_phyType_realtek // Realtek
	 *        - \b e_phyType_marvell // 美满科技
	 */
	typedef enum
	{
		e_phyType_none = 0,
		e_phyType_ti,
		e_phyType_realtek,
		e_phyType_marvell
	} xbsp_phy_type_t;

	//* IEEE 802.3标准寄存器定义

	/**
	 * @brief 寄存器地址定义 (IEEE 802.3 Clause 22)
	 */

#define XBSP_PHY_REG_BMCR 0x00	  // 基本模式控制寄存器
#define XBSP_PHY_REG_BMSR 0x01	  // 基本模式状态寄存器
#define XBSP_PHY_REG_PHYIDR1 0x02 // PHY标识符1
#define XBSP_PHY_REG_PHYIDR2 0x03 // PHY标识符2
#define XBSP_PHY_REG_ANAR 0x04	  // 自动协商广告寄存器
#define XBSP_PHY_REG_ANLPAR 0x05  // 自动协商链路伙伴能力寄存器
// #define XBSP_PHY_REG_ANER 0x06	  // 自动协商扩展寄存器 (懒得实现所以没有定义)
// #define XBSP_PHY_REG_ANNPTR 0x07  // 自动协商下一页发送 (懒得实现所以没有定义)
// #define XBSP_PHY_REG_LPNPR 0x08  //
#define XBSP_PHY_REG_GBECTRL 0x09 // 1000BASE-T控制寄存器
#define XBSP_PHY_REG_GBESTAT 0x0A // 1000BASE-T状态寄存器

	//! 页面0

	//* XBSP_PHY_REG_BMCR

	/**
	 * @brief 基本模式控制寄存器 (BMCR) 位定义
	 * @param xbsp_bmcr_bits_t
	 *        有效参数:
	 *        - \b e_bmcr_reset_mask 1=软复位
	 *        - \b e_bmcr_loopback_mask 1=环回模式
	 *        - \b e_bmcr_speed_sel_lsb_mask 速度选择低位
	 *        - \b e_bmcr_an_enable_mask 1=启用自动协商
	 *        - \b e_bmcr_power_down_mask 1=进入低功耗模式
	 *        - \b e_bmcr_isolate_mask 1=电气隔离PHY
	 *        - \b e_bmcr_restart_an_mask 1=重启自动协商
	 *        - \b e_bmcr_duplex_mode_mask 1=全双工,0=半双工
	 *        - \b e_bmcr_coll_test_mask 1=冲突测试使能
	 *        - \b e_bmcr_speed_sel_msb_mask 速度选择高位
	 * @note XBSP_PHY_REG_BMCR
	 */
	typedef enum
	{
		e_bmcr_reset_mask = (1 << 15),
		e_bmcr_loopback_mask = (1 << 14),
		e_bmcr_speed_sel_lsb_mask = (1 << 13), //! 注意美满电子科技官方手册的 lsb 就在高位, 并不是这里写错了
		e_bmcr_an_enable_mask = (1 << 12),
		e_bmcr_power_down_mask = (1 << 11),
		e_bmcr_isolate_mask = (1 << 10),
		e_bmcr_restart_an_mask = (1 << 9),
		e_bmcr_duplex_mode_mask = (1 << 8),
		e_bmcr_coll_test_mask = (1 << 7),	 //! 本位无效果
		e_bmcr_speed_sel_msb_mask = (1 << 6) //! 注意美满电子科技官方手册的 msb 就在低位, 并不是这里写错了
	} xbsp_bmcr_mask_t;

	/**
	 * @brief 铜缆软复位配置 (bit15)
	 * @note 写1触发复位,完成后自动清零
	 * @param xbsp_bmcr_reset_cfg_t
	 *        - \b e_bmcr_reset_normal   // 正常操作
	 *        - \b e_bmcr_reset_trigger  // 触发PHY复位
	 */
	typedef enum
	{
		e_bmcr_reset_normal = (0x0 << 15), // [15] 正常操作
		e_bmcr_reset_trigger = (0x1 << 15) // [15] 触发PHY复位
	} xbsp_bmcr_reset_cfg_t;

	/**
	 * @brief 环回模式配置 (bit14)
	 * @note 启用环回时链路断开,环回速度由寄存器21_2.6,13决定
	 * @param xbsp_bmcr_loopback_cfg_t
	 *        - \b e_bmcr_loopback_disable  // 禁用环回
	 *        - \b e_bmcr_loopback_enable   // 启用环回
	 */
	typedef enum
	{
		e_bmcr_loopback_disable = (0x0 << 14), // [14] 禁用环回
		e_bmcr_loopback_enable = (0x1 << 14)   // [14] 启用环回
	} xbsp_bmcr_loopback_cfg_t;

	/**
	 * @brief 速度选择配置 (bits13,6)
	 * @note 修改此字段需随后执行软件复位以生效
	 * @param xbsp_bmcr_speed_sel_cfg_t
	 *        - \b e_bmcr_speed_10mbps   // 10 Mbps
	 *        - \b e_bmcr_speed_100mbps  // 100 Mbps
	 *        - \b e_bmcr_speed_1000mbps // 1000 Mbps
	 *        - \b e_bmcr_speed_reserved // 保留值
	 */
	typedef enum
	{
		e_bmcr_speed_10mbps = (0x0 << 13) | (0x0 << 6),	  // [13,6] 00 = 10 Mbps
		e_bmcr_speed_100mbps = (0x1 << 13) | (0x0 << 6),  // [13,6] 10 = 100 Mbps
		e_bmcr_speed_1000mbps = (0x0 << 13) | (0x1 << 6), // [13,6] 01 = 1000 Mbps
		e_bmcr_speed_reserved = (0x1 << 13) | (0x1 << 6)  // [13,6] 11 = 保留值
	} xbsp_bmcr_speed_sel_cfg_t;

	/**
	 * @brief 自动协商使能配置 (bit12)
	 * @note 修改此字段需随后执行软件复位以生效
	 * @param xbsp_bmcr_an_enable_cfg_t
	 *        - \b e_bmcr_an_disable  // 禁用自动协商
	 *        - \b e_bmcr_an_enable   // 启用自动协商
	 */
	typedef enum
	{
		e_bmcr_an_disable = (0x0 << 12), // [12] 禁用自动协商
		e_bmcr_an_enable = (0x1 << 12)	 // [12] 启用自动协商
	} xbsp_bmcr_an_enable_cfg_t;

	/**
	 * @brief 低功耗模式配置 (bit11)
	 * @note 与寄存器16_0.2共同控制,需两处均为0才能恢复正常操作
	 * @param xbsp_bmcr_power_down_cfg_t
	 *        - \b e_bmcr_power_normal  // 正常操作
	 *        - \b e_bmcr_power_down    // 进入低功耗模式
	 */
	typedef enum
	{
		e_bmcr_power_normal = (0x0 << 11), // [11] 正常操作
		e_bmcr_power_down = (0x1 << 11)	   // [11] 进入低功耗模式
	} xbsp_bmcr_power_down_cfg_t;

	/**
	 * @brief 电气隔离配置 (bit10)
	 * @param xbsp_bmcr_isolate_cfg_t
	 *        - \b e_bmcr_isolate_disable  // 正常操作
	 *        - \b e_bmcr_isolate_enable   // 电气隔离PHY
	 */
	typedef enum
	{
		e_bmcr_isolate_disable = (0x0 << 10), // [10] 正常操作
		e_bmcr_isolate_enable = (0x1 << 10)	  // [10] 电气隔离PHY
	} xbsp_bmcr_isolate_cfg_t;

	/**
	 * @brief 重启自动协商配置 (bit9)
	 * @note 写1触发重启,完成后自动清零
	 * @param xbsp_bmcr_restart_an_cfg_t
	 *        - \b e_bmcr_restart_an_normal  // 正常操作
	 *        - \b e_bmcr_restart_an_trigger // 重启自动协商
	 */
	typedef enum
	{
		e_bmcr_restart_an_normal = (0x0 << 9), // [9] 正常操作
		e_bmcr_restart_an_trigger = (0x1 << 9) // [9] 重启自动协商
	} xbsp_bmcr_restart_an_cfg_t;

	/**
	 * @brief 双工模式配置 (bit8)
	 * @note 修改此字段需随后执行软件复位以生效
	 * @param xbsp_bmcr_duplex_mode_cfg_t
	 *        - \b e_bmcr_duplex_half  // 半双工
	 *        - \b e_bmcr_duplex_full  // 全双工
	 */
	typedef enum
	{
		e_bmcr_duplex_half = (0x0 << 8), // [8] 半双工
		e_bmcr_duplex_full = (0x1 << 8)	 // [8] 全双工
	} xbsp_bmcr_duplex_mode_cfg_t;

	//* XBSP_PHY_REG_BMSR

	/**
	 * @brief 基本模式状态寄存器 (BMSR) 位定义
	 * @param xbsp_anar_bits_t
	 * 有效参数:
	 * - \b e_bmsr_100base_t4_mask        支持 100BASE-T4 (IEEE 802.3 Clause 23)
	 * - \b e_bmsr_100base_x_full_mask    支持 100BASE-X 全双工 (Clause 24/25)
	 * - \b e_bmsr_100base_x_half_mask    支持 100BASE-X 半双工
	 * - \b e_bmsr_10base_t_full_mask     支持 10BASE-T 全双工 (Clause 14)
	 * - \b e_bmsr_10base_t_half_mask     支持 10BASE-T 半双工
	 * - \b e_bmsr_100base_t2_full_mask   支持 100BASE-T2 全双工 (Clause 32)
	 * - \b e_bmsr_100base_t2_half_mask   支持 100BASE-T2 半双工
	 * - \b e_bmsr_ext_status_mask        扩展状态寄存器可用 (1=存在扩展寄存器组)
	 * - \b e_bmsr_mf_preamble_suppression_mask 支持曼彻斯特前导码抑制 (Clause 15)
	 * - \b e_bmsr_an_complete_mask       自动协商完成 (Clause 28)
	 * - \b e_bmsr_remote_fault_mask      远端故障指示 (Clause 28.2.1.4)
	 * - \b e_bmsr_an_capable_mask        PHY 支持自动协商 (Clause 28)
	 * - \b e_bmsr_link_status_mask       链路状态 (1=链路正常,0=链路断开)
	 * - \b e_bmsr_jabber_detect_mask     Jabber 检测 (1=检测到异常)
	 * - \b e_bmsr_ext_capability_mask    扩展能力指示 (1=支持扩展寄存器)
	 *
	 * 注意:位 7 为 IEEE 保留位 (RESERVED)
	 */
	typedef enum
	{
		e_bmsr_100base_t4_mask = (1 << 15),				// Bit 15
		e_bmsr_100base_x_full_mask = (1 << 14),			// Bit 14
		e_bmsr_100base_x_half_mask = (1 << 13),			// Bit 13
		e_bmsr_10base_t_full_mask = (1 << 12),			// Bit 12
		e_bmsr_10base_t_half_mask = (1 << 11),			// Bit 11
		e_bmsr_100base_t2_full_mask = (1 << 10),		// Bit 10
		e_bmsr_100base_t2_half_mask = (1 << 9),			// Bit 9
		e_bmsr_ext_status_mask = (1 << 8),				// Bit 8
														// (1 << 7),(RESERVED)
		e_bmsr_mf_preamble_suppression_mask = (1 << 6), // Bit 6
		e_bmsr_an_complete_mask = (1 << 5),				// Bit 5
		e_bmsr_remote_fault_mask = (1 << 4),			// Bit 4
		e_bmsr_an_capable_mask = (1 << 3),				// Bit 3
		e_bmsr_link_status_mask = (1 << 2),				// Bit 2
		e_bmsr_jabber_detect_mask = (1 << 1),			// Bit 1
		e_bmsr_ext_capability_mask = (1 << 0)			// Bit 0
	} xbsp_bmsr_mask_t;

	/**
	 * @brief 100BASE-T4能力配置 (Bit15)
	 * @param xbsp_bmsr_100base_t4_cfg_t
	 *        - \b e_bmsr_100base_t4_not_capable  // 不支持100BASE-T4
	 *        - \b e_bmsr_100base_t4_capable      // 支持100BASE-T4(硬件固定为0)
	 */
	typedef enum
	{
		e_bmsr_100base_t4_not_capable = 0,	  // (0 << 15)
		e_bmsr_100base_t4_capable = (1 << 15) // (1 << 15)
	} xbsp_bmsr_100base_t4_cfg_t;

	/**
	 * @brief 100BASE-X全双工能力配置 (Bit14)
	 * @param xbsp_bmsr_100base_x_full_cfg_t
	 *        - \b e_bmsr_100base_x_full_not_capable  // 不支持全双工
	 *        - \b e_bmsr_100base_x_full_capable      // 支持全双工(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_100base_x_full_not_capable = 0,	  // (0 << 14)
		e_bmsr_100base_x_full_capable = (1 << 14) // (1 << 14)
	} xbsp_bmsr_100base_x_full_cfg_t;

	/**
	 * @brief 100BASE-X半双工能力配置 (Bit13)
	 * @param xbsp_bmsr_100base_x_half_cfg_t
	 *        - \b e_bmsr_100base_x_half_not_capable  // 不支持半双工
	 *        - \b e_bmsr_100base_x_half_capable      // 支持半双工(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_100base_x_half_not_capable = 0,	  // (0 << 13)
		e_bmsr_100base_x_half_capable = (1 << 13) // (1 << 13)
	} xbsp_bmsr_100base_x_half_cfg_t;

	/**
	 * @brief 10BASE-T全双工能力配置 (Bit12)
	 * @param xbsp_bmsr_10base_t_full_cfg_t
	 *        - \b e_bmsr_10base_t_full_not_capable  // 不支持全双工
	 *        - \b e_bmsr_10base_t_full_capable      // 支持全双工(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_10base_t_full_not_capable = 0,	 // (0 << 12)
		e_bmsr_10base_t_full_capable = (1 << 12) // (1 << 12)
	} xbsp_bmsr_10base_t_full_cfg_t;

	/**
	 * @brief 10BASE-T半双工能力配置 (Bit11)
	 * @param xbsp_bmsr_10base_t_half_cfg_t
	 *        - \b e_bmsr_10base_t_half_not_capable  // 不支持半双工
	 *        - \b e_bmsr_10base_t_half_capable      // 支持半双工(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_10base_t_half_not_capable = 0,	 // (0 << 11)
		e_bmsr_10base_t_half_capable = (1 << 11) // (1 << 11)
	} xbsp_bmsr_10base_t_half_cfg_t;

	/**
	 * @brief 100BASE-T2全双工能力配置 (Bit10)
	 * @param xbsp_bmsr_100base_t2_full_cfg_t
	 *        - \b e_bmsr_100base_t2_full_not_capable  // 不支持全双工(硬件固定为0)
	 */
	typedef enum
	{
		e_bmsr_100base_t2_full_not_capable = 0 // (0 << 10)
	} xbsp_bmsr_100base_t2_full_cfg_t;

	/**
	 * @brief 100BASE-T2半双工能力配置 (Bit9)
	 * @param xbsp_bmsr_100base_t2_half_cfg_t
	 *        - \b e_bmsr_100base_t2_half_not_capable  // 不支持半双工(硬件固定为0)
	 */
	typedef enum
	{
		e_bmsr_100base_t2_half_not_capable = 0 // (0 << 9)
	} xbsp_bmsr_100base_t2_half_cfg_t;

	/**
	 * @brief 扩展状态指示配置 (Bit8)
	 * @param xbsp_bmsr_ext_status_cfg_t
	 *        - \b e_bmsr_ext_status_unavailable  // 无扩展状态
	 *        - \b e_bmsr_ext_status_available    // 存在扩展寄存器(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_ext_status_unavailable = 0,	   // (0 << 8)
		e_bmsr_ext_status_available = (1 << 8) // (1 << 8)
	} xbsp_bmsr_ext_status_cfg_t;

	/**
	 * @brief 前导码抑制配置 (Bit6)
	 * @param xbsp_bmsr_mf_preamble_suppression_cfg_t
	 *        - \b e_bmsr_mf_preamble_unsupported  // 不支持前导码抑制
	 *        - \b e_bmsr_mf_preamble_supported    // 支持前导码抑制(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_mf_preamble_unsupported = 0,		// (0 << 6)
		e_bmsr_mf_preamble_supported = (1 << 6) // (1 << 6)
	} xbsp_bmsr_mf_preamble_suppression_cfg_t;

	/**
	 * @brief 自动协商完成状态 (Bit5)
	 * @param xbsp_bmsr_an_complete_cfg_t
	 *        - \b e_bmsr_an_not_complete  // 自动协商未完成
	 *        - \b e_bmsr_an_complete      // 自动协商已完成
	 */
	typedef enum
	{
		e_bmsr_an_not_complete = 0,	  // (0 << 5)
		e_bmsr_an_complete = (1 << 5) // (1 << 5)
	} xbsp_bmsr_an_complete_cfg_t;

	/**
	 * @brief 远端故障状态 (Bit4)
	 * @param xbsp_bmsr_remote_fault_cfg_t
	 *        - \b e_bmsr_remote_fault_normal  // 无远端故障
	 *        - \b e_bmsr_remote_fault_detected // 检测到远端故障
	 */
	typedef enum
	{
		e_bmsr_remote_fault_normal = 0,			// (0 << 4)
		e_bmsr_remote_fault_detected = (1 << 4) // (1 << 4)
	} xbsp_bmsr_remote_fault_cfg_t;

	/**
	 * @brief 自动协商能力配置 (Bit3)
	 * @param xbsp_bmsr_an_capable_cfg_t
	 *        - \b e_bmsr_an_not_capable  // 不支持自动协商
	 *        - \b e_bmsr_an_capable      // 支持自动协商(硬件固定为1)
	 */
	typedef enum
	{
		e_bmsr_an_not_capable = 0,	 // (0 << 3)
		e_bmsr_an_capable = (1 << 3) // (1 << 3)
	} xbsp_bmsr_an_capable_cfg_t;

	/**
	 * @brief 链路状态指示 (Bit2)
	 * @param xbsp_bmsr_link_status_cfg_t
	 *        - \b e_bmsr_link_down  // 链路断开
	 *        - \b e_bmsr_link_up    // 链路正常
	 */
	typedef enum
	{
		e_bmsr_link_down = 0,	  // (0 << 2)
		e_bmsr_link_up = (1 << 2) // (1 << 2)
	} xbsp_bmsr_link_status_cfg_t;

	/**
	 * @brief Jabber检测状态 (Bit1)
	 * @param xbsp_bmsr_jabber_detect_cfg_t
	 *        - \b e_bmsr_jabber_normal  // 未检测到异常
	 *        - \b e_bmsr_jabber_detected // 检测到Jabber异常
	 */
	typedef enum
	{
		e_bmsr_jabber_normal = 0,		  // (0 << 1)
		e_bmsr_jabber_detected = (1 << 1) // (1 << 1)
	} xbsp_bmsr_jabber_detect_cfg_t;

	/**
	 * @brief 扩展能力指示 (Bit0)
	 * @param xbsp_bmsr_ext_capability_cfg_t
	 *        - \b e_bmsr_ext_capability_absent  // 无扩展能力
	 *        - \b e_bmsr_ext_capability_present // 支持扩展寄存器
	 */
	typedef enum
	{
		e_bmsr_ext_capability_absent = 0,		 // (0 << 0)
		e_bmsr_ext_capability_present = (1 << 0) // (1 << 0)
	} xbsp_bmsr_ext_capability_cfg_t;

	//* XBSP_PHY_REG_ANAR

	/**
	 * @brief 自动协商广告寄存器 (ANAR) 位定义
	 * @param xbsp_anar_bits_t
	 *        有效参数:
	 *        - \b e_anar_next_page_mask 支持下一页
	 *        - \b e_anar_acknowledge_mask 确认收到LP数据(RO - 0)
	 *        - \b e_anar_remote_fault_mask 远端故障状态
	 *        - \b e_anar_asm_dir_mask 暂停流控方向
	 *        - \b e_anar_pause_mask 支持暂停帧
	 *        - \b e_anar_100base_t4_mask 广告100BASE-T4能力
	 *        - \b e_anar_100base_tx_fd_mask 广告100BASE-TX全双工
	 *        - \b e_anar_100base_tx_hd_mask 广告100BASE-TX半双工
	 *        - \b e_anar_10base_t_fd_mask 广告10BASE-T全双工
	 *        - \b e_anar_10base_t_hd_mask 广告10BASE-T半双工
	 */
	typedef enum
	{
		e_anar_next_page_mask = (1 << 15),
		e_anar_acknowledge_mask = (1 << 14),
		e_anar_remote_fault_mask = (1 << 13),
		// R (1 << 12)
		e_anar_asm_dir_mask = (1 << 11),
		e_anar_pause_mask = (1 << 10),
		e_anar_100base_t4_mask = (1 << 9),
		e_anar_100base_tx_fd_mask = (1 << 8),
		e_anar_100base_tx_hd_mask = (1 << 7),
		e_anar_10base_t_fd_mask = (1 << 6),
		e_anar_10base_t_hd_mask = (1 << 5)
		// e_anar_selector_field_mask = (0x1f) // 5'b11111
	} xbsp_anar_mask_t;

	/**
	 * @brief 下一页广告配置 (bit15)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_anar_next_page_cfg_t
	 *        - \b e_anar_next_page_disable  // 不广告下一页
	 *        - \b e_anar_next_page_enable   // 广告下一页
	 */
	typedef enum
	{
		e_anar_next_page_disable = (0x0 << 15), // [15] 不广告
		e_anar_next_page_enable = (0x1 << 15)	// [15] 广告
	} xbsp_anar_next_page_cfg_t;

	/**
	 * @brief 远端故障状态配置 (bit13)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_anar_remote_fault_cfg_t
	 *        - \b e_anar_remote_fault_normal  // 正常状态
	 *        - \b e_anar_remote_fault_set     // 设置远端故障
	 */
	typedef enum
	{
		e_anar_remote_fault_normal = (0x0 << 13), // [13] 正常
		e_anar_remote_fault_set = (0x1 << 13)	  // [13] 设置故障
	} xbsp_anar_remote_fault_cfg_t;

	/**
	 * @brief 非对称流控方向配置 (bit11)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_anar_asm_dir_cfg_t
	 *        - \b e_anar_asm_dir_disable  // 禁用非对称流控
	 *        - \b e_anar_asm_dir_enable   // 启用非对称流控
	 */
	typedef enum
	{
		e_anar_asm_dir_disable = (0x0 << 11), // [11] 禁用
		e_anar_asm_dir_enable = (0x1 << 11)	  // [11] 启用
	} xbsp_anar_asm_dir_cfg_t;

	/**
	 * @brief MAC PAUSE能力广告 (bit10)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_anar_pause_cfg_t
	 *        - \b e_anar_pause_disable  // 不广告PAUSE能力
	 *        - \b e_anar_pause_enable   // 广告PAUSE能力
	 */
	typedef enum
	{
		e_anar_pause_disable = (0x0 << 10), // [10] 不广告
		e_anar_pause_enable = (0x1 << 10)	// [10] 广告
	} xbsp_anar_pause_cfg_t;

	/**
	 * @brief 100BASE-TX全双工能力广告 (bit8)
	 * @note 手动配置速度时忽略本设置
	 * @param xbsp_anar_100base_tx_fd_cfg_t
	 *        - \b e_anar_100base_tx_fd_disable  // 不广告全双工
	 *        - \b e_anar_100base_tx_fd_enable   // 广告全双工
	 */
	typedef enum
	{
		e_anar_100base_tx_fd_disable = (0x0 << 8), // [8] 不广告
		e_anar_100base_tx_fd_enable = (0x1 << 8)   // [8] 广告
	} xbsp_anar_100base_tx_fd_cfg_t;

	/**
	 * @brief 100BASE-TX半双工能力广告 (bit7)
	 * @note 手动配置速度时忽略本设置
	 * @param xbsp_anar_100base_tx_hd_cfg_t
	 *        - \b e_anar_100base_tx_hd_disable  // 不广告半双工
	 *        - \b e_anar_100base_tx_hd_enable   // 广告半双工
	 */
	typedef enum
	{
		e_anar_100base_tx_hd_disable = (0x0 << 7), // [7] 不广告
		e_anar_100base_tx_hd_enable = (0x1 << 7)   // [7] 广告
	} xbsp_anar_100base_tx_hd_cfg_t;

	/**
	 * @brief 10BASE-T全双工能力广告 (bit6)
	 * @note 手动配置速度时忽略本设置
	 * @param xbsp_anar_10base_t_fd_cfg_t
	 *        - \b e_anar_10base_t_fd_disable  // 不广告全双工
	 *        - \b e_anar_10base_t_fd_enable   // 广告全双工
	 */
	typedef enum
	{
		e_anar_10base_t_fd_disable = (0x0 << 6), // [6] 不广告
		e_anar_10base_t_fd_enable = (0x1 << 6)	 // [6] 广告
	} xbsp_anar_10base_t_fd_cfg_t;

	/**
	 * @brief 10BASE-T半双工能力广告 (bit5)
	 * @note 手动配置速度时忽略本设置
	 * @param xbsp_anar_10base_t_hd_cfg_t
	 *        - \b e_anar_10base_t_hd_disable  // 不广告半双工
	 *        - \b e_anar_10base_t_hd_enable   // 广告半双工
	 */
	typedef enum
	{
		e_anar_10base_t_hd_disable = (0x0 << 5), // [5] 不广告
		e_anar_10base_t_hd_enable = (0x1 << 5)	 // [5] 广告
	} xbsp_anar_10base_t_hd_cfg_t;

	//* XBSP_PHY_REG_GBECTRL

	/**
	 * @brief 1000BASE-T控制寄存器 (GBECTRL) 位定义 (Clause 40)
	 * @param xbsp_gbectrl_mask_t
	 *        有效参数:
	 *        - \b e_gbectrl_test_mode_mask 测试模式选择 [15:13]
	 *        - \b e_gbectrl_ms_man_conf_mask 手动主从配置使能 [12]
	 *        - \b e_gbectrl_ms_value_mask 主从配置值(1=Master, 0=Slave)[11]
	 *        - \b e_gbectrl_port_type_mask 端口类型(1=多端口, 0=单端口)[10]
	 *        - \b e_gbectrl_adv_1000fd_mask 广告1000BASE-T全双工能力 [9]
	 *        - \b e_gbectrl_adv_1000hd_mask 广告1000BASE-T半双工能力 [8]
	 */
	typedef enum
	{
		// 高位字节 (MSB)
		e_gbectrl_test_mode_mask = (7 << 13),	// bit 15:13: 测试模式 (000-111)
		e_gbectrl_ms_man_conf_mask = (1 << 12), // bit 12: 手动主从配置使能
		e_gbectrl_ms_value_mask = (1 << 11),	// bit 11: 主从值 (1=Master, 0=Slave)
		e_gbectrl_port_type_mask = (1 << 10),	// bit 10: 端口类型 (1=Multi-port, 0=Single-port)
		e_gbectrl_adv_1000fd_mask = (1 << 9),	// bit 9:  1000BASE-T 全双工能力
		e_gbectrl_adv_1000hd_mask = (1 << 8)	// bit 8:  1000BASE-T 半双工能力

		// 低位字节 (LSB)
		// R [7:0] 保留位,始终为 0
	} xbsp_gbectrl_mask_t;

	/**
	 * @brief 测试模式配置 (bits15:13)
	 * @note 退出测试模式后需执行硬件或软件复位以确保正常操作
	 * @param xbsp_gbectrl_test_mode_cfg_t
	 *        - \b e_gbectrl_test_mode_normal  // 正常模式
	 *        - \b e_gbectrl_test_mode_1       // 测试模式1-发送波形测试
	 *        - \b e_gbectrl_test_mode_2       // 测试模式2-主模式发送抖动测试
	 *        - \b e_gbectrl_test_mode_3       // 测试模式3-从模式发送抖动测试
	 *        - \b e_gbectrl_test_mode_4       // 测试模式4-发送失真测试
	 *        - \b e_gbectrl_test_mode_rsv1    // 保留值(101)
	 *        - \b e_gbectrl_test_mode_rsv2    // 保留值(110)
	 *        - \b e_gbectrl_test_mode_rsv3    // 保留值(111)
	 */
	typedef enum
	{
		e_gbectrl_test_mode_normal = (0x0 << 13), // [15:13] 000=正常模式
		e_gbectrl_test_mode_1 = (0x1 << 13),	  // [15:13] 001=测试模式1
		e_gbectrl_test_mode_2 = (0x2 << 13),	  // [15:13] 010=测试模式2
		e_gbectrl_test_mode_3 = (0x3 << 13),	  // [15:13] 011=测试模式3
		e_gbectrl_test_mode_4 = (0x4 << 13),	  // [15:13] 100=测试模式4
		e_gbectrl_test_mode_rsv1 = (0x5 << 13),	  // [15:13] 101=保留值
		e_gbectrl_test_mode_rsv2 = (0x6 << 13),	  // [15:13] 110=保留值
		e_gbectrl_test_mode_rsv3 = (0x7 << 13)	  // [15:13] 111=保留值
	} xbsp_gbectrl_test_mode_cfg_t;

	/**
	 * @brief 手动主从配置使能 (bit12)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_gbectrl_ms_man_conf_cfg_t
	 *        - \b e_gbectrl_ms_man_conf_auto    // 自动主从配置
	 *        - \b e_gbectrl_ms_man_conf_manual  // 手动主从配置
	 */
	typedef enum
	{
		e_gbectrl_ms_man_conf_auto = (0x0 << 12),  // [12] 自动配置
		e_gbectrl_ms_man_conf_manual = (0x1 << 12) // [12] 手动配置
	} xbsp_gbectrl_ms_man_conf_cfg_t;

	/**
	 * @brief 主从配置值 (bit11)
	 * @note 仅在手动配置模式下有效
	 * @param xbsp_gbectrl_ms_value_cfg_t
	 *        - \b e_gbectrl_ms_slave  // 手动配置为从模式
	 *        - \b e_gbectrl_ms_master // 手动配置为主模式
	 */
	typedef enum
	{
		e_gbectrl_ms_slave = (0x0 << 11), // [11] 从模式
		e_gbectrl_ms_master = (0x1 << 11) // [11] 主模式
	} xbsp_gbectrl_ms_value_cfg_t;

	/**
	 * @brief 端口类型配置 (bit10)
	 * @note 手动主从配置使能时忽略本设置
	 * @param xbsp_gbectrl_port_type_cfg_t
	 *        - \b e_gbectrl_port_single  // 单端口设备(SLAVE)
	 *        - \b e_gbectrl_port_multi   // 多端口设备(MASTER)
	 */
	typedef enum
	{
		e_gbectrl_port_single = (0x0 << 10), // [10] 单端口
		e_gbectrl_port_multi = (0x1 << 10)	 // [10] 多端口
	} xbsp_gbectrl_port_type_cfg_t;

	/**
	 * @brief 1000BASE-T全双工能力广告 (bit9)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_gbectrl_adv_1000fd_cfg_t
	 *        - \b e_gbectrl_adv_1000fd_disable  // 不广告全双工
	 *        - \b e_gbectrl_adv_1000fd_enable   // 广告全双工能力
	 */
	typedef enum
	{
		e_gbectrl_adv_1000fd_disable = (0x0 << 9), // [9] 不广告
		e_gbectrl_adv_1000fd_enable = (0x1 << 9)   // [9] 广告能力
	} xbsp_gbectrl_adv_1000fd_cfg_t;

	/**
	 * @brief 1000BASE-T半双工能力广告 (bit8)
	 * @note 修改需通过复位/重启协商/链路断开触发生效
	 * @param xbsp_gbectrl_adv_1000hd_cfg_t
	 *        - \b e_gbectrl_adv_1000hd_disable  // 不广告半双工
	 *        - \b e_gbectrl_adv_1000hd_enable   // 广告半双工能力
	 */
	typedef enum
	{
		e_gbectrl_adv_1000hd_disable = (0x0 << 8), // [8] 不广告
		e_gbectrl_adv_1000hd_enable = (0x1 << 8)   // [8] 广告能力
	} xbsp_gbectrl_adv_1000hd_cfg_t;

	//* XBSP_PHY_REG_GBESTAT

	/**
	 * @brief 1000BASE-T状态寄存器 (GBESTAT) 位定义 (Clause 40)
	 * @param xbsp_gbestat_mask_t
	 *        有效参数:
	 *        - \b e_gbestat_ms_fault_mask Master/Slave 配置故障 [15]
	 *        - \b e_gbestat_ms_master_mask 本地为主/从标志[14]
	 *        - \b e_gbestat_local_rcvr_ok_mask 本地接收器状态正常 [13]
	 *        - \b e_gbestat_remote_rcvr_ok_mask 远端接收器状态正常 [12]
	 *        - \b e_gbestat_1000base_t_fd_mask 支持1000BASE-T全双工 [11]
	 *        - \b e_gbestat_1000base_t_hd_mask 支持1000BASE-T半双工 [10]
	 *        - \b e_gbestat_idle_err_cnt_mask 空闲错误计数器(部分PHY实现)[7:0]
	 */
	typedef enum
	{
		// 高位字节 (MSB)
		e_gbestat_ms_fault_mask = (1 << 15),	   // bit 15: 配置故障
		e_gbestat_ms_master_mask = (1 << 14),	   // bit 14: 本地为主/从标志
		e_gbestat_local_rcvr_ok_mask = (1 << 13),  // bit 13: 本地接收器正常
		e_gbestat_remote_rcvr_ok_mask = (1 << 12), // bit 12: 远端接收器正常
		e_gbestat_1000base_t_fd_mask = (1 << 11),  // bit 11: 1000BASE-T 全双工能力
		e_gbestat_1000base_t_hd_mask = (1 << 10)   // bit 10: 1000BASE-T 半双工能力

		// R [9:8]

		// 低位字节 (LSB)
		// e_gbestat_idle_err_cnt_mask = (0xFF << 0) // bit 7:0: 空闲错误计数器(修正掩码)
	} xbsp_gbestat_mask_t;

	/**
	 * @brief Master/Slave配置故障状态 (bit15)
	 * @note 读取时自动清零
	 * @param xbsp_gbestat_ms_fault_cfg_t
	 *        - \b e_gbestat_ms_fault_normal     // 无配置故障
	 *        - \b e_gbestat_ms_fault_detected   // 检测到配置故障
	 */
	typedef enum
	{
		e_gbestat_ms_fault_normal = (0x0 << 15),  // [15] 无故障
		e_gbestat_ms_fault_detected = (0x1 << 15) // [15] 检测到故障
	} xbsp_gbestat_ms_fault_cfg_t;

	/**
	 * @brief 本地主从配置结果 (bit14)
	 * @param xbsp_gbestat_ms_resolution_cfg_t
	 *        - \b e_gbestat_ms_slave   // 本地解析为SLAVE
	 *        - \b e_gbestat_ms_master  // 本地解析为MASTER
	 */
	typedef enum
	{
		e_gbestat_ms_slave = (0x0 << 14), // [14] SLAVE模式
		e_gbestat_ms_master = (0x1 << 14) // [14] MASTER模式
	} xbsp_gbestat_ms_resolution_cfg_t;

	/**
	 * @brief 本地接收器状态 (bit13)
	 * @param xbsp_gbestat_local_rcvr_cfg_t
	 *        - \b e_gbestat_local_rcvr_fault  // 接收器异常
	 *        - \b e_gbestat_local_rcvr_ok     // 接收器正常
	 */
	typedef enum
	{
		e_gbestat_local_rcvr_fault = (0x0 << 13), // [13] 异常状态
		e_gbestat_local_rcvr_ok = (0x1 << 13)	  // [13] 正常状态
	} xbsp_gbestat_local_rcvr_cfg_t;

	/**
	 * @brief 远端接收器状态 (bit12)
	 * @param xbsp_gbestat_remote_rcvr_cfg_t
	 *        - \b e_gbestat_remote_rcvr_fault  // 远端接收器异常
	 *        - \b e_gbestat_remote_rcvr_ok     // 远端接收器正常
	 */
	typedef enum
	{
		e_gbestat_remote_rcvr_fault = (0x0 << 12), // [12] 异常状态
		e_gbestat_remote_rcvr_ok = (0x1 << 12)	   // [12] 正常状态
	} xbsp_gbestat_remote_rcvr_cfg_t;

	/**
	 * @brief 链路伙伴1000BASE-T全双工能力 (bit11)
	 * @param xbsp_gbestat_lp_1000fd_cfg_t
	 *        - \b e_gbestat_lp_1000fd_unsupported  // 不支持全双工
	 *        - \b e_gbestat_lp_1000fd_supported    // 支持全双工
	 */
	typedef enum
	{
		e_gbestat_lp_1000fd_unsupported = (0x0 << 11), // [11] 不支持
		e_gbestat_lp_1000fd_supported = (0x1 << 11)	   // [11] 支持
	} xbsp_gbestat_lp_1000fd_cfg_t;

	/**
	 * @brief 链路伙伴1000BASE-T半双工能力 (bit10)
	 * @param xbsp_gbestat_lp_1000hd_cfg_t
	 *        - \b e_gbestat_lp_1000hd_unsupported  // 不支持半双工
	 *        - \b e_gbestat_lp_1000hd_supported    // 支持半双工
	 */
	typedef enum
	{
		e_gbestat_lp_1000hd_unsupported = (0x0 << 10), // [10] 不支持
		e_gbestat_lp_1000hd_supported = (0x1 << 10)	   // [10] 支持
	} xbsp_gbestat_lp_1000hd_cfg_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	// mdio 写函数指针
	typedef anos_err_t (*xbsp_phy_mdio_read_fun_ptr)(uint8_t f_phyAddr, uint8_t f_regAddr, uint16_t *fr_regVal_ptr);
	// mdio 读函数指针
	typedef anos_err_t (*xbsp_phy_mdio_write_fun_ptr)(uint8_t f_phyAddr, uint8_t f_regAddr, uint16_t f_writeVal);
	// 毫秒延时函数指针
	typedef void (*xbsp_phy_delayms_fun_ptr)(uint32_t f_ms);

	/**
	 * @brief XBSP 物理层 控制描述符
	 * @param m_phyAddr PHY地址 (0-31)
	 * @param m_phyType PHY类型标识
	 *        有效参数:
	 *        - \b e_phyType_none 无类型
	 *        - \b e_phyType_ti 德州仪器
	 *        - \b e_phyType_realtek Realtek
	 *        - \b e_phyType_marvell 美满科技
	 * @param m_curPage 当前寄存器页
	 * @param m_mdioRead_fun mdio读取函数
	 * @param m_mdioWrite_fun mdio写入函数
	 * @param m_delayms_fun 毫秒延迟函数
	 */
	typedef struct
	{
		xbsp_phy_type_t m_phyType;
		uint8_t m_phyAddr;
		uint8_t m_curPage;
		xbsp_phy_mdio_read_fun_ptr m_mdioRead_fun;
		xbsp_phy_mdio_write_fun_ptr m_mdioWrite_fun;
		xbsp_phy_delayms_fun_ptr m_delayms_fun;

	} xbsp_phy_ctrld_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	//* 标准API接口

	extern anos_err_t xbsp_phy_init(xbsp_phy_ctrld_t *f_dev_ptr);
	extern anos_err_t xbsp_phy_soft_reset(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_timeOut);
	extern anos_err_t xbsp_phy_set_speed_duplex(xbsp_phy_ctrld_t *f_dev_ptr,
												uint16_t f_speed,
												anos_bool_t f_isFullDuplex);
	extern anos_err_t xbsp_phy_autoneg_enable(xbsp_phy_ctrld_t *f_dev_ptr,
											  uint16_t f_anar_advertise,
											  anos_bool_t is_adv1000fd,
											  anos_bool_t is_adv1000hd);
	extern anos_err_t xbsp_phy_get_link_status(xbsp_phy_ctrld_t *f_dev_ptr,
											   uint16_t *f_speed_ptr,
											   anos_bool_t *f_fullDuplex_ptr);
	extern anos_err_t xbsp_phy_enable_loopback(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_loopbackSpeed);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_PHYDEF_802_3_H_PROTECT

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
