//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-31 20:47:27
 * File Name: xbsp_gmii2rgmii.c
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

/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_gmii2rgmii.h"
#include "xemacps.h"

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

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static void _xbsp_g2r_delay(uint32_t f_delayms)
	{
		_critical_sec_start();
		uint64_t tmpVal = (XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ) / 800ULL;
		tmpVal = tmpVal * (uint64_t)f_delayms;
		if (tmpVal > UINT32_MAX)
		{
			LOCAL_PRINTF("ERR: mv88e1512_delay Overflow!\n\r");
			_critical_sec_end();
			return;
		}

		while (tmpVal > 0)
		{
			tmpVal--;
		}
		_critical_sec_end();
		return;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 配置核心控制寄存器 (0x10)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址
	 * @param f_isReset 是否复位核心
	 *        有效参数:
	 *        - \b ANOS_FALSE 正常运行
	 *        - \b ANOS_TRUE 复位
	 * @param f_speed 速度选择(10/100/1000 Mb/s)
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_configure_core_control(xbsp_emacps_devd_t *f_emacps_d_ptr,
											   uint8_t f_phyAddr,
											   uint8_t f_isReset,
											   xbsp_g2r_speed_t f_speed)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_emacps_d_ptr->m_phyCtrld_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_configure_core_control Invalid\n\r");
			return ANOS_ERROR;
		}

		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_configure_core_control Invalid PHY address\n\r");
			return ANOS_ERROR;
		}

		// 检查 f_isReset 参数
		if (f_isReset > 1)
		{
			LOCAL_PRINTF("ERR: g2r_configure_core_control Invalid reset value %u (0 or 1)\n\r", f_isReset);
			return ANOS_ERROR;
		}

		// 检查 f_speed 是否有效
		if (f_speed != e_g2r_speed_10mbps && f_speed != e_g2r_speed_100mbps && f_speed != e_g2r_speed_1000mbps)
		{
			LOCAL_PRINTF("ERR: g2r_configure_core_control Invalid speed value 0x%04x\n\r", f_speed);
			return ANOS_ERROR;
		}

		// 配置寄存器值
		uint32_t reg_value = 0;
		reg_value |= (f_isReset << 15); // Bit 15: Reset
		reg_value |= f_speed;			// Bit 13 和 Bit 6: Speed Selection

		XStatus r = XEmacPs_PhyWrite(f_emacps_d_ptr->m_emacpsInst_ptr,
									 f_phyAddr,
									 e_g2r_phy_reg_core_control,
									 reg_value);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_configure_core_control Error\n\r");
			return ANOS_ERROR;
		}

		// 如果复位,则等待自清零完成
		if (f_isReset)
		{
			_xbsp_g2r_delay(XBSP_G2R_PHY_DELAY_DEFAULT);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 读取核心控制寄存器 (0x10)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址
	 * @param f_value_ptr 读取到的寄存器值指针
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_read_core_control(xbsp_emacps_devd_t *f_emacps_d_ptr,
										  uint8_t f_phyAddr,
										  uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_core_control Invalid\n\r");
			return ANOS_ERROR;
		}

		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_core_control Invalid PHY address\n\r");
			return ANOS_ERROR;
		}

		XStatus r = XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr,
									f_phyAddr,
									e_g2r_phy_reg_core_control,
									f_value_ptr);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_read_core_control Error\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 配置外部PHY地址寄存器 (0x11)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址,用于标识GMII到RGMII核的MDIO操作目标
	 * @param f_extPhyId 外部PHY的ID(范围:0-31)
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_configure_phy_id(xbsp_emacps_devd_t *f_emacps_d_ptr,
										 uint8_t f_phyAddr,
										 uint8_t f_extPhyId)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_emacps_d_ptr->m_phyCtrld_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_configure_phy_id Invalid\n\r");
			return ANOS_ERROR;
		}

		// 检查 f_extPhyId 是否在有效范围内 (0-31)
		if (f_extPhyId > 0x1f)
		{
			LOCAL_PRINTF("ERR: g2r_configure_phy_id Invalid PHY ID %u (max 31)\n\r", f_extPhyId);
			return ANOS_ERROR;
		}

		// 检查 f_phyAddr 是否有效
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_configure_phy_id Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		// 配置寄存器值,只有低5位有效
		uint32_t reg_value = f_extPhyId & 0x1F; // 确保高位为0

		XStatus r = XEmacPs_PhyWrite(f_emacps_d_ptr->m_emacpsInst_ptr,
									 f_phyAddr,
									 e_g2r_phy_reg_phy_id,
									 reg_value);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_configure_phy_id Error\n\r");
			return ANOS_ERROR;
		}

		_xbsp_g2r_delay(XBSP_G2R_PHY_DELAY_DEFAULT); // 等待硬件同步

		return ANOS_EOK;
	}

	/**
	 * @brief 配置外部PHY状态寄存器ID (0x12)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param an_enable 自动协商监听使能选项
	 * @param an_complete_pos 自动协商完成位的位置
	 * @param status_reg_addr 外部PHY状态寄存器地址
	 * @return anos_err_t 操作状态(XST_SUCCESS 表示成功)
	 */
	anos_err_t xbsp_g2r_configure_status_id(xbsp_emacps_devd_t *f_emacps_d_ptr,
											uint8_t f_phyAddr,
											xbsp_g2r_an_monitor_t an_enable,
											uint8_t an_complete_pos,
											uint8_t status_reg_addr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || _xbsp_g2r_delay == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_configure_status_id Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_configure_status_id Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		uint32_t reg_value = 0;
		reg_value |= (an_enable << 15);		 // AN状态监听使能
		reg_value |= (an_complete_pos << 5); // AN Complete位位置
		reg_value |= status_reg_addr;		 // 状态寄存器地址

		XStatus r = XEmacPs_PhyWrite(f_emacps_d_ptr->m_emacpsInst_ptr,
									 f_phyAddr,
									 e_g2r_phy_reg_status_id,
									 reg_value);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_configure_status_id Error\n\r");
			return ANOS_ERROR;
		}
		_xbsp_g2r_delay(XBSP_G2R_PHY_DELAY_DEFAULT); // 等待硬件同步

		return ANOS_EOK;
	}

	/**
	 * @brief 读取外部PHY状态寄存器ID (0x12)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param f_value_ptr 读取到的寄存器指针
	 * @return anos_err_t 操作状态
	 */
	anos_err_t xbsp_g2r_read_status_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_status_id Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_status_id Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		return ((XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_status_id, f_value_ptr) == XST_SUCCESS)
					? ANOS_EOK
					: ANOS_ERROR);
	}

	/**
	 * @brief 读取外部PHY状态寄存器内容 (0x13)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param f_value_ptr 读取到的寄存器指针
	 * @return anos_err_t 操作状态
	 */
	anos_err_t xbsp_g2r_read_status_contents(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_status_contents Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_status_contents Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		return ((XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_status_contents, f_value_ptr) == XST_SUCCESS)
					? ANOS_EOK
					: ANOS_ERROR);
	}

	/**
	 * @brief 配置外部PHY速度位寄存器ID (0x14)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param speed_reg_addr 外部PHY速度寄存器地址
	 * @return anos_err_t 操作状态
	 */
	anos_err_t xbsp_g2r_configure_speed_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint8_t speed_reg_addr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || _xbsp_g2r_delay == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_id Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_id Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		uint32_t reg_value = speed_reg_addr; // 速度寄存器地址
		XStatus r = XEmacPs_PhyWrite(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_speed_id, reg_value);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_id Error\n\r");
			return ANOS_ERROR;
		}
		_xbsp_g2r_delay(XBSP_G2R_PHY_DELAY_DEFAULT); // 等待硬件同步

		return ANOS_EOK;
	}

	/**
	 * @brief 读取外部PHY速度位寄存器ID (0x14)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param f_value_ptr 读取到的寄存器指针
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_read_speed_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_id Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_id Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		return ((XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_speed_id, f_value_ptr) == XST_SUCCESS)
					? ANOS_EOK
					: ANOS_ERROR);
	}

	/**
	 * @brief 配置外部PHY速度位位置 (0x15)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param speed_10_pos 10 Mb/s速度位位置
	 * @param speed_100_pos 100 Mb/s速度位位置
	 * @param speed_1g_pos 1 Gb/s速度位位置
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_configure_speed_pos(xbsp_emacps_devd_t *f_emacps_d_ptr,
											uint8_t f_phyAddr,
											uint8_t speed_10_pos,
											uint8_t speed_100_pos,
											uint8_t speed_1g_pos)
	{
		if (f_emacps_d_ptr == ANOS_NULL || _xbsp_g2r_delay == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_pos Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_pos Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		uint32_t reg_value = 0;
		reg_value |= (speed_10_pos << 8);  // 10 Mb/s位位置
		reg_value |= (speed_100_pos << 4); // 100 Mb/s位位置
		reg_value |= speed_1g_pos;		   // 1 Gb/s位位置
		XStatus r = XEmacPs_PhyWrite(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_speed_pos, reg_value);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_configure_speed_pos Error\n\r");
			return ANOS_ERROR;
		}
		_xbsp_g2r_delay(XBSP_G2R_PHY_DELAY_DEFAULT); // 等待硬件同步

		return ANOS_EOK;
	}

	/**
	 * @brief 读取外部PHY速度位位置 (0x15)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param f_value_ptr 读取到的寄存器指针
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_read_speed_pos(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_pos Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_pos Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		return ((XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_speed_pos, f_value_ptr) == XST_SUCCESS)
					? ANOS_EOK
					: ANOS_ERROR);
	}

	/**
	 * @brief 读取外部PHY速度位寄存器内容 (0x16)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址 默认值:XBSP_G2R_PHY_ADDR
	 * @param f_value_ptr 读取到的寄存器指针
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t xbsp_g2r_read_speed_contents(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_contents Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_speed_contents Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		return ((XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_speed_contents, f_value_ptr) == XST_SUCCESS)
					? ANOS_EOK
					: ANOS_ERROR);
	}

	/**
	 * @brief 读取外部PHY地址寄存器 (0x11)
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址
	 * @param f_value_ptr 读取到的寄存器值指针
	 * @return anos_err_t 操作状态
	 */
	anos_err_t xbsp_g2r_read_phy_id(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr, uint32_t *f_value_ptr)
	{
		if (f_emacps_d_ptr == ANOS_NULL || f_value_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_read_phy_id Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_read_phy_id Invalid PHY address\n\r");
			return ANOS_ERROR;
		}
		XStatus r = XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr, f_phyAddr, e_g2r_phy_reg_phy_id, f_value_ptr);
		if (r != XST_SUCCESS)
		{
			LOCAL_PRINTF("ERR: g2r_read_phy_id Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 用户以太网1 GMII To RGMII 配置函数
	 * @param f_emacps_d_ptr ETH1 mac控制器
	 * @param f_phyAddr ETH1 mac 转接器地址
	 * @note 用于外部PHY (MV88E1512) 转接器 初始化
	 */
	anos_err_t XBSP_G2R_ETH1_MV88E1512_Config(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr)
	{
		if (f_emacps_d_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: G2R_ETH1_Config Invalid\n\r");
			return ANOS_ERROR;
		}
		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: G2R_ETH1_Config Invalid Addr\n\r");
			return ANOS_ERROR;
		}

		uint16_t tmpVal = 0xff;
		anos_err_t r = ANOS_EOK;
		uint32_t ix = 0;

		for (ix = 0; ix < 32; ix++)
		{
			uint16_t val = 0xff;
			XStatus r = XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr,
										ix,
										0x10,
										&val);

			LOCAL_PRINTF("DBG: G2R_ETH1_Config Debug 0x10[%d] = %d\n\r", ix, val);
		}

		xbsp_g2r_read_core_control(f_emacps_d_ptr, f_phyAddr, &tmpVal);
		if (tmpVal != 0x00)
		{
			LOCAL_PRINTF("CWR: G2R_ETH1_Config Core-Specific Control Register Init Error Val = %d\n\r", tmpVal);
		}

		r |= xbsp_g2r_configure_phy_id(f_emacps_d_ptr, f_phyAddr, 1);

		if (tmpVal != 1)
		{
			LOCAL_PRINTF("CWR: G2R_ETH1_Config PHY ID[%d] Not Match [%d]\n\r", tmpVal, 1);
		}
		r |= xbsp_g2r_configure_status_id(f_emacps_d_ptr, f_phyAddr, e_g2r_an_monitor_enable, 5, 1);
		r |= xbsp_g2r_configure_speed_id(f_emacps_d_ptr, f_phyAddr, 17);
		// r |= xbsp_g2r_configure_speed_pos(f_emacps_d_ptr, f_phyAddr, 2, 2, 2); //! 无法接管

		uint16_t speed = 0;
		switch (f_emacps_d_ptr->m_phySpeed)
		{
		case XBSP_EMACPS_PHY_SPEED_10:
		{
			speed = e_g2r_speed_10mbps;
			LOCAL_PRINTF("INF: G2R_ETH1_Config Speed = %s\n\r", "10mbps");
			break;
		}
		case XBSP_EMACPS_PHY_SPEED_100:
		{
			speed = e_g2r_speed_100mbps;
			LOCAL_PRINTF("INF: G2R_ETH1_Config Speed = %s\n\r", "100mbps");
			break;
		}
		case XBSP_EMACPS_PHY_SPEED_1000:
		{
			speed = e_g2r_speed_1000mbps;
			LOCAL_PRINTF("INF: G2R_ETH1_Config Speed = %s\n\r", "1000mbps");
			break;
		}

		default:
		{
			speed = e_g2r_speed_10mbps;
			LOCAL_PRINTF("ERR: G2R_ETH1_Config Speed Error\n\r");
			break;
		}
		}
		r |= xbsp_g2r_configure_core_control(f_emacps_d_ptr, f_phyAddr, ANOS_TRUE, speed);

		_xbsp_g2r_delay(200);

		for (ix = 0; ix < 32; ix++)
		{
			uint16_t val = 0xff;
			XStatus r = XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr,
										f_phyAddr,
										ix,
										&val);

			LOCAL_PRINTF("DBG: G2R_ETH1_Config Debug val[%d] = %d\n\r", ix, val);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 输出GMII到RGMII连接器的调试信息
	 * @param f_emacps_d_ptr 以太网控制器实例指针
	 * @param f_phyAddr PHY地址
	 * @return anos_err_t 操作状态(ANOS_EOK 表示成功,ANOS_ERROR 表示失败)
	 */
	anos_err_t XBSP_G2R_Dump(xbsp_emacps_devd_t *f_emacps_d_ptr, uint8_t f_phyAddr)
	{
		if (f_emacps_d_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: g2r_print_debug_info Invalid\n\r");
			return ANOS_ERROR;
		}

		if (xbsp_emacps_check_phy_addr(f_phyAddr) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: g2r_print_debug_info Invalid PHY address %u\n\r", f_phyAddr);
			return ANOS_ERROR;
		}

		uint32_t reg_value;
		anos_err_t ret;

		LOCAL_PRINTF("=== GMII to RGMII Debug Info ===\n\r");
		LOCAL_PRINTF("PHY Address: %u\n\r", f_phyAddr);

		// 读取并解析 0x10: Core-Specific Control Register
		ret = xbsp_g2r_read_core_control(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			uint8_t reset = (reg_value >> 15) & 0x1;
			uint8_t speed_msb = (reg_value >> 6) & 0x1;
			uint8_t speed_lsb = (reg_value >> 13) & 0x1;
			LOCAL_PRINTF("0x10 Core Control: 0x%04x\n\r", reg_value);
			LOCAL_PRINTF("  Reset: %u\n\r", reset);
			LOCAL_PRINTF("  Speed Selection: ");
			if (speed_msb == 1 && speed_lsb == 0)
				LOCAL_PRINTF("1000 Mb/s\n\r");
			else if (speed_msb == 0 && speed_lsb == 1)
				LOCAL_PRINTF("100 Mb/s\n\r");
			else if (speed_msb == 0 && speed_lsb == 0)
				LOCAL_PRINTF("10 Mb/s\n\r");
			else
				LOCAL_PRINTF("Reserved\n\r");
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x10\n\r");
		}

		// 读取并解析 0x11: External PHY Address
		ret = xbsp_g2r_read_phy_id(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			uint8_t ext_phy_id = reg_value & 0x1F;
			LOCAL_PRINTF("0x11 External PHY ID: 0x%04x\n\r", reg_value);
			LOCAL_PRINTF("  External PHY Address: %u\n\r", ext_phy_id);
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x11\n\r");
		}

		// 读取并解析 0x12: Status Register ID
		ret = xbsp_g2r_read_status_id(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			uint8_t an_enable = (reg_value >> 15) & 0x1;
			uint8_t an_complete_pos = (reg_value >> 5) & 0xF;
			uint8_t status_reg_addr = reg_value & 0x1F;
			LOCAL_PRINTF("0x12 Status ID: 0x%04x\n\r", reg_value);
			LOCAL_PRINTF("  AN Monitor Enable: %u\n\r", an_enable);
			LOCAL_PRINTF("  AN Complete Position: %u\n\r", an_complete_pos);
			LOCAL_PRINTF("  Status Register Address: %u\n\r", status_reg_addr);
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x12\n\r");
		}

		// 读取并解析 0x13: Status Register Contents
		ret = xbsp_g2r_read_status_contents(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("0x13 Status Contents: 0x%04x\n\r", reg_value);
			// 可根据外部 PHY(如 MV88E1512)手册解析具体位
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x13\n\r");
		}

		// 读取并解析 0x14: Speed Register ID
		ret = xbsp_g2r_read_speed_id(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			uint8_t speed_reg_addr = reg_value & 0x1F;
			LOCAL_PRINTF("0x14 Speed ID: 0x%04x\n\r", reg_value);
			LOCAL_PRINTF("  Speed Register Address: %u\n\r", speed_reg_addr);
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x14\n\r");
		}

		// 读取并解析 0x15: Speed Bit Positions
		ret = xbsp_g2r_read_speed_pos(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			uint8_t speed_10_pos = (reg_value >> 8) & 0xF;
			uint8_t speed_100_pos = (reg_value >> 4) & 0xF;
			uint8_t speed_1g_pos = reg_value & 0xF;
			LOCAL_PRINTF("0x15 Speed Positions: 0x%04x\n\r", reg_value);
			LOCAL_PRINTF("  10 Mb/s Position: %u\n\r", speed_10_pos);
			LOCAL_PRINTF("  100 Mb/s Position: %u\n\r", speed_100_pos);
			LOCAL_PRINTF("  1000 Mb/s Position: %u\n\r", speed_1g_pos);
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x15\n\r");
		}

		// 读取并解析 0x16: Speed Register Contents
		ret = xbsp_g2r_read_speed_contents(f_emacps_d_ptr, f_phyAddr, &reg_value);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("0x16 Speed Contents: 0x%04x\n\r", reg_value);
			// 可根据外部 PHY(如 MV88E1512)手册解析具体速度
		}
		else
		{
			LOCAL_PRINTF("ERR: Failed to read 0x16\n\r");
		}

		LOCAL_PRINTF("===============================\n\r");

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
