//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-13 15:02:04
 * File Name: xbsp_emacps.c
 * Module Name: xbsp eth net ps driver
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-13
 * ------------------
 * Description:
 * xbsp以太网驱动
 * 注意:
 * 1. 本驱动(时间原因)目前仅支持 gem_version = 2 的以太网设备,如果需要更改则要
 * 	修改对应寄存器
 * 2. 仅完备支持ETH0设备,如果想支持ETH1自己写代码
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
            Include
\*---------------------------*/
#include "anosmp.h"
#include "xil_mmu.h"
#include "xbsp_emacps.h"
#include "xbsp_scutimer.h"
#include "xbsp_mv88e1512.h"
#include "anostime.h"
#include "anoslist.h"
#include "anoscore.h"
#include "anosqueue.h"
#include "anospktgen.h"
#include "xbsp_gmii2rgmii.h"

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

    /**
     * @brief 以太网0设备 - 对应 netdev id = 1
     */
    XEmacPs g_eth0;

    /**
     * @brief ETH0 本机MAC地址(Addr1)
     */
    const uint8_t const g_eth0_macAddr[XEMACPS_MAC_ADDR_SIZE] = ANOS_DEVICE_ETH0_MAC_ADDR;

    /**
     * @brief 以太网0 EMAC设备描述符 - 对应 netdev id = 1
     */
    xbsp_emacps_devd_t g_eth0_emac_devd;

    /**
     * @brief 以太网1设备 - 对应 netdev id = 2
     */
    XEmacPs g_eth1;

    /**
     * @brief ETH1 本机MAC地址(Addr1)
     */
    const uint8_t const g_eth1_macAddr[XEMACPS_MAC_ADDR_SIZE] = ANOS_DEVICE_ETH1_MAC_ADDR;

    /**
     * @brief 以太网1 EMAC设备描述符 - 对应 netdev id = 2
     */
    xbsp_emacps_devd_t g_eth1_emac_devd;

    /**
     * @brief 以太网0等待发送队列
     * @note anos_queue_eth_wait_trans_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_trans, g_eth0_txWaitTransQ, g_eth0_txWaitTransQ_ptr);
    /**
     * @brief 以太网0等待发送完成队列
     * @note anos_queue_eth_wait_done_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_done, g_eth0_txWaitDoneQ, g_eth0_txWaitDoneQ_ptr);
    /**
     * @brief 以太网1等待发送队列
     * @note anos_queue_eth_wait_trans_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_trans, g_eth1_txWaitTransQ, g_eth1_txWaitTransQ_ptr);
    /**
     * @brief 以太网1等待发送完成队列
     * @note anos_queue_eth_wait_done_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_done, g_eth1_txWaitDoneQ, g_eth1_txWaitDoneQ_ptr);

    /**
     * @brief 以太网0等待接收队列
     * @note anos_queue_eth_wait_recv_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_recv, g_eth0_rxWaitRecvQ, g_eth0_rxWaitRecvQ_ptr);
    /**
     * @brief 以太网0接收等待处理队列
     * @note anos_queue_eth_wait_proc_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_proc, g_eth0_rxWaitProcQ, g_eth0_rxWaitProcQ_ptr);

    /**
     * @brief 以太网1等待接收队列
     * @note anos_queue_eth_wait_recv_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_recv, g_eth1_rxWaitRecvQ, g_eth1_rxWaitRecvQ_ptr);
    /**
     * @brief 以太网1接收等待处理队列
     * @note anos_queue_eth_wait_proc_t
     */
    ANOS_QUEUE_CREAT_INST_AND_PTR(eth_wait_proc, g_eth1_rxWaitProcQ, g_eth1_rxWaitProcQ_ptr);

    /*-------------------------------------------------------*\
                      Static PV
    \*-------------------------------------------------------*/

    /**
     * @brief ETH0 接收中断丢失计数
     */
    static uint32_t fg_eth0_rxItLostCnt = 0;

    /**
     * @brief ETH0 接收包调试计数
     */
    static uint32_t fg_eth0_rxPktCntDBG = 0;

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static anos_err_t xbsp_emacps_clk_setup(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static uint32_t xbsp_emacps_det_phy(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t xbsp_emacps_marvell_tech_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t xbsp_emacps_texas_instruments_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t xbsp_emacps_realtek_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t xbsp_emacps_send(xbsp_emacps_devd_t *const f_emacps_tx_d_ptr,
                                       anos_pktd_t *f_pktd_ptr,
                                       uint8_t *f_src_addr,
                                       uint8_t *f_dst_addr,
                                       uint16_t f_type);
    static anos_err_t xbsp_emacps_recv(xbsp_emacps_devd_t *const f_emacps_rx_d_ptr, anos_pktd_t **f_pktd_pp);

    //* g_eth0 private ctrl
    static anos_err_t _xbsp_mv88e1512_read_xil_for_g_eth0(uint8_t f_phyAddr,
                                                          uint8_t f_regAddr,
                                                          uint16_t *fr_regVal_ptr);
    static anos_err_t _xbsp_mv88e1512_write_xil_for_g_eth0(uint8_t f_phyAddr,
                                                           uint8_t f_regAddr,
                                                           uint16_t f_writeVal);
    static void _xbsp_mv88e1512_delay_for_g_eth0(uint32_t f_delayms);
    static void XBSP_EMACPS_0_Tx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static void XBSP_EMACPS_0_Rx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static void XBSP_EMACPS_0_Err_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr,
                                             uint8_t f_direction,
                                             uint32_t f_errorWord);
    static anos_err_t XBSP_EMACPS_0_Tx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t XBSP_EMACPS_0_Rx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr);

    //* g_eth1 private ctrl
    static anos_err_t _xbsp_mv88e1512_read_xil_for_g_eth1(uint8_t f_phyAddr,
                                                          uint8_t f_regAddr,
                                                          uint16_t *fr_regVal_ptr);
    static anos_err_t _xbsp_mv88e1512_write_xil_for_g_eth1(uint8_t f_phyAddr,
                                                           uint8_t f_regAddr,
                                                           uint16_t f_writeVal);
    static void _xbsp_mv88e1512_delay_for_g_eth1(uint32_t f_delayms);
    static void XBSP_EMACPS_1_Tx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static void XBSP_EMACPS_1_Rx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static void XBSP_EMACPS_1_Err_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr,
                                             uint8_t f_direction,
                                             uint32_t f_errorWord);
    static anos_err_t XBSP_EMACPS_1_Tx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr);
    static anos_err_t XBSP_EMACPS_1_Rx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /*------------------------*\
            //* Common
    \*------------------------*/

    /**
     * @brief emacps 阻塞等待(中断屏蔽)
     * @param waitCnt 递减值
     * @note 中断屏蔽的阻塞等待
     */
    ANOS_INLINE void xbsp_emacps_block_wait(uint32_t waitCnt)
    {
        _critical_sec_start();
        while (waitCnt > 0 && waitCnt < INT32_MAX)
        {
            waitCnt--;
        }
        _critical_sec_end();
        return;
    }

    /**
     * @brief emacps 时钟设置函数
     * @param f_emacps_d_ptr eth设备描述符指针
     * @return anos_err_t
     * @note 仅支持 gem_version = 2 版本MAC,如果要换片请自行支持
     */
    static anos_err_t xbsp_emacps_clk_setup(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        uint32_t tmpETHClkCtrlVal;

        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: This ETH Driver Only Support m_gem_version = 2\n\r");
            return ANOS_ERROR;
        }

        //* 解锁 SLCR ,使 ETH 时钟可配置
        XBSP_SLCR_UNLOCK();

        //* 配置 SLCR 中的 ETH 时钟项
        if (f_emacps_d_ptr->m_emacpsIntrID == XBSP_EMACPS_0_INTR_ID)
        {
            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_1000)
            {
#ifdef XPAR_PS7_ETHERNET_0_ENET_SLCR_1000MBPS_DIV0
                /* GEM0 1G clock configuration*/
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_1000MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_1000MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }
            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_100)
            {
#ifdef XPAR_PS7_ETHERNET_0_ENET_SLCR_100MBPS_DIV0
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_100MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_100MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }

            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_10)
            {
#ifdef XPAR_PS7_ETHERNET_0_ENET_SLCR_10MBPS_DIV0
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_10MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_0_ENET_SLCR_10MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM0_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }
        }
        else if (f_emacps_d_ptr->m_emacpsIntrID == XBSP_EMACPS_1_INTR_ID)
        {

            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_1000)
            {
#ifdef XPAR_PS7_ETHERNET_1_ENET_SLCR_1000MBPS_DIV0
                /* GEM0 1G clock configuration*/
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_1000MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_1000MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }
            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_100)
            {
#ifdef XPAR_PS7_ETHERNET_1_ENET_SLCR_100MBPS_DIV0
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_100MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_100MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }

            if (f_emacps_d_ptr->m_phySpeed == XBSP_EMACPS_PHY_SPEED_10)
            {
#ifdef XPAR_PS7_ETHERNET_1_ENET_SLCR_10MBPS_DIV0
                tmpETHClkCtrlVal = *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR);
                tmpETHClkCtrlVal &= XBSP_SLCR_GEM_CLK_DIV_MASK;
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_10MBPS_DIV1 << 20);
                tmpETHClkCtrlVal |= (XPAR_PS7_ETHERNET_1_ENET_SLCR_10MBPS_DIV0 << 8);
                *(volatile unsigned int *)(XBSP_SLCR_GEM1_CLK_CTRL_ADDR) = tmpETHClkCtrlVal;
#endif
            }
        }

        //* 重新锁定 SLCR
        XBSP_SLCR_LOCK();

        //* 等待 ETH 时钟锁定
        xbsp_emacps_block_wait(XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / 80);

        return ANOS_EOK;
    }

    /**
     * @brief EMACPS 检测PHY芯片
     * @param f_emacps_d_ptr 设备描述符指针
     * @return (uint32_t) r_phyAddrDetected
     * @note 返回的是检测到的单个 PHY芯片地址
     */
    static uint32_t xbsp_emacps_det_phy(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        u32 r_phyAddrDetected;
        u32 r;
        u16 phyReg1;
        u16 phyReg2;

        for (r_phyAddrDetected = 0; r_phyAddrDetected <= 31; r_phyAddrDetected++)
        {
            r = XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr,
                                r_phyAddrDetected,
                                XBSP_EMACPS_PHY_ID1_REG,
                                &phyReg1);

            r |= XEmacPs_PhyRead(f_emacps_d_ptr->m_emacpsInst_ptr,
                                 r_phyAddrDetected,
                                 XBSP_EMACPS_PHY_ID2_REG,
                                 &phyReg2);

            if ((r == XST_SUCCESS) &&
                (phyReg1 > 0x0000) &&
                (phyReg1 < 0xffff) &&
                (phyReg2 > 0x0000) &&
                (phyReg2 < 0xffff))
            {
                /* Found a valid PHY address */
                return r_phyAddrDetected;
            }
        }

        return r_phyAddrDetected; /* default to 32(max of iteration) */
    }

    /**
     * @brief 美满科技(Marvell Tech) PHY芯片配置函数
     * @param f_emacps_d_ptr 设备描述符指针
     * @return anos_err_t
     * @note 以太网PHY芯片的软复位只会清除状态寄存器,不会清除配置寄存器
     * 		因此初始化时推荐一次配置完所有配置项然后统一软复位
     */
    static anos_err_t xbsp_emacps_marvell_tech_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        anos_err_t r = ANOS_EOK;

        //* 时钟时延设置
        r = xbsp_mv88e1512_set_rgmii_delay(f_emacps_d_ptr->m_phyCtrld_ptr, ANOS_TRUE, ANOS_TRUE);
        //* 速率和双工设置
        r |= xbsp_mv88e1512_set_speed_duplex(f_emacps_d_ptr->m_phyCtrld_ptr,
                                             f_emacps_d_ptr->m_phySpeed,
                                             f_emacps_d_ptr->m_isPhyFullDuplex);
        //* 模式设置
        if (f_emacps_d_ptr->m_phyMode == XBSP_EMACPS_PHY_MODE_LOOPBACK)
        {
            r |= xbsp_mv88e1512_enable_loopback(f_emacps_d_ptr->m_phyCtrld_ptr, f_emacps_d_ptr->m_phySpeed);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH PHY Loopback Mode Error!\n\r");
                return ANOS_ERROR;
            }
            LOCAL_PRINTF("WAR: ETH PHY Loopback Mode OK!\n\r");
        }
        else if (f_emacps_d_ptr->m_phyMode == XBSP_EMACPS_PHY_MODE_NORMAL)
        {
            r |= xbsp_phy_soft_reset(f_emacps_d_ptr->m_phyCtrld_ptr, 100);
            // l0 如果不启用自动协商 必须在此等待Up
            r |= xbsp_mv88e1512_wait_real_link_up(f_emacps_d_ptr->m_phyCtrld_ptr, 800);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH PHY Normal Mode Error!\n\r");
                return ANOS_ERROR;
            }
            LOCAL_PRINTF("INF: ETH PHY Normal Mode OK!\n\r");
        }
        else if (f_emacps_d_ptr->m_phyMode == XBSP_EMACPS_PHY_MODE_AN_NORMAL)
        {
            r |= xbsp_mv88e1512_autoneg_enable(f_emacps_d_ptr->m_phyCtrld_ptr,
                                               (e_anar_100base_tx_fd_mask |
                                                e_anar_100base_tx_hd_mask |
                                                e_anar_10base_t_fd_mask |
                                                e_anar_10base_t_hd_mask |
                                                e_anar_pause_mask),
                                               ANOS_TRUE,
                                               ANOS_TRUE);
            // xbsp_phy_soft_reset(f_emacps_d_ptr->m_phyCtrld_ptr, 100); //自动协商自带协商rst所以不用软复位
            r |= xbsp_mv88e1512_wait_real_link_up(f_emacps_d_ptr->m_phyCtrld_ptr, 800);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH PHY AN Normal Mode Error!\n\r");
                return ANOS_ERROR;
            }
            LOCAL_PRINTF("INF: ETH PHY AN Normal Mode OK!\n\r");
        }
        else
        {
            LOCAL_PRINTF("ERR: Unknow PHY Mode!\n\r");
            return ANOS_ERROR;
        }

        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Marvell Tech PHY Cfg Error!\n\r");
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief 德州仪器(TI) PHY芯片配置函数
     * @param f_emacps_d_ptr 设备描述符指针
     * @return anos_err_t
     * @note 未测试
     */
    static anos_err_t xbsp_emacps_texas_instruments_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        // 略 想用自己实现去
        LOCAL_PRINTF("ERR: TI PHY Not Support Now!\n\r");
        return ANOS_ERROR;
    }

    /**
     * @brief 瑞昱(Realtek) PHY芯片配置函数
     * @param f_emacps_d_ptr 设备描述符指针
     * @return anos_err_t
     * @note 未测试
     */
    static anos_err_t xbsp_emacps_realtek_phy_cfg(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        // 略 想用自己实现去
        LOCAL_PRINTF("ERR: Realtek PHY Not Support Now!\n\r");
        return ANOS_ERROR;
    }

    /**
     * @brief XBSP EMACPS 发送函数(仅包入队)
     * @param f_emacps_tx_d_ptr emacps 描述符
     * @param f_pktd_ptr 待发送包描述符
     * @param f_src_addr 源地址
     * @param f_dst_addr 目的地址
     * @param f_type 包类型
     * @return anos_err_t
     * @note 包入队 dma to hw 在网卡发送服务内进行(ex_dotx_svc:ex_dotx)
     */
    static anos_err_t xbsp_emacps_send(xbsp_emacps_devd_t *const f_emacps_tx_d_ptr,
                                       anos_pktd_t *f_pktd_ptr,
                                       uint8_t *f_src_addr,
                                       uint8_t *f_dst_addr,
                                       uint16_t f_type)
    {
        anos_err_t r;

        if (f_emacps_tx_d_ptr == ANOS_NULL ||
            f_pktd_ptr == ANOS_NULL ||
            f_src_addr == ANOS_NULL ||
            f_dst_addr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: emacps_send Invalid!\n\r");
            return ANOS_ERROR;
        }

        r = pktgen_mac_8023_set_dst_addr(f_pktd_ptr, f_dst_addr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Eth pkt set destation address failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        r = pktgen_mac_8023_set_src_addr(f_pktd_ptr, f_src_addr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Eth pkt set source address failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        r = pktgen_mac_8023_set_type(f_pktd_ptr, f_type);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Eth pkt set type failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        r = ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(f_pktd_ptr, f_emacps_tx_d_ptr->m_emacpsQueue.m_txWaitTransQ_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Eth[%d] pkt enqueue Eth_Tx_Wait_TransQ failed!\n\r", f_emacps_tx_d_ptr->m_emacpsDevID);
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        //* 发送触发在 ex_dotx_svc 内

        return ANOS_EOK;
    }

    /**
     * @brief XBSP EMACPS 接收函数(包入队并 DMA to Hw)
     * @param f_emacps_tx_d_ptr emacps 描述符
     * @return anos_pktd_t *
     * @note 包出 m_rxWaitProcQ_ptr 队列
     */
    static anos_err_t xbsp_emacps_recv(xbsp_emacps_devd_t *const f_emacps_rx_d_ptr, anos_pktd_t **f_pktd_pp)
    {

        anos_pktd_t *tmpPktd_ptr;
        uint32_t pkt_num;

        if (f_emacps_rx_d_ptr == ANOS_NULL)
        {
            *f_pktd_pp = ANOS_NULL;
            LOCAL_PRINTF("ERR: emacps_recv Invalid!\n\r");
            return ANOS_ERROR;
        }

        pkt_num = anos_queue_get_used(f_emacps_rx_d_ptr->m_emacpsQueue.m_rxWaitProcQ_ptr);
        if (pkt_num == 0)
        {
            *f_pktd_pp = ANOS_NULL;
            return ANOS_EOK;
        }

        tmpPktd_ptr = ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq(f_emacps_rx_d_ptr->m_emacpsQueue.m_rxWaitProcQ_ptr);
        if (tmpPktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the Eth[%d] Rx Wait Proc queue is empty!\n\r", f_emacps_rx_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        *f_pktd_pp = tmpPktd_ptr;
        return ANOS_EOK;
    }

    /*------------------------*\
             //* ETH0
    \*------------------------*/

    /**
     * @brief g_eth0 设备 读 PHY 寄存器
     * @param f_phyAddr PHY设备地址
     * @param f_regAddr 寄存器地址
     * @param fr_regVal_ptr 读取值指针
     * @return anos_err_t
     */
    static anos_err_t _xbsp_mv88e1512_read_xil_for_g_eth0(uint8_t f_phyAddr,
                                                          uint8_t f_regAddr,
                                                          uint16_t *fr_regVal_ptr)
    {
        anos_err_t r;

        r = XEmacPs_PhyRead(g_eth0_emac_devd.m_emacpsInst_ptr,
                            f_phyAddr,
                            f_regAddr,
                            fr_regVal_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: mv88e1512 [ETH0]: Write Reg Error\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief g_eth0 设备 写 PHY 寄存器
     * @param f_phyAddr PHY设备地址
     * @param f_regAddr 寄存器地址
     * @param f_writeVal 写入值
     * @return anos_err_t
     */
    static anos_err_t _xbsp_mv88e1512_write_xil_for_g_eth0(uint8_t f_phyAddr,
                                                           uint8_t f_regAddr,
                                                           uint16_t f_writeVal)
    {
        anos_err_t r;
        r = XEmacPs_PhyWrite(g_eth0_emac_devd.m_emacpsInst_ptr,
                             f_phyAddr,
                             f_regAddr,
                             f_writeVal);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: mv88e1512 [ETH0]: Read Reg Error\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief g_eth0 设备 阻塞延时
     * @param f_delayms 阻塞时间(不准确)
     * @return None
     * @note 不准确 默认中断屏蔽
     */
    static void _xbsp_mv88e1512_delay_for_g_eth0(uint32_t f_delayms)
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

    /**
     * @brief ETH0 发送中断
     * @param f_emacps_d_ptr eth0 设备描述符指针
     * @note 中断自动清除
     */
    static void XBSP_EMACPS_0_Tx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        XEmacPs *tmpEmacpsInst_ptr = (XEmacPs *)f_emacps_d_ptr->m_emacpsInst_ptr;
        //* 关闭发送相关中断
        // XEmacPs_IntDisable(tmpEmacpsInst_ptr, (XEMACPS_IXR_TXCOMPL_MASK |
        // 									   XEMACPS_IXR_TX_ERR_MASK));
        f_emacps_d_ptr->m_emacpsTxCallbackNum++;

        //* 不支持 m_gem_version != 2 情况
        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: ETH Tx Handler Not Support!\n\r");
        }

        //* Tx BD处理函数

        XBSP_EMACPS_0_Tx_It_Callback(f_emacps_d_ptr);
    }

    /**
     * @brief ETH0 接收中断
     * @param f_emacps_d_ptr eth0 设备描述符指针
     * @note 中断自动清除
     */
    static void XBSP_EMACPS_0_Rx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        XEmacPs *tmpEmacpsInst_ptr = (XEmacPs *)f_emacps_d_ptr->m_emacpsInst_ptr;
        //* 关闭接收相关中断
        // XEmacPs_IntDisable(tmpEmacpsInst_ptr, (XEMACPS_IXR_FRAMERX_MASK |
        // 									   XEMACPS_IXR_RX_ERR_MASK));
        f_emacps_d_ptr->m_emacpsRxCallbackNum++;

        //* 不支持 m_gem_version != 2 情况
        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: ETH Rx Handler Not Support!\n\r");
        }

        //* Rx BD处理函数
        if (tmpEmacpsInst_ptr->Config.IsCacheCoherent == 0)
        {
            // ANOS_DCacheInvalidateRange((UINTPTR)&RxFrame, sizeof(EthernetFrame)); //* 刷新接收包缓存
            XBSP_EMACPS_0_Rx_It_Callback(f_emacps_d_ptr);
        }
    }

    /**
     * @brief ETH0 错误中断
     * @param f_emacps_d_ptr eth0 设备描述符指针
     * @param f_direction 方向(Tx or Rx)
     * @param f_errorWord 错误码
     * @note 当 m_gem_version = 2 时会 reset ETH0
     */
    static void XBSP_EMACPS_0_Err_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr,
                                             uint8_t f_direction,
                                             uint32_t f_errorWord)
    {
        f_emacps_d_ptr->m_emacpsErrCallbackNum++;

        switch (f_direction)
        {
        case XEMACPS_RECV:
            if (f_errorWord & XEMACPS_RXSR_HRESPNOK_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive DMA error.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_RXSR_RXOVR_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive over run.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_RXSR_BUFFNA_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive buffer not available.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            break;
        case XEMACPS_SEND:
            if (f_errorWord & XEMACPS_TXSR_HRESPNOK_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit DMA error.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_URUN_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit under run.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_BUFEXH_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit buffer exhausted.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_RXOVR_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit retry excessed limits.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_FRAMERX_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit collision.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_USEDREAD_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit buffer not available.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            break;
        }

        //* Reset Emacps
        if (f_emacps_d_ptr->m_gem_version == 2)
        {
            XBSP_EMACPS_Reset(f_emacps_d_ptr);
        }
    }

    /**
     * @brief XBSP_EMACPS_0_Tx_It_Callback
     * @param xbsp_emacps_devd_t * f_emacps_d_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 以太网0发送中断回调函数
     */
    static anos_err_t XBSP_EMACPS_0_Tx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        anos_err_t r;
        XEmacPs_BdRing *tx_bdring_ptr;
        XEmacPs_Bd *Tx_bd_ptr;
        uint32_t bdCnt;
        uint32_t bdCntQ;
        uint32_t i;
        anos_pktd_t *temp_eth_pkt_ptr;

        tx_bdring_ptr = &(XEmacPs_GetTxRing(f_emacps_d_ptr->m_emacpsInst_ptr));

        bdCntQ = anos_queue_get_used(f_emacps_d_ptr->m_emacpsQueue.m_txWaitDoneQ_ptr);

        bdCnt = XEmacPs_BdRingFromHwTx(tx_bdring_ptr, ANOS_ETHERNET_BD_MAXNUM, &Tx_bd_ptr);

        if (bdCnt > bdCntQ)
        {
            LOCAL_PRINTF("CWR: ETH[%d] There is no Enough BD to free in EMACPS_0_Tx_It_Callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_EOK;
        }

        for (i = 0; i < bdCnt; i++)
        {
            temp_eth_pkt_ptr = ANOS_Pktd_Eth_Tx_Wait_DoneQ_Deq(f_emacps_d_ptr->m_emacpsQueue.m_txWaitDoneQ_ptr);
            if (temp_eth_pkt_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Eth_Tx_Wait_DoneQ is empty!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
            r = ANOS_Pktd_Free_ItMask(temp_eth_pkt_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Free Eth pkt failed in EMACPS_0_Tx_It_Callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
        }

        r = XEmacPs_BdRingFree(tx_bdring_ptr, bdCnt, Tx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] free %d Eth BD(s) failed in EMACPS_0_Tx_It_Callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief XBSP_EMACPS_0_Rx_It_Callback
     * @param xbsp_emacps_devd_t * f_emacps_d_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 以太网0接收中断回调函数
     */
    static anos_err_t XBSP_EMACPS_0_Rx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        anos_err_t r;
        anos_pktd_t *temp_ethpktd = ANOS_NULL;
        XEmacPs_BdRing *rx_bdring_ptr;
        XEmacPs_Bd *cur_bd_ptr;
        XEmacPs_Bd *Rx_bd_ptr;
        uint32_t bdCnt;
        uint32_t i;

        rx_bdring_ptr = &(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr));
        bdCnt = XEmacPs_BdRingFromHwRx(rx_bdring_ptr, ANOS_ETHERNET_BD_MAXNUM, &Rx_bd_ptr);

        //		if (fg_eth0_rxPktCntDBG > 1)
        //		{
        //			uint8_t a = 0;
        //			a++;
        //		}
        //
        //		if (fg_eth0_rxPktCntDBG > 8188)
        //		{
        //			LOCAL_PRINTF("CWR: fg_eth0_rxPktCntDBG > 8188\n\r");
        //		}
        //
        if (bdCnt > 1000)
        {
            LOCAL_PRINTF("ERR: ETH[%d] bdCnt Too Much\n\r", f_emacps_d_ptr->m_emacpsDevID);
        }
        else
        {
            fg_eth0_rxPktCntDBG += bdCnt;
        }

        if (bdCnt == 0)
        {
            fg_eth0_rxItLostCnt++;
            if (fg_eth0_rxItLostCnt == 1000)
            {
                LOCAL_PRINTF("CWR: ETH[%d] There is no BD to free in EMACPS_0_Rx_It_Callback! (1000Times)\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                fg_eth0_rxItLostCnt = 0;
            }
            return ANOS_EOK;
        }

        cur_bd_ptr = Rx_bd_ptr;

        for (i = 0; i < bdCnt; i++)
        {
            temp_ethpktd = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Deq(f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (temp_ethpktd == ANOS_NULL)
            {
                // 尝试 Reset EMACPS
                LOCAL_PRINTF("ERR: ETH[%d] Eth_Rx_Wait_RecvQ is empty!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                _critical_sec_start(emacps_reset);
                XBSP_EMACPS_Reset(f_emacps_d_ptr);
                _critical_sec_end(emacps_reset);
                return ANOS_ERROR;
            }
            ANOS_DCacheInvalidateRange(temp_ethpktd->m_pbuf_start_ptr, ANOS_PBUF_BUFFER_PER_SIZE);

            // r = ANOS_Pktd_Free_ItMask(temp_ethpktd); //! DBG 直接释放包测试ETH0接收极限和内存安全
            r = ANOS_Pktd_Eth_Rx_Wait_ProcQ_Enq(temp_ethpktd, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitProcQ_ptr);

            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Eth pkt enqueue Eth_Rx_Wait_ProcQ failed!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                ANOS_Pktd_Free_ItMask(temp_ethpktd);
                return ANOS_ERROR;
            }
            cur_bd_ptr = XEmacPs_BdRingNext(rx_bdring_ptr, cur_bd_ptr);
        }

        r = XEmacPs_BdRingFree(rx_bdring_ptr, bdCnt, Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Rx free %d Eth BD(s) failed!\n\r",
                         bdCnt,
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        // 重新分配BD
        r = XEmacPs_BdRingAlloc(rx_bdring_ptr, bdCnt, &Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Reallocate BD(s) to rx hardware failed in RX_Eth_callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        cur_bd_ptr = Rx_bd_ptr;
        for (i = 0; i < bdCnt; i++)
        {
            temp_ethpktd = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, ANOS_ETH_MAX_PKT_LENGTH);

            if (temp_ethpktd == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Allocate Eth pktd failed in RX_Eth_callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
            anos_pktd_process_trace(temp_ethpktd, ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK);
            XEmacPs_BdSetAddressRx(cur_bd_ptr, &(temp_ethpktd->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            // 申请好 pktd-bd 对重新加入等待接收队列以方便下一次接收
            r = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(temp_ethpktd, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Enqueue Eth_Rx_Wait_RecvQ failed in RX_Eth_callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }

            //! Xilinx 例程未考虑到此清除标志位操作,一定要补上!
            XEmacPs_BdClearRxNew(cur_bd_ptr);
            cur_bd_ptr = XEmacPs_BdRingNext(rx_bdring_ptr, cur_bd_ptr);
        }

        r = XEmacPs_BdRingToHw(rx_bdring_ptr, bdCnt, Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Rx Send BD(s) to rx hardware failed in RX_Eth_callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /*------------------------*\
             //* ETH1
    \*------------------------*/

    /**
     * @brief g_eth1 设备 读 PHY 寄存器
     * @param f_phyAddr PHY设备地址
     * @param f_regAddr 寄存器地址
     * @param fr_regVal_ptr 读取值指针
     * @return anos_err_t
     */
    static anos_err_t _xbsp_mv88e1512_read_xil_for_g_eth1(uint8_t f_phyAddr,
                                                          uint8_t f_regAddr,
                                                          uint16_t *fr_regVal_ptr)
    {
        anos_err_t r;

        r = XEmacPs_PhyRead(g_eth1_emac_devd.m_emacpsInst_ptr,
                            f_phyAddr,
                            f_regAddr,
                            fr_regVal_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: mv88e1512 [ETH1]: Write Reg Error\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief g_eth1 设备 写 PHY 寄存器
     * @param f_phyAddr PHY设备地址
     * @param f_regAddr 寄存器地址
     * @param f_writeVal 写入值
     * @return anos_err_t
     */
    static anos_err_t _xbsp_mv88e1512_write_xil_for_g_eth1(uint8_t f_phyAddr,
                                                           uint8_t f_regAddr,
                                                           uint16_t f_writeVal)
    {
        anos_err_t r;
        r = XEmacPs_PhyWrite(g_eth1_emac_devd.m_emacpsInst_ptr,
                             f_phyAddr,
                             f_regAddr,
                             f_writeVal);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: mv88e1512 [ETH1]: Read Reg Error\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief g_eth1 设备 阻塞延时
     * @param f_delayms 阻塞时间(不准确)
     * @return None
     * @note 不准确 默认中断屏蔽
     */
    static void _xbsp_mv88e1512_delay_for_g_eth1(uint32_t f_delayms)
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

    /**
     * @brief XBSP_EMACPS_1_Tx_It_Callback
     * @param xbsp_emacps_devd_t * f_emacps_d_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 以太网1发送中断回调函数
     */
    static anos_err_t XBSP_EMACPS_1_Tx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        anos_err_t r;
        XEmacPs_BdRing *tx_bdring_ptr;
        XEmacPs_Bd *Tx_bd_ptr;
        uint32_t bdCnt;
        uint32_t bdCntQ;
        uint32_t i;
        anos_pktd_t *temp_eth_pkt_ptr;

        tx_bdring_ptr = &(XEmacPs_GetTxRing(f_emacps_d_ptr->m_emacpsInst_ptr));

        bdCntQ = anos_queue_get_used(f_emacps_d_ptr->m_emacpsQueue.m_txWaitDoneQ_ptr);

        bdCnt = XEmacPs_BdRingFromHwTx(tx_bdring_ptr, ANOS_ETHERNET_BD_MAXNUM, &Tx_bd_ptr);

        if (bdCnt < bdCntQ)
        {
            LOCAL_PRINTF("CWR: ETH[%d] There is no Enough BD to free in EMACPS_0_Tx_It_Callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_EOK;
        }

        for (i = 0; i < bdCnt; i++)
        {
            temp_eth_pkt_ptr = ANOS_Pktd_Eth_Tx_Wait_DoneQ_Deq(f_emacps_d_ptr->m_emacpsQueue.m_txWaitDoneQ_ptr);
            if (temp_eth_pkt_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Eth_Tx_Wait_DoneQ is empty!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
            r = ANOS_Pktd_Free_ItMask(temp_eth_pkt_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Free Eth pkt failed in EMACPS_0_Tx_It_Callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
        }

        r = XEmacPs_BdRingFree(tx_bdring_ptr, bdCnt, Tx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] free %d Eth BD(s) failed in EMACPS_0_Tx_It_Callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief XBSP_EMACPS_1_Rx_It_Callback
     * @param xbsp_emacps_devd_t * f_emacps_d_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 以太网1接收中断回调函数
     * !!以太网数据转无线数据时需要将包描述符里的payload_end重新计算,这里默认alloc的数据长度为2048,并非真正的数据长度
     */
    static anos_err_t XBSP_EMACPS_1_Rx_It_Callback(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        anos_err_t r;
        anos_pktd_t *temp_ethpktd;
        XEmacPs_BdRing *rx_bdring_ptr;
        XEmacPs_Bd *cur_bd_ptr;
        XEmacPs_Bd *Rx_bd_ptr;
        uint32_t bdCnt;
        uint32_t i;

        rx_bdring_ptr = &(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr));

        bdCnt = XEmacPs_BdRingFromHwRx(rx_bdring_ptr, ANOS_ETHERNET_BD_MAXNUM, &Rx_bd_ptr);
        if (bdCnt == 0)
        {
            LOCAL_PRINTF("CWR: ETH[%d] There is no BD to free in EMACPS_0_Rx_It_Callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_EOK;
        }

        cur_bd_ptr = Rx_bd_ptr;

        for (i = 0; i < bdCnt; i++)
        {
            temp_ethpktd = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Deq(f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (temp_ethpktd == ANOS_NULL)
            {
                // 尝试 Reset EMACPS
                LOCAL_PRINTF("ERR: ETH[%d] Eth_Rx_Wait_RecvQ is empty!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                _critical_sec_start(emacps_reset);
                XBSP_EMACPS_Reset(f_emacps_d_ptr);
                _critical_sec_end(emacps_reset);
                return ANOS_ERROR;
            }
            ANOS_DCacheInvalidateRange(temp_ethpktd->m_pbuf_start_ptr, ANOS_PBUF_BUFFER_PER_SIZE);
            r = ANOS_Pktd_Eth_Rx_Wait_ProcQ_Enq(temp_ethpktd, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitProcQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Eth pkt enqueue Eth_Rx_Wait_ProcQ failed!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                ANOS_Pktd_Free_ItMask(temp_ethpktd);
                return ANOS_ERROR;
            }
            cur_bd_ptr = XEmacPs_BdRingNext(rx_bdring_ptr, cur_bd_ptr);
        }

        r = XEmacPs_BdRingFree(rx_bdring_ptr, bdCnt, Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Rx free %d Eth BD(s) failed!\n\r",
                         bdCnt,
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        // 重新分配BD
        r = XEmacPs_BdRingAlloc(rx_bdring_ptr, bdCnt, &Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Reallocate BD(s) to rx hardware failed in RX_Eth_callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        cur_bd_ptr = Rx_bd_ptr;
        for (i = 0; i < bdCnt; i++)
        {
            temp_ethpktd = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, ANOS_ETH_MAX_PKT_LENGTH);

            if (temp_ethpktd == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Allocate Eth pktd failed in RX_Eth_callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }
            anos_pktd_process_trace(temp_ethpktd, ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK);
            XEmacPs_BdSetAddressRx(cur_bd_ptr, &(temp_ethpktd->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            // 申请好 pktd-bd 对重新加入等待接收队列以方便下一次接收
            r = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(temp_ethpktd, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: ETH[%d] Enqueue Eth_Rx_Wait_RecvQ failed in RX_Eth_callback!\n\r",
                             f_emacps_d_ptr->m_emacpsDevID);
                return ANOS_ERROR;
            }

            cur_bd_ptr = XEmacPs_BdRingNext(rx_bdring_ptr, cur_bd_ptr);
        }

        r = XEmacPs_BdRingToHw(rx_bdring_ptr, bdCnt, Rx_bd_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH[%d] Rx Send BD(s) to rx hardware failed in RX_Eth_callback!\n\r",
                         f_emacps_d_ptr->m_emacpsDevID);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief ETH1 发送中断
     * @param f_emacps_d_ptr eth1 设备描述符指针
     * @note 中断自动清除
     */
    static void XBSP_EMACPS_1_Tx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        XEmacPs *tmpEmacpsInst_ptr = (XEmacPs *)f_emacps_d_ptr->m_emacpsInst_ptr;
        //* 关闭发送相关中断
        // XEmacPs_IntDisable(tmpEmacpsInst_ptr, (XEMACPS_IXR_TXCOMPL_MASK |
        // 									   XEMACPS_IXR_TX_ERR_MASK));
        f_emacps_d_ptr->m_emacpsTxCallbackNum++;

        //* 不支持 m_gem_version != 2 情况
        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: ETH Tx Handler Not Support!\n\r");
        }

        //* Tx BD处理函数

        XBSP_EMACPS_1_Tx_It_Callback(f_emacps_d_ptr);
    }

    /**
     * @brief ETH1 接收中断
     * @param f_emacps_d_ptr eth1 设备描述符指针
     * @note 中断自动清除
     */
    static void XBSP_EMACPS_1_Rx_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr)
    {
        XEmacPs *tmpEmacpsInst_ptr = (XEmacPs *)f_emacps_d_ptr->m_emacpsInst_ptr;
        //* 关闭接收相关中断
        // XEmacPs_IntDisable(tmpEmacpsInst_ptr, (XEMACPS_IXR_FRAMERX_MASK |
        // 									   XEMACPS_IXR_RX_ERR_MASK));
        f_emacps_d_ptr->m_emacpsRxCallbackNum++;

        //* 不支持 m_gem_version != 2 情况
        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: ETH Rx Handler Not Support!\n\r");
        }

        //* Rx BD处理函数
        if (tmpEmacpsInst_ptr->Config.IsCacheCoherent == 0)
        {
            // ANOS_DCacheInvalidateRange((UINTPTR)&RxFrame, sizeof(EthernetFrame)); //* 刷新接收包缓存
            XBSP_EMACPS_1_Rx_It_Callback(f_emacps_d_ptr);
        }
    }

    /**
     * @brief ETH1 错误中断
     * @param f_emacps_d_ptr eth1 设备描述符指针
     * @param f_direction 方向(Tx or Rx)
     * @param f_errorWord 错误码
     * @note 当 m_gem_version = 2 时会 reset ETH1
     */
    static void XBSP_EMACPS_1_Err_It_Handler(xbsp_emacps_devd_t *f_emacps_d_ptr,
                                             uint8_t f_direction,
                                             uint32_t f_errorWord)
    {
        f_emacps_d_ptr->m_emacpsErrCallbackNum++;

        switch (f_direction)
        {
        case XEMACPS_RECV:
            if (f_errorWord & XEMACPS_RXSR_HRESPNOK_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive DMA error.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_RXSR_RXOVR_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive over run.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_RXSR_BUFFNA_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Receive buffer not available.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            break;
        case XEMACPS_SEND:
            if (f_errorWord & XEMACPS_TXSR_HRESPNOK_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit DMA error.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_URUN_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit under run.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_BUFEXH_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit buffer exhausted.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_RXOVR_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit retry excessed limits.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_FRAMERX_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit collision.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            if (f_errorWord & XEMACPS_TXSR_USEDREAD_MASK)
            {
                LOCAL_PRINTF("ERR: ETH DevID[%d]: Transmit buffer not available.\n\r", f_emacps_d_ptr->m_emacpsDevID);
            }
            break;
        }

        //* Reset Emacps
        if (f_emacps_d_ptr->m_gem_version == 2)
        {
            XBSP_EMACPS_Reset(f_emacps_d_ptr);
        }
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief ETH 设备初始化
     * @param f_emacps_d_ptr eth设备描述符指针
     * @return anos_err_t
     * @note 注意时钟设置中有 while 阻塞延时
     */
    anos_err_t xbsp_emacps_dev_init(xbsp_emacps_devd_t *const f_emacps_d_ptr,
                                    uint8_t f_macAddr[XEMACPS_MAC_ADDR_SIZE])
    {
        anos_err_t r;
        XEmacPs_Config *emacpsCfg_ptr;
        XEmacPs_Bd bdTemplate;
        XEmacPs_Bd *bdTemplate_rx;
        XEmacPs_Bd *cur_RxPtr;
        uint32_t i;
        anos_pktd_t *temp_pktd_ptr;

        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: This ETH Driver Only Support m_gem_version = 2\n\r");
            return ANOS_ERROR;
        }

        //* 设备配置获取和初始化
        emacpsCfg_ptr = XEmacPs_LookupConfig(f_emacps_d_ptr->m_emacpsDevID);
        r = XEmacPs_CfgInitialize(f_emacps_d_ptr->m_emacpsInst_ptr,
                                  emacpsCfg_ptr,
                                  emacpsCfg_ptr->BaseAddress);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: XEmacPs_CfgInitialize Error\n\r");
            return ANOS_ERROR;
        }

        // 以太网版本检测和巨型帧设置
        // 如果支持则启用巨型帧
        // if (f_emacps_d_ptr->m_gem_version > 2)
        // {
        // 	LOCAL_PRINTF("CWR: JUMBO Option May Not be Used!\n\r");
        // 	XEmacPs_SetOptions(f_emacps_d_ptr->m_emacpsInst_ptr, XEMACPS_JUMBO_ENABLE_OPTION);
        // }

        //* 以太网时钟设置
        r = xbsp_emacps_clk_setup(f_emacps_d_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: ETH CLK INIT Error!\n\r");
            return ANOS_ERROR;
        }

        //* MAC地址设置(仅影响接收时的过滤,发送时源地址仍然需要用户指定)
        r = XEmacPs_SetMacAddress(f_emacps_d_ptr->m_emacpsInst_ptr,
                                  f_macAddr,
                                  XBSP_EMACPS_MAC_ADDR_INDEX_1);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH MAC Addr1 Set Error!\n\r");
            return ANOS_ERROR;
        }
        //* 中断配置
        XBSP_EMACPS_It_Disable(f_emacps_d_ptr); // 先关闭中断
        r = XEmacPs_SetHandler(f_emacps_d_ptr->m_emacpsInst_ptr,
                               XEMACPS_HANDLER_DMASEND,
                               (void *)f_emacps_d_ptr->m_emacpsTxItHandler_ptr,
                               f_emacps_d_ptr);
        r |= XEmacPs_SetHandler(f_emacps_d_ptr->m_emacpsInst_ptr,
                                XEMACPS_HANDLER_DMARECV,
                                (void *)f_emacps_d_ptr->m_emacpsRxItHandler_ptr,
                                f_emacps_d_ptr);
        r |= XEmacPs_SetHandler(f_emacps_d_ptr->m_emacpsInst_ptr,
                                XEMACPS_HANDLER_ERROR,
                                (void *)f_emacps_d_ptr->m_emacpsErrItHandler_ptr,
                                f_emacps_d_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: ETH Interrupt Handler Set Error!\n\r");
            return ANOS_ERROR;
        }

        //* DMA相关设置
        // l2 设置 Rx BD Ring
        XEmacPs_BdClear(&bdTemplate);
        r = XEmacPs_BdRingCreate(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                 f_emacps_d_ptr->m_emacpsRxBDBufBaseaddr,
                                 f_emacps_d_ptr->m_emacpsRxBDBufBaseaddr,
                                 XEMACPS_DMABD_MINIMUM_ALIGNMENT,
                                 ANOS_ETHERNET_BD_MAXNUM);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Error setting up RxBD space, BdRingCreate\n\r");
            return ANOS_ERROR;
        }

        r = XEmacPs_BdRingClone(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                &bdTemplate,
                                XEMACPS_RECV);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Error setting up RxBD space, BdRingClone\n\r");
            return ANOS_ERROR;
        }

        // l2 设置 Tx BD Ring
        XEmacPs_BdClear(&bdTemplate);
        XEmacPs_BdSetStatus(&bdTemplate, XEMACPS_TXBUF_USED_MASK);
        r = XEmacPs_BdRingCreate(&(XEmacPs_GetTxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                 f_emacps_d_ptr->m_emacpsTxBDBufBaseaddr,
                                 f_emacps_d_ptr->m_emacpsTxBDBufBaseaddr,
                                 XEMACPS_DMABD_MINIMUM_ALIGNMENT,
                                 ANOS_ETHERNET_BD_MAXNUM);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Error setting up TxBD space, BdRingCreate\n\r");
            return ANOS_ERROR;
        }
        r = XEmacPs_BdRingClone(&(XEmacPs_GetTxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                &bdTemplate,
                                XEMACPS_SEND);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Error setting up TxBD space, BdRingClone\n\r");
            return ANOS_ERROR;
        }

        //* 开启组播接收 并 重启 Emacps
        XEmacPs_SetOptions(f_emacps_d_ptr->m_emacpsInst_ptr,
                           XEMACPS_MULTICAST_OPTION | XEMACPS_PROMISC_OPTION);

        uint32_t RegNetCfg;
        uint32_t RegNewNetCfg;
        RegNetCfg = XEmacPs_ReadReg(f_emacps_d_ptr->m_emacpsInst_ptr->Config.BaseAddress,
                                    XEMACPS_NWCFG_OFFSET);
        RegNewNetCfg = RegNetCfg;
        RegNewNetCfg |= XEMACPS_NWCFG_COPYALLEN_MASK;
        RegNewNetCfg |= XEMACPS_NWCFG_MCASTHASHEN_MASK;

        // 如果配置变化则写入配置
        if (RegNetCfg != RegNewNetCfg)
        {
            XEmacPs_WriteReg(f_emacps_d_ptr->m_emacpsInst_ptr->Config.BaseAddress,
                             XEMACPS_NWCFG_OFFSET, RegNewNetCfg);
        }

        //* 开启 Emacps
        XEmacPs_Start(f_emacps_d_ptr->m_emacpsInst_ptr);

        //* 设置上电Free Rx BD
        r = XEmacPs_BdRingAlloc(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                ANOS_ETH_INIT_BD_NUM,
                                &bdTemplate_rx);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Init Allocate BD(s) to rx hardware failed!\n\r");
        }

        cur_RxPtr = bdTemplate_rx;
        for (i = 0; i < ANOS_ETH_INIT_BD_NUM; i++)
        {
            temp_pktd_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, ANOS_ETH_MAX_PKT_LENGTH);

            if (temp_pktd_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Init allocate Eth pktd failed!\n\r");
                return ANOS_ERROR;
            }
            anos_pktd_process_trace(temp_pktd_ptr, ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK);
            XEmacPs_BdSetAddressRx(cur_RxPtr, &(temp_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            r = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(temp_pktd_ptr, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Init enqueue Eth_Rx_Wait_RecvQ failed!\n\r");
                return ANOS_ERROR;
            }
            cur_RxPtr = XEmacPs_BdRingNext(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)), cur_RxPtr);
        }

        //* 上电RX BD To Hw
        r = XEmacPs_BdRingToHw(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)), ANOS_ETH_INIT_BD_NUM, bdTemplate_rx);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Init Rx Send BD(s) to rx hardware failed!\n\r");
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief EMACPS 初始化
     * @return None
     */
    anos_err_t XBSP_EMACPS_Init(void)
    {
        //* 初始化 EMACPS0
        anos_err_t r;
        XEmacPs_Config *emacpsCfg_ptr;

#ifdef __MICROBLAZE__
#error "This ETH Driver May Not Support '__MICROBLAZE__' !"
#endif

        //!! BD需要被设置在无缓内存中
        uint32_t ethBDUsed;
        ethBDUsed = g_anosEth0TxDMAABD_mpd.m_totalSize +
                    g_anosEth0RxDMAABD_mpd.m_totalSize +
                    g_anosEth1TxDMAABD_mpd.m_totalSize +
                    g_anosEth1RxDMAABD_mpd.m_totalSize;
        if ((ethBDUsed > 0x100000) || (ethBDUsed < 64))
        {
            LOCAL_PRINTF("ERR: ETH BD Size Error, Cache Unsafe or Not Aligned!\n\r");
            return ANOS_ERROR;
        }
        if (ethBDUsed != 0x100000)
        {
            LOCAL_PRINTF("CWR: ETH BD Total Size != 1MBytes!, Unrelated Memeory Cache Disabled\n\r");
        }
        Xil_SetTlbAttributes(g_anosEth0TxDMAABD_mpd.m_baseAddr, STRONG_ORDERED);
        // Xil_SetTlbAttributes(g_anosEth0RxDMAABD_mpd.m_baseAddr, STRONG_ORDERED);
        // Xil_SetTlbAttributes(g_anosEth1TxDMAABD_mpd.m_baseAddr, STRONG_ORDERED);
        // Xil_SetTlbAttributes(g_anosEth1RxDMAABD_mpd.m_baseAddr, STRONG_ORDERED);

#if (ANOS_DEVICE_ETH0_ENABLE)
        //* ETH0 初始化
        anos_queue_init(g_eth0_txWaitTransQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth0_rxWaitProcQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth0_txWaitDoneQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth0_rxWaitRecvQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);

        //* Enable GEM0 clocks (required for AMP when Linux disables them)
        uint32_t aper = Xil_In32(0xF800012C);
        if (!(aper & 0x1))
        {
            XBSP_SLCR_UNLOCK();
            Xil_Out32(0xF800012C, aper | 0x41); // Enable GEM0_REF_CLK and GEM0_APB
            XBSP_SLCR_LOCK();
            volatile int i;
            for (i = 0; i < 1000; i++)
                ;
        }

        emacpsCfg_ptr = XEmacPs_LookupConfig(XBSP_EMACPS_0_DEVICE_ID);
        g_eth0_emac_devd.m_emacpsInst_ptr = &g_eth0;
        g_eth0_emac_devd.m_emacpsDevID = XBSP_EMACPS_0_DEVICE_ID;
        g_eth0_emac_devd.m_emacpsIntrID = XBSP_EMACPS_0_INTR_ID;
        g_eth0_emac_devd.m_emacpsSpeed = XBSP_EMACPS_PHY_SPEED_1000;
        g_eth0_emac_devd.m_isPhyFullDuplex = ANOS_TRUE;
        g_eth0_emac_devd.m_phyMode = XBSP_EMACPS_PHY_MODE_AN_NORMAL;
        g_eth0_emac_devd.m_phySpeed = g_eth0_emac_devd.m_emacpsSpeed;
        g_eth0_emac_devd.m_emacpsTxCallbackNum = 0;
        g_eth0_emac_devd.m_emacpsRxCallbackNum = 0;
        g_eth0_emac_devd.m_emacpsErrCallbackNum = 0;
        g_eth0_emac_devd.m_emacpsTxBDBufBaseaddr = ANOS_ETHERNET0_TX_BD_BASEADDR;
        g_eth0_emac_devd.m_emacpsTxBDBufSize = ANOS_ETHERNET0_TX_BD_BUFFER_SIZE;
        g_eth0_emac_devd.m_emacpsTxBDBufNum = ANOS_ETHERNET_BD_MAXNUM;
        g_eth0_emac_devd.m_emacpsRxBDBufBaseaddr = ANOS_ETHERNET0_RX_BD_BASEADDR;
        g_eth0_emac_devd.m_emacpsRxBDBufSize = ANOS_ETHERNET0_RX_BD_BUFFER_SIZE;
        g_eth0_emac_devd.m_emacpsRxBDBufNum = ANOS_ETHERNET_BD_MAXNUM;
        g_eth0_emac_devd.m_emacpsTxPktNum = 0;
        g_eth0_emac_devd.m_emacpsRxPktNum = 0;
        g_eth0_emac_devd.m_emacpsIntrPriority = 0x10;
        g_eth0_emac_devd.m_emacpsTxItHandler_ptr = XBSP_EMACPS_0_Tx_It_Handler;
        g_eth0_emac_devd.m_emacpsRxItHandler_ptr = XBSP_EMACPS_0_Rx_It_Handler;
        g_eth0_emac_devd.m_emacpsErrItHandler_ptr = XBSP_EMACPS_0_Err_It_Handler;

        g_eth0_emac_devd.m_emacpsQueue.m_txWaitTransQ_ptr = g_eth0_txWaitTransQ_ptr;
        g_eth0_emac_devd.m_emacpsQueue.m_txWaitDoneQ_ptr = g_eth0_txWaitDoneQ_ptr;
        g_eth0_emac_devd.m_emacpsQueue.m_rxWaitRecvQ_ptr = g_eth0_rxWaitRecvQ_ptr;
        g_eth0_emac_devd.m_emacpsQueue.m_rxWaitProcQ_ptr = g_eth0_rxWaitProcQ_ptr;

        uint32_t base = emacpsCfg_ptr->BaseAddress;
        uint32_t rev = Xil_In32(base + 0xFC);
        uint32_t ver = (rev >> 16) & 0xFFF;
        LOCAL_PRINTF("\nGEM Version: %d\n\r", ver);

        g_eth0_emac_devd.m_gem_version = ver;

        if (g_eth0_emac_devd.m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: This ETH0 Driver Only Support m_gem_version = 2\n\r");
            return ANOS_ERROR;
        }
        g_eth0_emac_devd.m_phyCtrld_ptr = &g_mv88e1512CtrdPS;
        g_eth0_emac_devd.m_phyTypeExpected = e_phyType_marvell;

        // 设备初始化
        xbsp_emacps_dev_init(&g_eth0_emac_devd, g_eth0_macAddr);
        // 配置 相应 PHY 设备
        XBSP_EMACPS_PHY_Sup_Cfg(&g_eth0_emac_devd,
                                _xbsp_mv88e1512_read_xil_for_g_eth0,
                                _xbsp_mv88e1512_write_xil_for_g_eth0,
                                _xbsp_mv88e1512_delay_for_g_eth0);
        // 配置 ETH 速率
        XEmacPs_SetOperatingSpeed(g_eth0_emac_devd.m_emacpsInst_ptr,
                                  g_eth0_emac_devd.m_emacpsSpeed);
        // 开启 GIC emacps 中断
        XScuGic_SetPriorityTriggerType(&g_scugic,
                                       g_eth0_emac_devd.m_emacpsIntrID,
                                       g_eth0_emac_devd.m_emacpsIntrPriority,
                                       0x01);
        XScuGic_Enable(&g_scugic, g_eth0_emac_devd.m_emacpsIntrID);
        // 开启 emacps 中断
        XBSP_EMACPS_It_Enable(&g_eth0_emac_devd);

        //* Reset 测试
        // XBSP_EMACPS_Reset(&g_eth0_emac_devd);
        // XBSP_EMACPS_Reset(&g_eth0_emac_devd);
        // XBSP_EMACPS_Reset(&g_eth0_emac_devd);

#endif

#if (ANOS_DEVICE_ETH1_ENABLE)
        //* ETH1 初始化
        anos_queue_init(g_eth1_txWaitTransQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth1_rxWaitProcQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth1_txWaitDoneQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        anos_queue_init(g_eth1_rxWaitRecvQ_ptr, ANOS_ETH_QUEUE_CAP, ANOS_QUEUE_PRIORITY_NULL);

        emacpsCfg_ptr = XEmacPs_LookupConfig(XBSP_EMACPS_1_DEVICE_ID);
        g_eth1_emac_devd.m_emacpsInst_ptr = &g_eth1;
        g_eth1_emac_devd.m_emacpsDevID = XBSP_EMACPS_1_DEVICE_ID;
        g_eth1_emac_devd.m_emacpsIntrID = XBSP_EMACPS_1_INTR_ID;
        g_eth1_emac_devd.m_emacpsSpeed = XBSP_EMACPS_PHY_SPEED_1000;
        g_eth1_emac_devd.m_isPhyFullDuplex = ANOS_TRUE;
        g_eth1_emac_devd.m_phyMode = XBSP_EMACPS_PHY_MODE_AN_NORMAL;
        g_eth1_emac_devd.m_phySpeed = g_eth1_emac_devd.m_emacpsSpeed;
        g_eth1_emac_devd.m_emacpsTxCallbackNum = 0;
        g_eth1_emac_devd.m_emacpsRxCallbackNum = 0;
        g_eth1_emac_devd.m_emacpsErrCallbackNum = 0;
        g_eth1_emac_devd.m_emacpsTxBDBufBaseaddr = ANOS_ETHERNET1_TX_BD_BASEADDR;
        g_eth1_emac_devd.m_emacpsTxBDBufSize = ANOS_ETHERNET1_TX_BD_BUFFER_SIZE;
        g_eth1_emac_devd.m_emacpsTxBDBufNum = ANOS_ETHERNET_BD_MAXNUM;
        g_eth1_emac_devd.m_emacpsRxBDBufBaseaddr = ANOS_ETHERNET1_RX_BD_BASEADDR;
        g_eth1_emac_devd.m_emacpsRxBDBufSize = ANOS_ETHERNET1_RX_BD_BUFFER_SIZE;
        g_eth1_emac_devd.m_emacpsRxBDBufNum = ANOS_ETHERNET_BD_MAXNUM;
        g_eth1_emac_devd.m_emacpsTxPktNum = 0;
        g_eth1_emac_devd.m_emacpsRxPktNum = 0;
        g_eth1_emac_devd.m_emacpsIntrPriority = 0x18;
        g_eth1_emac_devd.m_emacpsTxItHandler_ptr = XBSP_EMACPS_1_Tx_It_Handler;
        g_eth1_emac_devd.m_emacpsRxItHandler_ptr = XBSP_EMACPS_1_Rx_It_Handler;
        g_eth1_emac_devd.m_emacpsErrItHandler_ptr = XBSP_EMACPS_1_Err_It_Handler;

        g_eth1_emac_devd.m_emacpsQueue.m_txWaitTransQ_ptr = g_eth1_txWaitTransQ_ptr;
        g_eth1_emac_devd.m_emacpsQueue.m_txWaitDoneQ_ptr = g_eth1_txWaitDoneQ_ptr;
        g_eth1_emac_devd.m_emacpsQueue.m_rxWaitRecvQ_ptr = g_eth1_rxWaitRecvQ_ptr;
        g_eth1_emac_devd.m_emacpsQueue.m_rxWaitProcQ_ptr = g_eth1_rxWaitProcQ_ptr;

        g_eth1_emac_devd.m_gem_version = (Xil_In32(emacpsCfg_ptr->BaseAddress + 0xfc) >> 16 & 0xfff);
        if (g_eth1_emac_devd.m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: This ETH1 Driver Only Support m_gem_version = 2\n\r");
            return ANOS_ERROR;
        }
        g_eth1_emac_devd.m_phyCtrld_ptr = &g_mv88e1512CtrdPL;
        g_eth1_emac_devd.m_phyTypeExpected = e_phyType_marvell;

        // 设备初始化
        xbsp_emacps_dev_init(&g_eth1_emac_devd, g_eth1_macAddr);

        // 配置 相应 PHY 设备
        XBSP_EMACPS_PHY_Sup_Cfg(&g_eth1_emac_devd,
                                _xbsp_mv88e1512_read_xil_for_g_eth1,
                                _xbsp_mv88e1512_write_xil_for_g_eth1,
                                _xbsp_mv88e1512_delay_for_g_eth1);
        // 配置 ETH 速率
        LOCAL_PRINTF("WAR: ETH[%d] Set MAC curSpeed = %d\n\r",
                     g_eth1_emac_devd.m_emacpsDevID,
                     g_eth1_emac_devd.m_emacpsSpeed);
        XEmacPs_SetOperatingSpeed(g_eth1_emac_devd.m_emacpsInst_ptr,
                                  g_eth1_emac_devd.m_emacpsSpeed);
        // 设置PL转接器
        _critical_sec_start();
        XBSP_G2R_ETH1_MV88E1512_Config(&g_eth1_emac_devd, XBSP_G2R_PHY_ADDR);
        _critical_sec_end();

        // 开启 GIC emacps 中断
        XScuGic_SetPriorityTriggerType(&g_scugic,
                                       g_eth1_emac_devd.m_emacpsIntrID,
                                       g_eth1_emac_devd.m_emacpsIntrPriority,
                                       0x01);
        XScuGic_Enable(&g_scugic, g_eth1_emac_devd.m_emacpsIntrID);
        // 开启 emacps 中断
        XBSP_EMACPS_It_Enable(&g_eth1_emac_devd);

        XBSP_G2R_Dump(&g_eth1_emac_devd, XBSP_G2R_PHY_ADDR);
#endif

        return ANOS_EOK;
    }
    /**
     * @brief 关闭 Emacps 中断 (Disconnect)
     * @param f_emacps_d_ptr eth设备描述符指针
     * @note 关闭所有中断(Tx Rx Err)
     */
    anos_err_t XBSP_EMACPS_It_Disable(xbsp_emacps_devd_t *const f_emacps_d_ptr)
    {
        XScuGic_Disconnect(&g_scugic, f_emacps_d_ptr->m_emacpsIntrID);
    }

    /**
     * @brief 重新开启 Emacps 中断 (Connect)
     * @param f_emacps_d_ptr eth设备描述符指针
     * @note 开启所有中断(Tx Rx Err)
     */
    anos_err_t XBSP_EMACPS_It_Enable(xbsp_emacps_devd_t *const f_emacps_d_ptr)
    {
        anos_err_t r;
        r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic,
                                          f_emacps_d_ptr->m_emacpsIntrID,
                                          (Xil_InterruptHandler)XEmacPs_IntrHandler,
                                          f_emacps_d_ptr->m_emacpsInst_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Unable to connect ISR to interrupt controller\n\r");
            return ANOS_ERROR;
        }
    }

    /**
     * @brief 复位 Emacps
     * @param f_emacps_d_ptr eth设备描述符指针
     * @return anos_err_t
     * @note 但保留用户设置
     */
    anos_err_t XBSP_EMACPS_Reset(xbsp_emacps_devd_t *const f_emacps_d_ptr)
    {
        XEmacPs *tmpEmacpsInst_ptr;
        uint8_t macAddrSave[XEMACPS_MAC_ADDR_SIZE];
        XEmacPs_Bd bdTemplate;
        anos_err_t r;
        uint32_t RegCtrl;
        XEmacPs_Config *emacpsCfg_ptr = ANOS_NULL;

        if (f_emacps_d_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset NULL!\n\r");
            return ANOS_ERROR;
        }

        tmpEmacpsInst_ptr = f_emacps_d_ptr->m_emacpsInst_ptr;
        if (tmpEmacpsInst_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset NULL Inst!\n\r");
            return ANOS_ERROR;
        }

        //* 关闭中断 保存配置 并 复位EMAPS
        XEmacPs_Stop(tmpEmacpsInst_ptr);
        XBSP_EMACPS_It_Disable(f_emacps_d_ptr);
        XScuGic_Disable(&g_scugic, f_emacps_d_ptr->m_emacpsIntrID);
        XEmacPs_Reset(tmpEmacpsInst_ptr);

        //* 恢复配置
        // 设备配置获取和初始化
        emacpsCfg_ptr = XEmacPs_LookupConfig(f_emacps_d_ptr->m_emacpsDevID);
        r = XEmacPs_CfgInitialize(f_emacps_d_ptr->m_emacpsInst_ptr,
                                  emacpsCfg_ptr,
                                  emacpsCfg_ptr->BaseAddress);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: XEmacPs_CfgInitialize Error\n\r");
            return ANOS_ERROR;
        }

        r = xbsp_emacps_clk_setup(f_emacps_d_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: ETH CLK Reset Error!\n\r");
            return ANOS_ERROR;
        }

        // MAC地址设置
        r = XEmacPs_SetMacAddress(tmpEmacpsInst_ptr,
                                  macAddrSave,
                                  XBSP_EMACPS_MAC_ADDR_INDEX_1);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: ETH MAC Addr1 Set Error!\n\r");
            return ANOS_ERROR;
        }

        // 中断配置 (中断使能将位于本函数结尾)
        r = XEmacPs_SetHandler(tmpEmacpsInst_ptr,
                               XEMACPS_HANDLER_DMASEND,
                               (void *)f_emacps_d_ptr->m_emacpsTxItHandler_ptr,
                               f_emacps_d_ptr);
        r |= XEmacPs_SetHandler(tmpEmacpsInst_ptr,
                                XEMACPS_HANDLER_DMARECV,
                                (void *)f_emacps_d_ptr->m_emacpsRxItHandler_ptr,
                                f_emacps_d_ptr);
        r |= XEmacPs_SetHandler(tmpEmacpsInst_ptr,
                                XEMACPS_HANDLER_ERROR,
                                (void *)f_emacps_d_ptr->m_emacpsErrItHandler_ptr,
                                f_emacps_d_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: ETH Interrupt Handler Set Error!\n\r");
            return ANOS_ERROR;
        }

        //* 重新设置BD

        // l2 设置 Tx BD Ring
        XEmacPs_BdClear(&bdTemplate);
        XEmacPs_BdSetStatus(&bdTemplate, XEMACPS_TXBUF_USED_MASK);
        r = XEmacPs_BdRingCreate(&(XEmacPs_GetTxRing(tmpEmacpsInst_ptr)),
                                 f_emacps_d_ptr->m_emacpsTxBDBufBaseaddr,
                                 f_emacps_d_ptr->m_emacpsTxBDBufBaseaddr,
                                 XEMACPS_DMABD_MINIMUM_ALIGNMENT,
                                 ANOS_ETHERNET_BD_MAXNUM);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Error setting up TxBD space, BdRingCreate\n\r");
            return ANOS_ERROR;
        }
        r = XEmacPs_BdRingClone(&(XEmacPs_GetTxRing(tmpEmacpsInst_ptr)),
                                &bdTemplate,
                                XEMACPS_SEND);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Error setting up TxBD space, BdRingClone\n\r");
            return ANOS_ERROR;
        }

        // l2 设置 Rx BD Ring
        XEmacPs_BdClear(&bdTemplate);
        r = XEmacPs_BdRingCreate(&(XEmacPs_GetRxRing(tmpEmacpsInst_ptr)),
                                 f_emacps_d_ptr->m_emacpsRxBDBufBaseaddr,
                                 f_emacps_d_ptr->m_emacpsRxBDBufBaseaddr,
                                 XEMACPS_DMABD_MINIMUM_ALIGNMENT,
                                 ANOS_ETHERNET_BD_MAXNUM);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Error setting up RxBD space, BdRingCreate\n\r");
            return ANOS_ERROR;
        }

        r = XEmacPs_BdRingClone(&(XEmacPs_GetRxRing(tmpEmacpsInst_ptr)),
                                &bdTemplate,
                                XEMACPS_RECV);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Error setting up RxBD space, BdRingClone\n\r");
            return ANOS_ERROR;
        }

        // l2 重启 EMACPS 开启组播
        XEmacPs_SetOptions(f_emacps_d_ptr->m_emacpsInst_ptr,
                           XEMACPS_MULTICAST_OPTION | XEMACPS_PROMISC_OPTION);

        uint32_t RegNetCfg;
        uint32_t RegNewNetCfg;
        RegNetCfg = XEmacPs_ReadReg(f_emacps_d_ptr->m_emacpsInst_ptr->Config.BaseAddress,
                                    XEMACPS_NWCFG_OFFSET);
        RegNewNetCfg = RegNetCfg;
        RegNewNetCfg |= XEMACPS_NWCFG_COPYALLEN_MASK;
        RegNewNetCfg |= XEMACPS_NWCFG_MCASTHASHEN_MASK;

        // 如果配置变化则写入配置
        if (RegNetCfg != RegNewNetCfg)
        {
            XEmacPs_WriteReg(f_emacps_d_ptr->m_emacpsInst_ptr->Config.BaseAddress,
                             XEMACPS_NWCFG_OFFSET, RegNewNetCfg);
        }

        XEmacPs_Start(tmpEmacpsInst_ptr);

        // l2 设置 Reset Free Rx BD
        uint32_t ix;
        XEmacPs_Bd *curRxBD_ptr;
        anos_pktd_t *temp_pktd_ptr;
        XEmacPs_Bd *bdTemplate_rx;
        r = XEmacPs_BdRingAlloc(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)),
                                ANOS_ETH_INIT_BD_NUM,
                                &bdTemplate_rx);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Init Allocate BD(s) to rx hardware failed!\n\r");
        }

        curRxBD_ptr = bdTemplate_rx;
        for (ix = 0; ix < ANOS_ETH_INIT_BD_NUM; ix++)
        {
            temp_pktd_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, ANOS_ETH_MAX_PKT_LENGTH);

            if (temp_pktd_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: EMACPS_Reset: Init allocate Eth pktd failed!\n\r");
                return ANOS_ERROR;
            }
            anos_pktd_process_trace(temp_pktd_ptr, ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK);
            XEmacPs_BdSetAddressRx(curRxBD_ptr, &(temp_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            r = ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(temp_pktd_ptr, f_emacps_d_ptr->m_emacpsQueue.m_rxWaitRecvQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: EMACPS_Reset: Init enqueue Eth_Rx_Wait_RecvQ failed!\n\r");
                return ANOS_ERROR;
            }
            curRxBD_ptr = XEmacPs_BdRingNext(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)), curRxBD_ptr);
        }

        // l2 重设RX BD To HW
        r = XEmacPs_BdRingToHw(&(XEmacPs_GetRxRing(f_emacps_d_ptr->m_emacpsInst_ptr)), ANOS_ETH_INIT_BD_NUM, bdTemplate_rx);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: EMACPS_Reset: Init Rx Send BD(s) to rx hardware failed!\n\r");
            return ANOS_ERROR;
        }

        // l2 物理层 Reset

        // 配置 相应 PHY 设备
        XBSP_EMACPS_PHY_Sup_Cfg(f_emacps_d_ptr,
                                f_emacps_d_ptr->m_phyCtrld_ptr->m_mdioRead_fun,
                                f_emacps_d_ptr->m_phyCtrld_ptr->m_mdioWrite_fun,
                                f_emacps_d_ptr->m_phyCtrld_ptr->m_delayms_fun);
        // 配置 ETH 速率
        XEmacPs_SetOperatingSpeed(f_emacps_d_ptr->m_emacpsInst_ptr,
                                  f_emacps_d_ptr->m_emacpsSpeed);

        // l2 恢复中断
        XBSP_EMACPS_It_Enable(f_emacps_d_ptr);
        XScuGic_Enable(&g_scugic, f_emacps_d_ptr->m_emacpsIntrID);
    }

    /**
     * @brief 设置支持 emacps 的相关 PHY
     * @param f_emacps_d_ptr eth设备描述符指针
     * @param f_readFun 寄存器读函数
     * @param f_writeFun 寄存器写函数
     * @param f_delayFun ms延时函数
     * @return anos_err_t
     * @note 在 Board ADRV9361-7035 上是 ETH0 + MV88E1512
     */
    anos_err_t XBSP_EMACPS_PHY_Sup_Cfg(xbsp_emacps_devd_t *const f_emacps_d_ptr,
                                       xbsp_phy_mdio_read_fun_ptr f_readFun,
                                       xbsp_phy_mdio_write_fun_ptr f_writeFun,
                                       xbsp_phy_delayms_fun_ptr f_delayFun)
    {
        anos_err_t r;
        uint32_t phyAddrDetected = 32; // 32为无效地址

        if (f_emacps_d_ptr->m_gem_version != 2)
        {
            LOCAL_PRINTF("ERR: This ETH Driver Only Support m_gem_version = 2\n\r");
            return ANOS_ERROR;
        }

        //* 设置MDIO分频
        XEmacPs_SetMdioDivisor(f_emacps_d_ptr->m_emacpsInst_ptr, MDC_DIV_224);

        //* 等待 MDIO 时钟锁定
        xbsp_emacps_block_wait(XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ / 80);

        //* PHY 芯片配置 (MV88E1512)
        // 检测 PHY芯片
        phyAddrDetected = xbsp_emacps_det_phy(f_emacps_d_ptr);
        // 初始化 PHY芯片
        if (f_emacps_d_ptr->m_phyTypeExpected == e_phyType_marvell)
        {
            LOCAL_PRINTF("INF: MV88E1512 PHY Detected Addr = %d!\n\r", phyAddrDetected);
            r = XBSP_MV88E1512_Init(f_emacps_d_ptr->m_phyCtrld_ptr,
                                    phyAddrDetected,
                                    f_readFun,
                                    f_writeFun,
                                    f_delayFun);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: MV88E1512 Init Err!\n\r");
                return (ANOS_ERROR);
            }

            // 配置PHY芯片
            r = xbsp_emacps_marvell_tech_phy_cfg(f_emacps_d_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: EMACPS_PHY_Cfg: Error Setup Marvell Cfg!\n\r");
                return ANOS_ERROR;
            }

            if (f_emacps_d_ptr->m_phyMode != XBSP_EMACPS_PHY_MODE_LOOPBACK)
            {
                // 如果自动协商失败则更改时钟和速率配置
                uint32_t curSpeed;
                curSpeed = XBSP_MV88E1512_Get_Speed(f_emacps_d_ptr->m_phyCtrld_ptr);
                if (curSpeed != f_emacps_d_ptr->m_emacpsSpeed)
                {
                    LOCAL_PRINTF("CWR: ETH[%d] Reset curSpeed = %d\n\r",
                                 f_emacps_d_ptr->m_emacpsDevID,
                                 curSpeed);
                    f_emacps_d_ptr->m_emacpsSpeed = curSpeed;
                    f_emacps_d_ptr->m_phySpeed = curSpeed;
                    xbsp_emacps_clk_setup(f_emacps_d_ptr);
                }
                xbsp_mv88e1512_wait_real_link_up(f_emacps_d_ptr->m_phyCtrld_ptr, 800);
            }

            // 配置信息输出
            XBSP_MV88E1512_Dump(f_emacps_d_ptr->m_phyCtrld_ptr, ANOS_FALSE);
        }
        else if (f_emacps_d_ptr->m_phyTypeExpected == e_phyType_ti)
        {
            // 略
        }
        else if (f_emacps_d_ptr->m_phyTypeExpected == e_phyType_realtek)
        {
            // 略
        }
        else
        {
            LOCAL_PRINTF("ERR: EMACPS_PHY_Cfg: Unknow PHY Type!\n\r");
            return ANOS_ERROR;
        }

        if (f_emacps_d_ptr->m_phyCtrld_ptr->m_phyType != f_emacps_d_ptr->m_phyTypeExpected)
        {
            LOCAL_PRINTF("CWR: Not The Expected PHY Type!\n\r");
        }

        return ANOS_EOK;
    }
    /**
     * @brief ANOS_Pktd_Eth_Tx_Wait_TransQ_Deq
     * @param f_ethTransQ_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 默认中断屏蔽
     */
    anos_pktd_t *ANOS_Pktd_Eth_Tx_Wait_TransQ_Deq(anos_queue_eth_wait_trans_t *f_ethTransQ_ptr)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(f_ethTransQ_ptr);
        if (f_ethTransQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            // 尝试恢复队列
            anos_queue_clean(f_ethTransQ_ptr);
            f_ethTransQ_ptr->m_q_errCode = ANOS_QEOK;
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_TransQ Empty!\n\r");
            return ANOS_NULL;
        }
        _critical_sec_end();

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Eth_Tx_Wait_TransQ!\n\r");
            goto TAG_PKTD_Free;
        }

        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_TRANS_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_TransQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq
     * @param f_enqElem_ptr (anos_pktd_t *) 等待入队的 nptkd 指针
     * @param f_ethTransQ_ptr eth 等待发送队列(tx)
     * @return anos_err_t
     * @note 默认中断屏蔽
     */
    anos_err_t ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(anos_pktd_t *f_enqElem_ptr,
                                                anos_queue_eth_wait_trans_t *f_ethTransQ_ptr) //(Out It) ItMask
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_TransQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Eth_Tx_Wait_TransQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_FLOAT_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_TransQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(f_ethTransQ_ptr, f_enqElem_ptr);
        if (f_ethTransQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_TransQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_TRANS_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }
    /**
     * @brief ANOS_Pktd_Eth_Tx_Wait_DoneQ_Deq
     * @param f_ethDoneQ_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 默认中断屏蔽
     */
    anos_pktd_t *ANOS_Pktd_Eth_Tx_Wait_DoneQ_Deq(anos_queue_eth_wait_done_t *f_ethDoneQ_ptr)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(f_ethDoneQ_ptr);
        if (f_ethDoneQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            // 尝试恢复队列
            anos_queue_clean(f_ethDoneQ_ptr);
            f_ethDoneQ_ptr->m_q_errCode = ANOS_QEOK;
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_DoneQ Empty!\n\r");
            return ANOS_NULL;
        }
        _critical_sec_end();

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Eth_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }

        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_DONE_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_DoneQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        // anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }
    /**
     * @brief ANOS_Pktd_Eth_Tx_Wait_DoneQ_Enq
     * @param f_enqElem_ptr (anos_pktd_t *) 等待入队的 nptkd 指针
     * @param f_ethDoneQ_ptr eth 等待发送队列(tx)
     * @return anos_err_t
     * @note 默认中断屏蔽
     */
    anos_err_t ANOS_Pktd_Eth_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr,
                                               anos_queue_eth_wait_done_t *f_ethDoneQ_ptr) //(Out It) ItMask
    {

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_DoneQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Eth_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_DoneQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(f_ethDoneQ_ptr, f_enqElem_ptr);
        if (f_ethDoneQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Tx_Wait_DoneQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_DONE_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief ANOS_Pktd_Eth_Rx_Wait_RecvQ_Deq
     * @param f_ethRecvQ_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 默认中断屏蔽
     */
    anos_pktd_t *ANOS_Pktd_Eth_Rx_Wait_RecvQ_Deq(anos_queue_eth_wait_recv_t *f_ethRecvQ_ptr)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(f_ethRecvQ_ptr);
        if (f_ethRecvQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            // 尝试恢复队列
            anos_queue_clean(f_ethRecvQ_ptr);
            f_ethRecvQ_ptr->m_q_errCode = ANOS_QEOK;
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_RecvQ Empty!\n\r");
            return ANOS_NULL;
        }
        _critical_sec_end();

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Eth_Rx_Wait_RecvQ!\n\r");
            goto TAG_PKTD_Free;
        }

        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_RECV_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_RecvQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_RECV_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }
    /**
     * @brief ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq
     * @param f_enqElem_ptr (anos_pktd_t *) 等待入队的 nptkd 指针
     * @param f_ethRecvQ_ptr (anos_queue_eth_wait_proc_t *) 将要进入的接收等待处理队列
     * @return anos_err_t
     * @note 默认中断屏蔽
     */
    anos_err_t ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(anos_pktd_t *f_enqElem_ptr,
                                               anos_queue_eth_wait_recv_t *f_ethRecvQ_ptr) //(Out It) ItMask
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_RecvQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Eth_Rx_Wait_RecvQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_FLOAT_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_RecvQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(f_ethRecvQ_ptr, f_enqElem_ptr);
        if (f_ethRecvQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_RecvQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_RECV_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }
    /**
     * @brief ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq
     * @param f_ethRecvQ_ptr
     * @return r_pktd_ptr / ANOS_NULL
     * @note 默认中断屏蔽
     */
    anos_pktd_t *ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq(anos_queue_eth_wait_proc_t *f_ethRecvQ_ptr)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(f_ethRecvQ_ptr);
        if (f_ethRecvQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            // 尝试恢复队列
            anos_queue_clean(f_ethRecvQ_ptr);
            f_ethRecvQ_ptr->m_q_errCode = ANOS_QEOK;
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ Empty!\n\r");
            return ANOS_NULL;
        }
        _critical_sec_end();

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Eth_Rx_Wait_ProcQ!\n\r");
            goto TAG_PKTD_Free;
        }

        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_PROC_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_PROC_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }
    /**
     * @brief ANOS_Pktd_Eth_Rx_Wait_ProcQ_Enq
     * @param f_enqElem_ptr (anos_pktd_t *) 等待入队的 nptkd 指针
     * @param f_ethProcQ_ptr (anos_queue_eth_wait_proc_t *) 将要进入的接收等待处理队列
     * @return anos_err_t
     * @note 默认中断屏蔽
     */
    anos_err_t ANOS_Pktd_Eth_Rx_Wait_ProcQ_Enq(anos_pktd_t *f_enqElem_ptr,
                                               anos_queue_eth_wait_proc_t *f_ethProcQ_ptr) //(Out It) ItMask
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Eth_Rx_Wait_ProcQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_RECV_MASK)
        {
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(f_ethProcQ_ptr, f_enqElem_ptr);
        if (f_ethProcQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_PROC_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief ETH 0 Tx BDRing提交硬件
     * @param f_emacps_tx_d_ptr tx eth设备描述符指针
     * @param f_ethTransQ_ptr eth 等待发送队列(tx)
     * @param f_ethDoneQ_ptr eth 发送完成队列
     * @return anos_err_t
     * @note 使用 f_emacps_tx_d_ptr 发送 f_ethTransQ_ptr 内的包并且
     * 		放入 f_ethDoneQ_ptr 等待发送完成确认
     */
    anos_err_t XBSP_EMACPS_Tx_BDRing_To_Hw(xbsp_emacps_devd_t *const f_emacps_tx_d_ptr,
                                           anos_queue_eth_wait_trans_t *const f_ethTransQ_ptr,
                                           anos_queue_eth_wait_done_t *const f_ethDoneQ_ptr)
    {
        anos_err_t r;
        anos_pktd_t *temp_pktd_ptr;
        uint32_t eth_wait_trans_num;
        XEmacPs_BdRing *tx_bdring;
        XEmacPs_Bd *BD_TxPtr;
        XEmacPs_Bd *cur_TxPtr;
        uint32_t i;

        eth_wait_trans_num = anos_queue_get_used(f_ethTransQ_ptr);
        if (eth_wait_trans_num == 0)
        {
            // LOCAL_PRINTF("WAR")
            return ANOS_EOK;
        }
        tx_bdring = &(XEmacPs_GetTxRing(f_emacps_tx_d_ptr->m_emacpsInst_ptr));
        // 申请BD
        r = XEmacPs_BdRingAlloc(tx_bdring, eth_wait_trans_num, &BD_TxPtr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Allocate %d Eth Tx BDs failed!\n\r", eth_wait_trans_num);
            // free bd(s) thar has(have) been allocated.
            return ANOS_ERROR;
        }

        cur_TxPtr = BD_TxPtr;
        uint8_t *pktStartAddrU8_ptr = ANOS_NULL;
        uint8_t *pktEndAddrU8_ptr = ANOS_NULL;

        for (i = 0; i < eth_wait_trans_num; i++)
        {

            // single bd process
            temp_pktd_ptr = ANOS_Pktd_Eth_Tx_Wait_TransQ_Deq(f_ethTransQ_ptr);
            if (temp_pktd_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Eth_Tx_Wait_Trans queue is empty!\n\r");
                goto TAG_BDRingUnalloc;
            }

            XEmacPs_BdSetAddressTx(cur_TxPtr, &(temp_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            pktStartAddrU8_ptr = &(temp_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr);
            pktEndAddrU8_ptr = temp_pktd_ptr->m_payload_end_ptr; //->m_appload_end_ptr;
            XEmacPs_BdSetLength(cur_TxPtr, (uint32_t)(pktEndAddrU8_ptr - pktStartAddrU8_ptr + 1));
            XEmacPs_BdClearTxUsed(cur_TxPtr);
            XEmacPs_BdSetLast(cur_TxPtr);

            cur_TxPtr = XEmacPs_BdRingNext(tx_bdring, cur_TxPtr);

            ANOS_DCacheFlushRange(temp_pktd_ptr->m_pbuf_start_ptr, (temp_pktd_ptr->m_pbuf_end_ptr - temp_pktd_ptr->m_pbuf_start_ptr + 1));

            r = ANOS_Pktd_Eth_Tx_Wait_DoneQ_Enq(temp_pktd_ptr, f_ethDoneQ_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Enqueue Eth_Wait_DoneQ failed!\n\r");
                return ANOS_ERROR;
            }
        }

        // send BD(s) to HW
        r = XEmacPs_BdRingToHw(tx_bdring, eth_wait_trans_num, BD_TxPtr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Send BD(s) to tx hardware failed!\n\r");
            return ANOS_ERROR;
        }

        XEmacPs_Transmit(f_emacps_tx_d_ptr->m_emacpsInst_ptr);

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XEmacPs_BdRingUnAlloc(tx_bdring, eth_wait_trans_num, &BD_TxPtr);
        return ANOS_ERROR;
    }

    /**
     * @brief ETH 0 Rx BDRing提交硬件
     * @param f_emacps_rx_d_ptr rx eth设备描述符指针
     * @param f_ethRecvQ_ptr eth 等待处理队列(rx)
     * @return anos_err_t
     * @note 使用 f_emacps_rx_d_ptr 将 f_ethRecvQ_ptr 队列内的包 发送(DMA to Hw)
     */
    anos_err_t XBSP_EMACPS_Rx_BDRing_To_Hw(xbsp_emacps_devd_t *const f_emacps_rx_d_ptr,
                                           anos_queue_eth_wait_proc_t *const f_ethRecvQ_ptr)
    {
        uint32_t eth_wait_recv_num;
        anos_err_t r;
        anos_pktd_t *temp_pktd_ptr;
        XEmacPs_BdRing *Rx_BDring;
        XEmacPs_Bd *BD_RxPtr;
        XEmacPs_Bd *cur_RxPtr;
        uint32_t i;
        uint32_t freeBD_num;

        eth_wait_recv_num = anos_queue_get_used(f_ethRecvQ_ptr);
        if (eth_wait_recv_num == 0)
        {
            return ANOS_EOK;
        }

        Rx_BDring = &(XEmacPs_GetRxRing(f_emacps_rx_d_ptr->m_emacpsInst_ptr));

        freeBD_num = XEmacPs_BdRingGetFreeCnt(Rx_BDring);
        if (freeBD_num < eth_wait_recv_num)
        {
            LOCAL_PRINTF("ERR: There is not enough BD(s) for %d pktd(s) to receive!\n\r", eth_wait_recv_num);
            return ANOS_ERROR;
        }

        r = XEmacPs_BdRingAlloc(Rx_BDring, eth_wait_recv_num, &BD_RxPtr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Allocate %d Eth Tx BD(s) failed!\n\r");
            return ANOS_ERROR;
        }

        cur_RxPtr = BD_RxPtr;
        for (i = 0; i < eth_wait_recv_num; i++)
        {
            XEmacPs_BdSetAddressRx(cur_RxPtr, &(temp_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr));
            cur_RxPtr = XEmacPs_BdRingNext(Rx_BDring, cur_RxPtr);
        }

        r = XEmacPs_BdRingToHw(Rx_BDring, eth_wait_recv_num, BD_RxPtr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Send BD(s) to rx hardware failed!\n\r");
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XEmacPs_BdRingUnAlloc(Rx_BDring, eth_wait_recv_num, &BD_RxPtr);
        return ANOS_ERROR;
    }

    /**
     * @brief XBSP EMACPS 0 发送函数(包入队并 DMA to Hw)
     * @param f_emacps_tx_d_ptr emacps 描述符
     * @param f_pktd_ptr 待发送包描述符
     * @param f_src_addr 源地址
     * @param f_dst_addr 目的地址
     * @param f_type 包类型
     * @return anos_err_t
     * @note 包入队并 DMA to Hw
     * 		-//! 注意MAC层并不处理字节序
     */
    anos_err_t XBSP_EMACPS_0_Send(anos_pktd_t *f_pktd_ptr,
                                  uint8_t *f_dst_addr,
                                  uint16_t f_type)
    {
        return (xbsp_emacps_send(&g_eth0_emac_devd,
                                 f_pktd_ptr,
                                 g_eth0_macAddr,
                                 f_dst_addr,
                                 f_type));
    }

    /**
     * @brief XBSP EMACPS 0 接收函数(处理数据包入队并通过DMA传输到硬件)
     * @param f_pktd_pp 指向接收数据包指针的指针,用于存储接收到的数据包
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 接收成功
     *         - ANOS_ERROR: 接收失败,可能原因包括:
     *                       - 输入参数无效(f_pktd_pp 为 NULL)
     *                       - 硬件接收操作失败
     * @note 该函数用于从 EMACPS 0 设备接收数据包:
     *       - 数据包从 m_rxWaitProcQ_ptr 队列出队
     *       - 调用底层 xbsp_emacps_recv 函数完成硬件接收
     *       - 使用前需确保 g_eth0_emac_devd 已正确初始化
     */
    anos_err_t *XBSP_EMACPS_0_Recv(anos_pktd_t **f_pktd_pp)
    {
        anos_err_t r = ANOS_EOK;
        if (f_pktd_pp == ANOS_NULL)
        {
            *f_pktd_pp = ANOS_NULL;
            LOCAL_PRINTF("ERR: EMACPS_0_Recv Invalid\n\r");
            return ANOS_ERROR;
        }

        r = xbsp_emacps_recv(&g_eth0_emac_devd, f_pktd_pp);
        return (r);
    }

    /**
     * @brief XBSP EMACPS 1 发送函数(包入队并 DMA to Hw)
     * @param f_emacps_tx_d_ptr emacps 描述符
     * @param f_pktd_ptr 待发送包描述符
     * @param f_src_addr 源地址
     * @param f_dst_addr 目的地址
     * @param f_type 包类型
     * @return anos_err_t
     * @note 包入队并 DMA to Hw
     */
    anos_err_t XBSP_EMACPS_1_Send(anos_pktd_t *f_pktd_ptr,
                                  uint8_t *f_dst_addr,
                                  uint16_t f_type)
    {
        return (xbsp_emacps_send(&g_eth1_emac_devd,
                                 f_pktd_ptr,
                                 g_eth1_macAddr,
                                 f_dst_addr,
                                 f_type));
    }

    /**
     * @brief XBSP EMACPS 1 接收函数(处理数据包入队并通过DMA传输到硬件)
     * @param f_pktd_pp 指向接收数据包指针的指针,用于存储接收到的数据包
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 接收成功
     *         - ANOS_ERROR: 接收失败,可能原因包括:
     *                       - 输入参数无效(f_pktd_pp 为 NULL)
     *                       - 硬件接收操作失败
     * @note 该函数用于从 EMACPS 1 设备接收数据包:
     *       - 数据包从 m_rxWaitProcQ_ptr 队列出队
     *       - 调用底层 xbsp_emacps_recv 函数完成硬件接收
     *       - 使用前需确保 g_eth1_emac_devd 已正确初始化
     */
    anos_err_t *XBSP_EMACPS_1_Recv(anos_pktd_t **f_pktd_pp)
    {
        anos_err_t r = ANOS_EOK;
        if (f_pktd_pp == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: EMACPS_1_Recv Invalid\n\r");
            return ANOS_ERROR;
        }

        r = xbsp_emacps_recv(&g_eth1_emac_devd, f_pktd_pp);
        return (r);
    }

#ifdef __cplusplus
}
#endif // Compatible C++
