//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-04 16:51:13
 * File Name: xbsp_phy_802_3.c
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
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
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

	/* 局部函数声明 */
	static anos_err_t xbsp_phy_wait_autoneg_complete(xbsp_phy_ctrld_t *f_dev_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化 PHY 设备
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @return anos_err_t
	 * @note 本函数内部存在软复位
	 */
	anos_err_t xbsp_phy_init(xbsp_phy_ctrld_t *f_dev_ptr)
	{
		if (f_dev_ptr == NULL || f_dev_ptr->m_mdioRead_fun == NULL ||
			f_dev_ptr->m_mdioWrite_fun == NULL || f_dev_ptr->m_delayms_fun == NULL)
		{
			LOCAL_PRINTF("ERR: PHY init: Invalid parameters\n\r");
			return ANOS_ERROR;
		}

		/* 检查 PHY 地址是否有效 (0-31) */
		if (f_dev_ptr->m_phyAddr > 31)
		{
			LOCAL_PRINTF("ERR: PHY init: Invalid PHY address %d\n\r", f_dev_ptr->m_phyAddr);
			return ANOS_ERROR;
		}

		/* 执行软复位 */
		anos_err_t r = xbsp_phy_soft_reset(f_dev_ptr, 100);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY init: Soft reset failed\n\r");
			return ANOS_ERROR;
		}

		/* 等待复位完成(保险起见) */
		f_dev_ptr->m_delayms_fun(1);

		/* 设置默认页面为 0(标准寄存器页面) */
		f_dev_ptr->m_curPage = 0;

		/* 检查 PHY 是否响应(读取 PHYIDR1 和 PHYIDR2 以确认设备存在) */
		uint16_t phy_id1, phy_id2;
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_PHYIDR1, &phy_id1);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY init: Failed to read PHYIDR1\n\r");
			return ANOS_ERROR;
		}
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_PHYIDR2, &phy_id2);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY init: Failed to read PHYIDR2\n\r");
			return ANOS_ERROR;
		}
		if ((phy_id1 == 0xFFFF && phy_id2 == 0xFFFF) || (phy_id1 == 0x0000 && phy_id2 == 0x0000))
		{
			LOCAL_PRINTF("ERR: PHY init: Invalid PHY ID (all 0s or all 1s)\n\r");
			return ANOS_ERROR;
		}

		/* 控制器解析厂商 */
		if (phy_id1 == 0x0141)
		{
			f_dev_ptr->m_phyType = e_phyType_marvell;
			LOCAL_PRINTF("INF: Marvell PHY Detected\n\r");
		}
		else if (phy_id1 == 0x2000)
		{
			f_dev_ptr->m_phyType = e_phyType_ti;
			LOCAL_PRINTF("INF: TI PHY Detected\n\r");
		}
		else if (phy_id1 == 0x001C)
		{
			f_dev_ptr->m_phyType = e_phyType_realtek;
			LOCAL_PRINTF("INF: Realtek PHY Detected\n\r");
		}
		else
		{
			LOCAL_PRINTF("ERR: Unknow PHY! ID1=0x%04X, ID2=0x%04X\n\r", phy_id1, phy_id2);
		}

		/* PHY 初始化完成 */
		LOCAL_PRINTF("INF: PHY Universal Init OK, PHY ID = 0x%04X%04X\n\r", phy_id1, phy_id2);
		return ANOS_EOK;
	}

	/**
	 * @brief 执行 PHY 软复位
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_timeOut 超时时间 (测试时建议100)
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	anos_err_t xbsp_phy_soft_reset(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_timeOut)
	{
		uint16_t bmcr_val;
		anos_err_t r;

		if (f_dev_ptr == NULL || f_dev_ptr->m_mdioWrite_fun == NULL)
		{
			return ANOS_ERROR;
		}

		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, &bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY soft reset: Read BMCR failed\n\r");
			return ANOS_ERROR;
		}
		/* 写入 BMCR 寄存器,置位复位位 */
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, (e_bmcr_reset_mask | bmcr_val));
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY soft reset: Write BMCR failed\n\r");
			return ANOS_ERROR;
		}

		/* 等待复位完成(读取 BMCR,检查复位位是否清零) */
		uint32_t timeout = f_timeOut; /* 超时 100ms */
		do
		{
			f_dev_ptr->m_delayms_fun(1);
			r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, &bmcr_val);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: PHY soft reset: Read BMCR failed\n\r");
				return ANOS_ERROR;
			}
			timeout--;
		} while ((bmcr_val & e_bmcr_reset_mask) && timeout > 0);

		if (timeout == 0)
		{
			LOCAL_PRINTF("ERR: PHY soft reset: Timeout waiting for reset completion\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 设置 PHY 速度和双工模式(此函数会禁用自动协商)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_speed 速度(10, 100, 1000 Mbps)
	 * @param f_isFullDuplex 是否全双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	anos_err_t xbsp_phy_set_speed_duplex(xbsp_phy_ctrld_t *f_dev_ptr,
										 uint16_t f_speed,
										 anos_bool_t f_isFullDuplex)
	{
		if (f_dev_ptr == NULL || f_dev_ptr->m_mdioWrite_fun == NULL || f_dev_ptr->m_mdioRead_fun == NULL)
		{
			return ANOS_ERROR;
		}

		anos_err_t r;

		/* 读取 BMSR 准备检查是否支持 1000 Mbps */
		uint16_t bmsr_val;
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMSR, &bmsr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY set speed: Read BMSR failed\n\r");
			return ANOS_ERROR;
		}

		// 先清除待配置位
		uint16_t bmcr_val = 0;
		bmcr_val &= !(e_bmcr_duplex_mode_mask | e_bmcr_speed_sel_msb_mask | e_bmcr_speed_sel_lsb_mask);

		/* 设置速度 */
		switch (f_speed)
		{
		case XBSP_PHY_SPEED_10:
			bmcr_val |= 0; /* 10 Mbps */
			break;
		case XBSP_PHY_SPEED_100:
			bmcr_val |= e_bmcr_speed_sel_lsb_mask; /* 100 Mbps */
			break;
		case XBSP_PHY_SPEED_1000:
			if (!(bmsr_val & e_bmsr_ext_capability_mask)) /* 检查是否支持扩展能力(1000 Mbps) */
			{
				LOCAL_PRINTF("ERR: PHY set speed: 1000 Mbps not supported by this PHY\n\r");
				return ANOS_ERROR;
			}
			bmcr_val |= e_bmcr_speed_sel_msb_mask; /* 1000 Mbps */
			/* 注意: 1000 Mbps 需要通过 GBECTRL 设置,BMCR 的 bit 13,6 不直接支持 */
			break;
		default:
			LOCAL_PRINTF("ERR: PHY set speed: Unsupported speed %d\n\r", f_speed);
			return ANOS_ERROR;
		}

		/* 设置双工模式 */
		if (f_isFullDuplex == ANOS_TRUE)
		{
			bmcr_val |= e_bmcr_duplex_mode_mask;
		}

		/* 禁用自动协商 */
		bmcr_val &= ~e_bmcr_an_enable_mask;

		/* 写入 BMCR 并 */
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY set speed: Write BMCR failed\n\r");
			return ANOS_ERROR;
		}

		/* 如果设置 1000 Mbps,需要配置 GBECTRL */
		if (f_speed == XBSP_PHY_SPEED_1000)
		{
			uint16_t gbectrl_val = ((f_isFullDuplex == ANOS_TRUE) ? e_gbectrl_adv_1000fd_mask : e_gbectrl_adv_1000hd_mask);
			r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_GBECTRL, gbectrl_val);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: PHY set speed: Write GBECTRL failed\n\r");
				return ANOS_ERROR;
			}
		}

		LOCAL_PRINTF("INF: PHY Set Speed/Duplex Success\n\r");

		return ANOS_EOK;
	}

	/**
	 * @brief 启用 PHY 自动协商并设置通告能力(修复版)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_anar_advertise ANAR 通告能力(xbsp_anar_mask_t 的组合,用于 10/100M 能力)
	 * @param is_adv1000fd 是否通告 1000M 全双工
	 * @param is_adv1000hd 是否通告 1000M 半双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	anos_err_t xbsp_phy_autoneg_enable(xbsp_phy_ctrld_t *f_dev_ptr,
									   uint16_t f_anar_advertise,
									   anos_bool_t is_adv1000fd,
									   anos_bool_t is_adv1000hd)
	{
		if (f_dev_ptr == NULL ||
			f_dev_ptr->m_mdioWrite_fun == NULL ||
			f_dev_ptr->m_mdioRead_fun == NULL)
		{
			return ANOS_ERROR;
		}

		anos_err_t r;

		/* 1. 检查 PHY 是否支持自动协商 */
		uint16_t bmsr_val;
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMSR, &bmsr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Read BMSR failed\n\r");
			return ANOS_ERROR;
		}
		if (!(bmsr_val & e_bmsr_an_capable_mask))
		{
			LOCAL_PRINTF("ERR: Auto-negotiation not supported\n\r");
			return ANOS_ERROR;
		}

		/* 2. 配置 ANAR (10/100M 能力) */
		uint16_t anar_val = f_anar_advertise & ( // 明确允许的位
												   e_anar_100base_t4_mask |
												   e_anar_100base_tx_fd_mask |
												   e_anar_100base_tx_hd_mask |
												   e_anar_10base_t_fd_mask |
												   e_anar_10base_t_hd_mask |
												   e_anar_pause_mask |
												   e_anar_asm_dir_mask);

		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_ANAR, anar_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Write ANAR failed\n\r");
			return ANOS_ERROR;
		}

		/* 3. 配置 GBECTRL (1000M 能力) */
		if (is_adv1000fd || is_adv1000hd)
		{
			/* 检查是否支持 1000M */
			if (!(bmsr_val & e_bmsr_ext_capability_mask))
			{
				LOCAL_PRINTF("ERR: 1000M not supported\n\r");
				return ANOS_ERROR;
			}

			uint16_t gbectrl_val = 0;
			if (is_adv1000fd)
				gbectrl_val |= e_gbectrl_adv_1000fd_mask;
			if (is_adv1000hd)
				gbectrl_val |= e_gbectrl_adv_1000hd_mask;

			r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_GBECTRL, gbectrl_val);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: Write GBECTRL failed\n\r");
				return ANOS_ERROR;
			}
		}

		/* 4. 启用自动协商并重启进程 */
		uint16_t bmcr_val = e_bmcr_an_enable_mask | e_bmcr_restart_an_mask;
		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Write BMCR failed\n\r");
			return ANOS_ERROR;
		}

		/* 5. 等待自动协商完成 */
		r = xbsp_phy_wait_autoneg_complete(f_dev_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY Wait Autoneg Failed\n\r");
			return ANOS_ERROR;
		}

		LOCAL_PRINTF("INF: PHY Autoneg Success\n\r");
		return ANOS_EOK;
	}

	/**
	 * @brief 获取 PHY 链接状态
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_speed_ptr 返回当前速度(10/100/1000 Mbps)
	 * @param f_fullDuplex_ptr 返回是否全双工
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	anos_err_t xbsp_phy_get_link_status(xbsp_phy_ctrld_t *f_dev_ptr,
										uint16_t *f_speed_ptr,
										anos_bool_t *f_fullDuplex_ptr)
	{
		if (f_dev_ptr == NULL || f_dev_ptr->m_mdioRead_fun == NULL || f_speed_ptr == NULL || f_fullDuplex_ptr == NULL)
		{
			return ANOS_ERROR;
		}

		/* 读取 BMSR 检查链接状态 */
		uint16_t bmsr_val;
		anos_err_t r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMSR, &bmsr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY link status: Read BMSR failed\n\r");
			return ANOS_ERROR;
		}

		if (!(bmsr_val & e_bmsr_link_status_mask))
		{
			*f_speed_ptr = 0; /* 无链接 */
			*f_fullDuplex_ptr = ANOS_FALSE;
			return ANOS_EOK;
		}

		/* 读取 BMCR 获取当前配置 */
		uint16_t bmcr_val;
		r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, &bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY link status: Read BMCR failed\n\r");
			return ANOS_ERROR;
		}

		/* 如果自动协商启用,则从 ANLPAR 或 GBESTAT 获取速度和双工信息 */
		if (bmcr_val & e_bmcr_an_enable_mask)
		{
			uint16_t anlpar_val;
			r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_ANLPAR, &anlpar_val);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: PHY link status: Read ANLPAR failed\n\r");
				return ANOS_ERROR;
			}
			if (anlpar_val & e_anar_100base_tx_fd_mask)
			{
				*f_speed_ptr = 100;
				*f_fullDuplex_ptr = ANOS_TRUE;
			}
			else if (anlpar_val & e_anar_100base_tx_hd_mask)
			{
				*f_speed_ptr = 100;
				*f_fullDuplex_ptr = ANOS_FALSE;
			}
			else if (anlpar_val & e_anar_10base_t_fd_mask)
			{
				*f_speed_ptr = 10;
				*f_fullDuplex_ptr = ANOS_TRUE;
			}
			else if (anlpar_val & e_anar_10base_t_hd_mask)
			{
				*f_speed_ptr = 10;
				*f_fullDuplex_ptr = ANOS_FALSE;
			}
			else
			{
				/* 检查 1000 Mbps */
				uint16_t gbestat_val;
				r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_GBESTAT, &gbestat_val);
				if (r != ANOS_EOK)
				{
					LOCAL_PRINTF("ERR: PHY link status: Read GBESTAT failed\n\r");
					return ANOS_ERROR;
				}
				if (gbestat_val & e_gbestat_1000base_t_fd_mask)
				{
					*f_speed_ptr = 1000;
					*f_fullDuplex_ptr = ANOS_TRUE;
				}
				else if (gbestat_val & e_gbestat_1000base_t_hd_mask)
				{
					*f_speed_ptr = 1000;
					*f_fullDuplex_ptr = ANOS_FALSE;
				}
				else
				{
					*f_speed_ptr = 0; /* 未知状态 */
					*f_fullDuplex_ptr = ANOS_FALSE;
				}
			}
		}
		else
		{
			/* 手动配置模式 */
			if (bmcr_val & e_bmcr_speed_sel_msb_mask)
			{
				if (bmcr_val & e_bmcr_speed_sel_lsb_mask)
				{
					/* 检查 GBESTAT 确认 1000 Mbps */
					uint16_t gbestat_val;
					r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_GBESTAT, &gbestat_val);
					if (r == ANOS_EOK && (gbestat_val & (1 << 11) || gbestat_val & (1 << 10)))
					{
						*f_speed_ptr = 1000;
						*f_fullDuplex_ptr = (gbestat_val & (1 << 11)) ? ANOS_TRUE : ANOS_FALSE;
					}
					else
					{
						*f_speed_ptr = 0; /* 未协商成功 */
						*f_fullDuplex_ptr = ANOS_FALSE;
					}
				}
				else
				{
					*f_speed_ptr = 100; /* 10 = 100 Mbps */
				}
			}
			else if (bmcr_val & e_bmcr_speed_sel_lsb_mask)
			{
				*f_speed_ptr = 10; /* 01 = 10 Mbps */
			}
			else
			{
				*f_speed_ptr = 0; /* 00 = 未定义 */
			}
			*f_fullDuplex_ptr = (bmcr_val & e_bmcr_duplex_mode_mask) ? ANOS_TRUE : ANOS_FALSE;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 启用或禁用 PHY 环回模式
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @param f_loopbackSpeed 回环速度
	 * @return ANOS_EOK 表示成功,ANOS_ERROR 表示失败
	 */
	anos_err_t xbsp_phy_enable_loopback(xbsp_phy_ctrld_t *f_dev_ptr, uint32_t f_loopbackSpeed)
	{
		if (f_dev_ptr == NULL || f_dev_ptr->m_mdioRead_fun == NULL || f_dev_ptr->m_mdioWrite_fun == NULL)
		{
			return ANOS_ERROR;
		}

		uint16_t bmcr_val;
		anos_err_t r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, &bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY loopback: Read BMCR failed\n\r");
			return ANOS_ERROR;
		}
		// 先清除待配置位
		bmcr_val &= !(e_bmcr_loopback_mask | e_bmcr_speed_sel_msb_mask | e_bmcr_speed_sel_lsb_mask);

		bmcr_val |= e_bmcr_loopback_mask; /* 启用 PHY 环回 */
		switch (f_loopbackSpeed)
		{
		case XBSP_PHY_SPEED_1000: // 10
		{
			bmcr_val |= (e_bmcr_speed_sel_msb_mask & (~e_bmcr_speed_sel_lsb_mask));
			break;
		}
		case XBSP_PHY_SPEED_100: // 01
		{
			bmcr_val |= ((~e_bmcr_speed_sel_msb_mask) & e_bmcr_speed_sel_lsb_mask);
			break;
		}
		case XBSP_PHY_SPEED_10: // 00
		{
			bmcr_val &= (~(e_bmcr_speed_sel_msb_mask | e_bmcr_speed_sel_lsb_mask));
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: PHY loopback: No Such Speed!\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		r = f_dev_ptr->m_mdioWrite_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMCR, bmcr_val);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: PHY loopback: Write BMCR failed\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 等待自动协商完成(内部函数)
	 * @param f_dev_ptr PHY 控制描述符指针
	 * @return ANOS_EOK 表示成功,其他表示失败
	 */
	static anos_err_t xbsp_phy_wait_autoneg_complete(xbsp_phy_ctrld_t *f_dev_ptr)
	{
		uint16_t bmsr_val;
		uint32_t timeout = 2000; /* 5秒超时 */
		do
		{
			f_dev_ptr->m_delayms_fun(1);
			anos_err_t r = f_dev_ptr->m_mdioRead_fun(f_dev_ptr->m_phyAddr, XBSP_PHY_REG_BMSR, &bmsr_val);
			if (r != ANOS_EOK)
			{
				return r;
			}
			timeout -= 1;
		} while (!(bmsr_val & e_bmsr_an_complete_mask) && timeout > 0);

		// LOCAL_PRINTF("timeout = %d\n\r",timeout);
		return (timeout > 0) ? ANOS_EOK : ANOS_ERROR;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
