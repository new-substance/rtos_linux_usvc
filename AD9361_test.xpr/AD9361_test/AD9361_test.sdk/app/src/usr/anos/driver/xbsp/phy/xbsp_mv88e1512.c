//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU					██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-04 15:10:14
 * File Name: xbsp_marvell_88e1512.c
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

/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_mv88e1512.h"
#include "xbsp_gmii2rgmii.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

/* 详细位信息解析 */
#define _MV88E1512_PRINT_BIT(reg, mask, desc, trueMsg, falseMsg) LOCAL_PRINTF("| %-18s | %-21s |\n\r", desc, \
																			  (reg & mask) ? (trueMsg) : (falseMsg))

	/**
	 * @brief 全局 PS PHY 控制描述符
	 * @note 在 Board ADRV9361-7035 对应 ETH0 + MV88E1512
	 */
	xbsp_phy_ctrld_t g_mv88e1512CtrdPS;

	/**
	 * @brief 全局 PL PHY 控制描述符
	 * @note 在 Board ADRV9361-7035 对应 ETH1 - PL RGMII + MV88E1512
	 */
	xbsp_phy_ctrld_t g_mv88e1512CtrdPL;

#define _MV88E1512_PAGE_DEFAULT(f_dev_ptr) _MV88E1512_PAGE0((f_dev_ptr))
#define _MV88E1512_PAGE0(f_dev_ptr) _xbsp_mv88e1512_set_page((f_dev_ptr), MV88E1512_PAGE_COPPER0)
#define _MV88E1512_PAGE1(f_dev_ptr) _xbsp_mv88e1512_set_page((f_dev_ptr), MV88E1512_PAGE_FIBER1)
#define _MV88E1512_PAGE2(f_dev_ptr) _xbsp_mv88e1512_set_page((f_dev_ptr), MV88E1512_PAGE_MAC2)
#define _MV88E1512_PAGE3(f_dev_ptr) _xbsp_mv88e1512_set_page((f_dev_ptr), MV88E1512_PAGE_MMD3)

	/*-------------------------------------------------------*\
					  Static Functions
	\*-------------------------------------------------------*/

	/**
	 * @brief 设置 88E1512 的寄存器页面(具有临界保护)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param page 目标页面(如 MV88E1512_PAGE_COPPER0)
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	static anos_err_t _xbsp_mv88e1512_set_page(xbsp_phy_ctrld_t *f_dev_ptr, uint8_t page)
	{
		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Set Page: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		anos_err_t r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_PAGE_ADDR, page);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Set page %d failed\n\r", page);
			_critical_sec_end();
			return ANOS_ERROR;
		}
		f_dev_ptr->m_curPage = page;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 初始化 Marvell 88E1512 PHY, 并不进行配置
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	static anos_err_t xbsp_mv88e1512_dev_init(xbsp_phy_ctrld_t *f_dev_ptr)
	{
		anos_err_t r;

		if (f_dev_ptr == ANOS_NULL ||
			f_dev_ptr->m_mdioWrite_fun == ANOS_NULL ||
			f_dev_ptr->m_mdioRead_fun == ANOS_NULL ||
			f_dev_ptr->m_delayms_fun == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: 88E1512 init: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		/* 调用 802.3 PHY 通用初始化 */
		r = xbsp_phy_init(f_dev_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: 88E1512 init: 802.3 PHY init Error\n\r");
			return ANOS_ERROR;
		}

		/* 检查 PHY 类型是否为 Marvell */
		if (f_dev_ptr->m_phyType != e_phyType_marvell)
		{
			LOCAL_PRINTF("ERR: 88E1512 init: PHY type mismatch\n\r");
			return ANOS_ERROR;
		}

		/* 设置页面为铜缆(默认模式) */
		r = _MV88E1512_PAGE0(f_dev_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: 88E1512 init: Set MV88E1512_PAGE_COPPER0 Error\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}

		/* 检查 PHY ID 以确认 88E1512 */
		uint16_t phy_id1, phy_id2;
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_PHYIDR1, &phy_id1);
		if (r != ANOS_EOK || phy_id1 != 0x0141) /* Marvell OUI: 0x01410C */
		{
			LOCAL_PRINTF("ERR: 88E1512 init: PHYIDR1 mismatch (expected 0x0141, got 0x%04X)\n\r", phy_id1);
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_PHYIDR2, &phy_id2);
		if (r != ANOS_EOK || (phy_id2 & 0xFFF0) != 0x0DD0) /* 88E1512: 0x0DDx */
		{
			LOCAL_PRINTF("ERR: 88E1512 init: PHYIDR2 mismatch (expected 0x0DDx, got 0x%04X)\n\r", phy_id2);
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}

		//* 切回铜缆配置界面
		r = _MV88E1512_PAGE_DEFAULT(f_dev_ptr);

		LOCAL_PRINTF("INF: MV88E1512 Dev Init: Success\n\r");
		return ANOS_EOK;
	}

	/*-------------------------------------------------------*\
					  Public Functions
	\*-------------------------------------------------------*/

	/**
	 * @brief XBSP 初始化 MV88E1512 PHY (内部带上电软复位)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_phyAddr 有效PHY地址
	 * @param f_readFun 寄存器读函数
	 * @param f_writeFun 寄存器写函数
	 * @param f_delayFun ms延时函数
	 * @return anos_err_t
	 * @note 适配于 Board ADRV9361-7035, 请在 emacps(g_eth0) 初始化后调用
	 */
	anos_err_t XBSP_MV88E1512_Init(xbsp_phy_ctrld_t *f_dev_ptr,
								   uint32_t f_phyAddr,
								   xbsp_phy_mdio_read_fun_ptr f_readFun,
								   xbsp_phy_mdio_write_fun_ptr f_writeFun,
								   xbsp_phy_delayms_fun_ptr f_delayFun)
	{
		anos_err_t r;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Init: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		if (f_phyAddr >= 32)
		{
			LOCAL_PRINTF("ERR: EMACPS_PHY_Cfg: Error Detect PHY\n\r");
			return ANOS_ERROR;
		}
		f_dev_ptr->m_phyType = e_phyType_none; // xbsp_mv88e1512_dev_init 内会赋值
		f_dev_ptr->m_phyAddr = f_phyAddr;
		f_dev_ptr->m_curPage = 0;
		f_dev_ptr->m_mdioRead_fun = f_readFun;
		f_dev_ptr->m_mdioWrite_fun = f_writeFun;
		f_dev_ptr->m_delayms_fun = f_delayFun;

		r = xbsp_mv88e1512_dev_init(f_dev_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Dev Init Error\n\r");
			return ANOS_ERROR;
		}
		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
		return ANOS_EOK;
	}
	/**
	 * @brief 配置LED功能模式
	 * @param f_dev_ptr PHY设备描述符
	 * @param led0_cfg LED0功能模式配置
	 * @param led1_cfg LED1功能模式配置
	 * @param led2_cfg LED2功能模式配置
	 */
	anos_err_t XBSP_MV88E1512_Set_Led_Func(xbsp_phy_ctrld_t *f_dev_ptr,
										   mv88e1512_led0_func_ctrl_cfg_t led0_cfg,
										   mv88e1512_led1_func_ctrl_cfg_t led1_cfg,
										   mv88e1512_led2_func_ctrl_cfg_t led2_cfg)
	{
		anos_err_t r;
		uint16_t original_val;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Set Led Func: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		// 读取当前寄存器值
		_MV88E1512_PAGE3(f_dev_ptr);
		f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_LED_FUNC_CTRL, &original_val);
		// 清除各LED功能位域
		original_val &= ~(e_led_func_led0_mask | e_led_func_led1_mask | e_led_func_led2_mask);
		// 合并新配置(保留高位保留位[15:12])
		original_val |= (led0_cfg | led1_cfg | led2_cfg);
		// 配置到LED功能控制寄存器(地址0x16)
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_LED_FUNC_CTRL, original_val);
		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);

		return r;
	}

	/**
	 * @brief 配置LED极性及混合百分比参数
	 * @param f_dev_ptr PHY设备描述符
	 * @param led0_pol LED0极性配置
	 * @param led1_pol LED1极性配置
	 * @param led2_pol LED2极性配置
	 * @param led0_mix LED0混合百分比配置(双色LED时建议<=50%)
	 * @param led1_mix LED1混合百分比配置(双色LED时建议<=50%)
	 */
	anos_err_t XBSP_MV88E1512_Set_Led_Polarity(xbsp_phy_ctrld_t *f_dev_ptr,
											   mv88e1512_led0_polarity_cfg_t led0_pol,
											   mv88e1512_led1_polarity_cfg_t led1_pol,
											   mv88e1512_led2_polarity_cfg_t led2_pol,
											   mv88e1512_led0_mix_percentage_cfg_t led0_mix,
											   mv88e1512_led1_mix_percentage_cfg_t led1_mix)
	{
		uint16_t original_val;
		anos_err_t r;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Set Led Polarity: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		// 先读取当前值
		_MV88E1512_PAGE3(f_dev_ptr);
		f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_LED_POLARITY, &original_val);
		// 清除待配置的bit区域
		original_val &= ~(e_led_pol_led0_mask |
						  e_led_pol_led1_mask |
						  e_led_pol_led2_mask |
						  e_led_pol_led0_percentage_mask |
						  e_led_pol_led1_percentage_mask);

		// 合并新配置
		original_val |= led0_pol | led1_pol | led2_pol | led0_mix | led1_mix;
		// 配置到极性控制寄存器(地址0x17)
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_LED_POLARITY, original_val);
		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);

		return r;
	}

	/**
	 * @brief 配置LED计时器参数
	 * @param f_dev_ptr PHY设备描述符
	 * @param f_stretch_cfg 脉冲拉伸配置
	 * @param f_blink_cfg 闪烁速率
	 * @param f_it_pol_cfg 中断极性(未实现中断功能)
	 * @param f_it_en_cfg 中断输出使能
	 * @param f_off_pulse_cfg 速度指示灯关闭周期
	 * @param f_on_pulse_cfg 速度指示灯开启周期
	 */
	anos_err_t XBSP_MV88E1512_Set_Led_Timer(xbsp_phy_ctrld_t *f_dev_ptr,
											mv88e1512_led_pulse_stretch_cfg_t f_stretch_cfg,
											mv88e1512_led_blink_rate_cfg_t f_blink_cfg,
											mv88e1512_led_it_polarity_cfg_t f_it_pol_cfg,
											anos_bool_t f_it_en_cfg,
											mv88e1512_led_off_pulse_period_cfg_t f_off_pulse_cfg,
											mv88e1512_led_on_pulse_period_cfg_t f_on_pulse_cfg)
	{
		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Set Led Timer: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		uint16_t reg_val = 0;
		anos_err_t r;

		_MV88E1512_PAGE3(f_dev_ptr);
		reg_val |= f_stretch_cfg;
		reg_val |= f_it_pol_cfg;
		reg_val |= f_blink_cfg;
		reg_val |= (f_it_en_cfg ? e_itEnable_mask : 0);
		reg_val |= f_off_pulse_cfg;
		reg_val |= f_on_pulse_cfg;
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, MV88E1512_REG_LED_TIM_CTRL, reg_val);
		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
		// 配置
		return (r);
	}

	/**
	 * @brief 启用或禁用 PHY 环回模式
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_loopbackSpeed 回环速度
	 * @return 当环回功能被激活时,从 MAC 传输到 PHY 的数据会在 PHY 内部进行
	 * 		环回,然后再发送回 MAC.启用环回时,链路会断开.环回速度由寄存器
	 * 		21_2 的第 6 位和第 13 位决定.
	 */
	anos_err_t xbsp_mv88e1512_enable_loopback(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_loopbackSpeed)
	{
		anos_err_t r;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Enable Loopback: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		_MV88E1512_PAGE0(f_dev_ptr);
		// 标准寄存器使用 回环模式 并配置速度(与拓展寄存器速度匹配)
		r = xbsp_phy_enable_loopback(f_dev_ptr, f_loopbackSpeed);

		// 配置拓展寄存器 回环模式 确定回环速度
		_MV88E1512_PAGE2(f_dev_ptr);
		uint16_t rgmii_timing_ctrl;
		r |= f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr,
									   MV88E1512_REG_RGMII_TIMING_CTRL,
									   &rgmii_timing_ctrl);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: mv88e1512 loopback: Read RGMII_TIMING_CTRL failed\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}
		// 先清除待配置位
		rgmii_timing_ctrl &= !(e_copper_loopback_mask | e_mac_speed_msb_mask | e_mac_speed_lsb_mask);

		rgmii_timing_ctrl |= e_bmcr_loopback_mask; /* 启用 PHY 环回 */
		switch (f_loopbackSpeed)
		{
		case XBSP_PHY_SPEED_1000: // 10
		{
			rgmii_timing_ctrl |= (e_mac_speed_msb_mask & (~e_mac_speed_lsb_mask));
			break;
		}
		case XBSP_PHY_SPEED_100: // 01
		{
			rgmii_timing_ctrl |= ((~e_mac_speed_msb_mask) & e_mac_speed_lsb_mask);
			break;
		}
		case XBSP_PHY_SPEED_10: // 00
		{
			rgmii_timing_ctrl &= (~(e_mac_speed_msb_mask | e_mac_speed_lsb_mask));
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: mv88e1512 loopback: No Such Speed!\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
			break;
		}
		}

		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr,
									   MV88E1512_REG_RGMII_TIMING_CTRL,
									   rgmii_timing_ctrl);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: mv88e1512 loopback: Write RGMII_TIMING_CTRL failed\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}

		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 等待链路实时Up
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_timeOut 超时时间 (默认800)
	 * @return anos_err_t
	 * @note 一般在无自动协商时使用
	 */
	anos_err_t xbsp_mv88e1512_wait_real_link_up(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_timeOut)
	{
		anos_err_t r;
		uint16_t copperSpecStatus_val;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Wait Real Link Up: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		/* 等待 */
		uint32_t timeout = f_timeOut;
		do
		{
			f_dev_ptr->m_delayms_fun(1);
			r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr,
										  MV88E1512_REG_COPPER_SPEC_STATUS,
										  &copperSpecStatus_val);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: Wait Real Link Up: Read BMCR Failed\n\r");
				return ANOS_ERROR;
			}
			timeout--;
		} while ((!(copperSpecStatus_val & e_copper_status1_copper_link_mask)) && timeout > 0);

		if (timeout == 0)
		{
			LOCAL_PRINTF("ERR: Wait Real Link Up: Timeout Waiting for Link Up\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 设置RGMII收发时钟延迟 (设置完成后需要软复位)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_isTxDelay
	 * @param f_isRxDelay
	 * @return anos_err_t
	 * @note 本函数内部不含软复位
	 */
	anos_err_t xbsp_mv88e1512_set_rgmii_delay(xbsp_phy_ctrld_t *f_dev_ptr,
											  anos_bool_t f_isTxDelay,
											  anos_bool_t f_isRxDelay)
	{
		anos_err_t r;
		uint16_t rgmii_timing_ctrl_val;

		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Set Rgmii Delay: Invalid parameters\n\r");
			return ANOS_ERROR;
		}
		_MV88E1512_PAGE2(f_dev_ptr);
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr,
									  MV88E1512_REG_RGMII_TIMING_CTRL,
									  &rgmii_timing_ctrl_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR:Set Rgmii Delay: Read REG_RGMII_TIMING_CTRL Failed\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}
		rgmii_timing_ctrl_val &= !(e_rgmii_tx_timing_mask | e_rgmii_rx_timing_mask);
		rgmii_timing_ctrl_val |= (f_isTxDelay ? e_rgmii_tx_timing_mask : 0);
		rgmii_timing_ctrl_val |= (f_isRxDelay ? e_rgmii_rx_timing_mask : 0);

		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr,
									   MV88E1512_REG_RGMII_TIMING_CTRL,
									   rgmii_timing_ctrl_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR:Set Rgmii Delay: Write REG_RGMII_TIMING_CTRL Failed\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}
		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 获取 88E1512 物理层速度
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @return r_speed
	 *        有效参数:
	 *        - \b XBSP_PHY_SPEED_10
	 *        - \b XBSP_PHY_SPEED_100
	 *        - \b XBSP_PHY_SPEED_1000
	 * @note 出现问题默认返回 XBSP_PHY_SPEED_10 速率
	 */

	uint32_t XBSP_MV88E1512_Get_Speed(xbsp_phy_ctrld_t *f_dev_ptr)
	{
		if (f_dev_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: mv88e1512 Get Speed: Invalid parameters\n\r");
			return ANOS_ERROR;
		}
		mv88e1512_copper_status1_speed_cfg_t r_speed = 0;
		uint8_t original_page = f_dev_ptr->m_curPage;
		uint16_t reg_values = 0;
		anos_err_t r;

		_MV88E1512_PAGE0(f_dev_ptr);
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr,
									  MV88E1512_REG_COPPER_SPEC_STATUS,
									  &reg_values);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR:Get Speed: Read MV88E1512_REG_COPPER_SPEC_STATUS Failed\n\r");
			_MV88E1512_PAGE_DEFAULT(f_dev_ptr);
			return ANOS_ERROR;
		}

		_MV88E1512_PAGE_DEFAULT(f_dev_ptr);

		switch (reg_values & e_copper_status1_speed_mask)
		{
		case e_copper_status1_speed_10mbps:
		{
			r_speed = XBSP_PHY_SPEED_10;
			break;
		}
		case e_copper_status1_speed_100mbps:
		{
			r_speed = XBSP_PHY_SPEED_100;
			break;
		}
		case e_copper_status1_speed_1000mbps:
		{
			r_speed = XBSP_PHY_SPEED_1000;
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: Get_Speed: No Such PHY Speed\n\r");

			return XBSP_PHY_SPEED_10;
			break;
		}
		}
		return (r_speed);
	}

	/**
	 * @brief 打印 Marvell 88E1512 PHY 芯片完整调试信息
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_isVerbose 是否显示详细寄存器信息
	 */
	void XBSP_MV88E1512_Dump(xbsp_phy_ctrld_t *f_dev_ptr, anos_bool_t f_isVerbose)
	{
		if (f_dev_ptr == ANOS_NULL || f_dev_ptr->m_mdioRead_fun == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: PHY Dump: Invalid parameters\n\r");
			return;
		}

		/* 保存原始页面 */
		uint8_t original_page = f_dev_ptr->m_curPage;
		anos_err_t ret = ANOS_EOK;

		/* 基本寄存器组 */
		uint16_t regs_std[] = {
			XBSP_PHY_REG_BMCR,
			XBSP_PHY_REG_BMSR,
			XBSP_PHY_REG_PHYIDR1,
			XBSP_PHY_REG_PHYIDR2,
			XBSP_PHY_REG_ANAR,
			XBSP_PHY_REG_ANLPAR,
			XBSP_PHY_REG_GBECTRL,
			XBSP_PHY_REG_GBESTAT};

		/* 扩展寄存器组 */
		struct
		{
			uint8_t page;
			uint8_t reg;
		} regs_ext[] = {
			{MV88E1512_PAGE_COPPER0, MV88E1512_REG_COPPER_SPEC_STATUS},
			{MV88E1512_PAGE_COPPER0, MV88E1512_REG_IT_ENABLE},
			{MV88E1512_PAGE_COPPER0, MV88E1512_REG_IT_STATUS},
			{MV88E1512_PAGE_MAC2, MV88E1512_REG_RGMII_TIMING_CTRL},
			{MV88E1512_PAGE_MMD3, MV88E1512_REG_LED_FUNC_CTRL},
			{MV88E1512_PAGE_MMD3, MV88E1512_REG_LED_POLARITY},
			{MV88E1512_PAGE_MMD3, MV88E1512_REG_LED_TIM_CTRL}};

		/* 读取所有寄存器值 */
		uint16_t reg_values[sizeof(regs_std) / sizeof(regs_std[0]) +
							sizeof(regs_ext) / sizeof(regs_ext[0])] = {0};

		/* 读取标准寄存器 */
		for (int i = 0; i < sizeof(regs_std) / sizeof(regs_std[0]); i++)
		{
			ret |= f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, regs_std[i], &reg_values[i]);
		}

		/* 读取扩展寄存器 */
		for (int i = 0; i < sizeof(regs_ext) / sizeof(regs_ext[0]); i++)
		{
			_xbsp_mv88e1512_set_page(f_dev_ptr, regs_ext[i].page);
			ret |= f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, regs_ext[i].reg,
											 &reg_values[sizeof(regs_std) / sizeof(regs_std[0]) + i]);
		}

		/* 恢复原始页面 */
		_xbsp_mv88e1512_set_page(f_dev_ptr, original_page);

		/* 基础信息表 */
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		LOCAL_PRINTF("| Register            | Value                 |\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		LOCAL_PRINTF("| BMCR (0x00)         | 0x%04X              |\n\r", reg_values[0]);
		LOCAL_PRINTF("| BMSR (0x01)         | 0x%04X              |\n\r", reg_values[1]);
		LOCAL_PRINTF("| PHYIDR1 (0x02)      | 0x%04X              |\n\r", reg_values[2]);
		LOCAL_PRINTF("| PHYIDR2 (0x03)      | 0x%04X              |\n\r", reg_values[3]);
		LOCAL_PRINTF("| ANAR (0x04)         | 0x%04X              |\n\r", reg_values[4]);
		LOCAL_PRINTF("| ANLPAR (0x05)       | 0x%04X              |\n\r", reg_values[5]);
		LOCAL_PRINTF("| GBECTRL (0x09)      | 0x%04X              |\n\r", reg_values[6]);
		LOCAL_PRINTF("| GBESTAT (0x0A)      | 0x%04X              |\n\r", reg_values[7]);
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		if (!f_isVerbose)
		{
			/* 仅输出铜缆特定状态寄存器解析 */
			uint16_t copper_status = reg_values[8];

			LOCAL_PRINTF("\n\rEMACPS PHY Copper Status (0x11) Detail:\n\r");
			LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
			const char *speed_2_str = "Unknown";
			switch (reg_values[8] & e_copper_status1_speed_mask)
			{
			case e_copper_status1_speed_10mbps:
				speed_2_str = "10M";
				break;
			case e_copper_status1_speed_100mbps:
				speed_2_str = "100M";
				break;
			case e_copper_status1_speed_1000mbps:
				speed_2_str = "1000M";
				break;
			}

			LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Speed", speed_2_str);
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_duplex_mask, "Duplex", "Full", "Half");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_page_received_mask, "Page Received", "Yes", "No");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_speed_duplex_resolved_mask, "Speed Resolved", "Yes", "No");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_copper_link_mask, "Real-time Link", "Up", "Down");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_transmit_pause_enabled_mask, "TX Pause", "Enabled", "Disabled");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_receive_pause_enabled_mask, "RX Pause", "Enabled", "Disabled");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_mdi_crossover_status_mask, "MDI Crossover", "MDIX", "MDI");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_copper_energy_detect_status_mask, "Energy Detect", "Sleep", "Active");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_global_link_status_mask, "Global Link", "Up", "Down");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_polarity_mask, "Polarity", "Reversed", "Normal");
			_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_jabber_mask, "Jabber Detect", "Yes", "No");
			LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

			return;
		}

		/* BMCR 详细解析 */
		LOCAL_PRINTF("\n\rBMCR (0x00) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_reset_mask, "Reset", "Active", "Inactive");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_loopback_mask, "Loopback", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_an_enable_mask, "Auto Negotiate", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_power_down_mask, "Power Down", "Active", "Inactive");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_isolate_mask, "Isolate", "Active", "Inactive");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_restart_an_mask, "Restart AN", "Active", "Inactive");
		_MV88E1512_PRINT_BIT(reg_values[0], e_bmcr_duplex_mode_mask, "Duplex", "Full", "Half");

		/* 速度解析 */
		const char *speed_str = "Unknown";
		switch (reg_values[0] & (e_bmcr_speed_sel_lsb_mask | e_bmcr_speed_sel_msb_mask))
		{
		case e_bmcr_speed_10mbps:
			speed_str = "10M";
			break;
		case e_bmcr_speed_100mbps:
			speed_str = "100M";
			break;
		case e_bmcr_speed_1000mbps:
			speed_str = "1000M";
			break;
		}
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Speed", speed_str);
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* BMSR 详细解析 */
		LOCAL_PRINTF("\n\rBMSR (0x01) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_100base_t4_mask, "100BASE-T4", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_100base_x_full_mask, "100BASE-FX FD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_100base_x_half_mask, "100BASE-FX HD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_10base_t_full_mask, "10BASE-T FD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_10base_t_half_mask, "10BASE-T HD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_an_complete_mask, "AN Complete", "Yes", "No");
		_MV88E1512_PRINT_BIT(reg_values[1], e_bmsr_link_status_mask, "Link Status", "Up", "Down");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* ANAR (Auto-Negotiation Advertisement Register) 解析 */
		LOCAL_PRINTF("\n\rANAR (0x04) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_next_page_mask, "Next Page", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_acknowledge_mask, "Acknowledge", "Received", "Not received");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_remote_fault_mask, "Remote Fault", "Detected", "Normal");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_asm_dir_mask, "Asym Pause Dir", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_pause_mask, "Pause", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_100base_t4_mask, "100BASE-T4", "Advertised", "Not advertised");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_100base_tx_fd_mask, "100BASE-TX FD", "Advertised", "Not advertised");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_100base_tx_hd_mask, "100BASE-TX HD", "Advertised", "Not advertised");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_10base_t_fd_mask, "10BASE-T FD", "Advertised", "Not advertised");
		_MV88E1512_PRINT_BIT(reg_values[4], e_anar_10base_t_hd_mask, "10BASE-T HD", "Advertised", "Not advertised");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* ANLPAR (Auto-Negotiation Link Partner Ability Register) 解析 */
		LOCAL_PRINTF("\n\rANLPAR (0x05) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_next_page_mask, "LP Next Page", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_acknowledge_mask, "LP Ack", "Received", "Not received");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_remote_fault_mask, "LP Remote Fault", "Detected", "Normal");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_asm_dir_mask, "LP Asym Dir", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_pause_mask, "LP Pause", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_100base_t4_mask, "LP 100BASE-T4", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_100base_tx_fd_mask, "LP 100BASE-TX FD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_100base_tx_hd_mask, "LP 100BASE-TX HD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_10base_t_fd_mask, "LP 10BASE-T FD", "Supported", "Not supported");
		_MV88E1512_PRINT_BIT(reg_values[5], e_anar_10base_t_hd_mask, "LP 10BASE-T HD", "Supported", "Not supported");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* GBECTRL (1000BASE-T Control Register) 详细解析 */
		LOCAL_PRINTF("\n\rGBECTRL (0x09) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		// 测试模式解析
		const char *test_mode_str = "Normal";
		switch (reg_values[6] & e_gbectrl_test_mode_mask)
		{
		case e_gbectrl_test_mode_1:
			test_mode_str = "Test Mode 1";
			break;
		case e_gbectrl_test_mode_2:
			test_mode_str = "Test Mode 2";
			break;
		case e_gbectrl_test_mode_3:
			test_mode_str = "Test Mode 3";
			break;
		case e_gbectrl_test_mode_4:
			test_mode_str = "Test Mode 4";
			break;
		}
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Test Mode", test_mode_str);

		_MV88E1512_PRINT_BIT(reg_values[6], e_gbectrl_ms_man_conf_mask, "Manual MS Config", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(reg_values[6], e_gbectrl_ms_value_mask, "MS Value", "Master", "Slave");
		_MV88E1512_PRINT_BIT(reg_values[6], e_gbectrl_port_type_mask, "Port Type", "Multi-port", "Single-port");
		_MV88E1512_PRINT_BIT(reg_values[6], e_gbectrl_adv_1000fd_mask, "Advertise 1000FD", "Yes", "No");
		_MV88E1512_PRINT_BIT(reg_values[6], e_gbectrl_adv_1000hd_mask, "Advertise 1000HD", "Yes", "No");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* GBESTAT (1000BASE-T Status Register) 详细解析 */
		LOCAL_PRINTF("\n\rGBESTAT (0x0A) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_ms_fault_mask, "MS Fault", "Detected", "Normal");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_ms_master_mask, "MS Resolution", "Master", "Slave");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_local_rcvr_ok_mask, "Local Receiver", "OK", "Fault");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_remote_rcvr_ok_mask, "Remote Receiver", "OK", "Fault");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_1000base_t_fd_mask, "LP 1000FD Cap", "Yes", "No");
		_MV88E1512_PRINT_BIT(reg_values[7], e_gbestat_1000base_t_hd_mask, "LP 1000HD Cap", "Yes", "No");

		// 空闲错误计数器(假设实现)
		// uint8_t idle_err = reg_values[7] & 0xFF;
		// LOCAL_PRINTF("| %-18s | %-21d |\n\r", "Idle Errors", idle_err);
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* 铜缆特定状态寄存器解析 */
		uint16_t copper_status = reg_values[8];

		LOCAL_PRINTF("\n\rCopper Status (0x11) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		const char *speed_2_str = "Unknown";
		switch (reg_values[8] & e_copper_status1_speed_mask)
		{
		case e_copper_status1_speed_10mbps:
			speed_2_str = "10M";
			break;
		case e_copper_status1_speed_100mbps:
			speed_2_str = "100M";
			break;
		case e_copper_status1_speed_1000mbps:
			speed_2_str = "1000M";
			break;
		}

		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Speed", speed_2_str);
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_duplex_mask, "Duplex", "Full", "Half");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_page_received_mask, "Page Received", "Yes", "No");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_speed_duplex_resolved_mask, "Speed Resolved", "Yes", "No");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_copper_link_mask, "Real-time Link", "Up", "Down");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_transmit_pause_enabled_mask, "TX Pause", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_receive_pause_enabled_mask, "RX Pause", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_mdi_crossover_status_mask, "MDI Crossover", "MDIX", "MDI");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_copper_energy_detect_status_mask, "Energy Detect", "Sleep", "Active");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_global_link_status_mask, "Global Link", "Up", "Down");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_polarity_mask, "Polarity", "Reversed", "Normal");
		_MV88E1512_PRINT_BIT(copper_status, e_copper_status1_jabber_mask, "Jabber Detect", "Yes", "No");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* Interrupt Enable Register (0x12) 详细解析 */
		uint16_t it_enable = reg_values[9];
		LOCAL_PRINTF("\n\rInterrupt Enable (0x12) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_auto_neg_error_mask, "AN Error", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_speed_changed_mask, "Speed Change", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_duplex_changed_mask, "Duplex Change", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_page_received_mask, "Page Received", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_auto_neg_completed_mask, "AN Complete", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_link_status_changed_mask, "Link Change", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_symbol_error_mask, "Symbol Error", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_false_carrier_mask, "False Carrier", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_mdi_crossover_changed_mask, "MDI Change", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_copper_energy_detect_mask, "Energy Detect", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_flp_exchange_complete_mask, "FLP Complete", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_polarity_changed_mask, "Polarity Change", "Enabled", "Disabled");
		_MV88E1512_PRINT_BIT(it_enable, e_it_enable_jabber_mask, "Jabber", "Enabled", "Disabled");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* Interrupt Status Register (0x13) 详细解析 */
		uint16_t it_status = reg_values[10];
		LOCAL_PRINTF("\n\rInterrupt Status (0x13) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_auto_neg_error_mask, "AN Error", "Active", "Inactive");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_speed_changed_mask, "Speed Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_duplex_changed_mask, "Duplex Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_page_received_mask, "Page Received", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_auto_neg_completed_mask, "AN Complete", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_link_status_changed_mask, "Link Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_symbol_error_mask, "Symbol Error", "Detected", "None");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_false_carrier_mask, "False Carrier", "Detected", "None");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_mdi_crossover_changed_mask, "MDI Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_copper_energy_detect_changed_mask, "Energy Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_flp_exchange_complete_mask, "FLP Complete", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_polarity_changed_mask, "Polarity Changed", "Yes", "No");
		_MV88E1512_PRINT_BIT(it_status, e_it_status_jabber_mask, "Jabber", "Detected", "None");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* RGMII Timing Control (0x15) 详细解析 */
		uint16_t rgmii_ctrl = reg_values[11];
		LOCAL_PRINTF("\n\rRGMII Timing Control (0x15) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		_MV88E1512_PRINT_BIT(rgmii_ctrl, e_copper_loopback_mask, "Copper Loopback", "Enabled", "Disabled");

		const char *mac_speed = "Unknown";
		switch (rgmii_ctrl & (e_mac_speed_lsb_mask | e_mac_speed_msb_mask))
		{
		case e_mac_speed_10mbps:
			mac_speed = "10M";
			break;
		case e_mac_speed_100mbps:
			mac_speed = "100M";
			break;
		case e_mac_speed_1000mbps:
			mac_speed = "1000M";
			break;
		}
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "MAC Speed", mac_speed);

		_MV88E1512_PRINT_BIT(rgmii_ctrl, e_rgmii_rx_timing_mask, "RX Timing", "Data Stable", "Data Transition");
		_MV88E1512_PRINT_BIT(rgmii_ctrl, e_rgmii_tx_timing_mask, "TX Timing", "Delayed", "No Delay");
		_MV88E1512_PRINT_BIT(rgmii_ctrl, e_block_carrier_ext_mask, "Block Carrier", "Enabled", "Disabled");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* LED Function Control (0x16) 详细解析 */
		uint16_t led_func = reg_values[12];
		LOCAL_PRINTF("\n\rLED Function Control (0x16) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		const char *led_modes[] = {
			"Link/Act", "Link+Blink Act", "Speed Ind", "Act Only",
			"Blink Act", "TX Activity", "Copper Link", "1000M Link",
			"Force Off", "Force On", "Hi-Z", "Force Blink",
			"Mode1", "Mode2", "Mode3", "Vendor"};

		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED0 Mode", led_modes[(led_func >> 0) & 0xF]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED1 Mode", led_modes[(led_func >> 4) & 0xF]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED2 Mode", led_modes[(led_func >> 8) & 0xF]);
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* LED Polarity Control (0x17) 详细解析 */
		uint16_t led_polarity = reg_values[13];
		LOCAL_PRINTF("\n\rLED Polarity Control (0x17) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		const char *polarities[] = {
			"Low Active", "High Active", "Low Tri-state", "High Tri-state"};

		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED0 Polarity", polarities[(led_polarity >> 0) & 0x3]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED1 Polarity", polarities[(led_polarity >> 2) & 0x3]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED2 Polarity", polarities[(led_polarity >> 4) & 0x3]);

		const char *mix_percent[] = {"0%", "12.5%", "25%", "37.5%", "50%", "62.5%", "75%", "87.5%", "100%"};
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED0 Mix", mix_percent[(led_polarity >> 8) & 0xF]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "LED1 Mix", mix_percent[(led_polarity >> 12) & 0xF]);
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* LED Timer Control (0x18) 详细解析 */
		uint16_t led_timer = reg_values[14];
		LOCAL_PRINTF("\n\rLED Timer Control (0x18) Detail:\n\r");
		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");
		const char *stretch[] = {
			"None", "21-42ms", "42-84ms", "84-170ms",
			"170-340ms", "340-670ms", "670ms-1.3s", "1.3-2.7s"};
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Pulse Stretch", stretch[(led_timer >> 12) & 0x7]);

		const char *blink[] = {"42ms", "84ms", "170ms", "340ms", "670ms"};
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Blink Rate", blink[(led_timer >> 8) & 0x7]);

		_MV88E1512_PRINT_BIT(led_timer, e_itPolarity_mask, "INT Polarity", "Active Low", "Active High");
		_MV88E1512_PRINT_BIT(led_timer, e_itEnable_mask, "INT Enable", "Enabled", "Disabled");

		const char *pulse[] = {"84ms", "170ms", "340ms", "670ms"};
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "Off Pulse", pulse[(led_timer >> 2) & 0x3]);
		LOCAL_PRINTF("| %-18s | %-21s |\n\r", "On Pulse", pulse[led_timer & 0x3]);

		LOCAL_PRINTF("+---------------------+-----------------------+\n\r");

		/* 错误处理 */
		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("\n\rWARNING: Some registers read failed!\n\r");
		}
	}

#ifdef __cplusplus
}
#endif // Compatible C++