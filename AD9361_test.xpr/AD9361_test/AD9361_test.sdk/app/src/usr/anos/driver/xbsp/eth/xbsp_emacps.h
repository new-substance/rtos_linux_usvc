
//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-18 19:30:10
 * File Name: xbsp_emacps.h
 * Module Name: xbsp eth net ps driver
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-18
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __XBSP_EMACPS_H_PROTECT
#define __XBSP_EMACPS_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
#include "xemacps.h"
#include "xplatform_info.h"
#include "xbsp_scugic.h"
#include "anosqueue.h"
#include "anospktd.h"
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

#if (ANOS_DEVICE_ETH0_ENABLE != 1 && ANOS_DEVICE_ETH1_ENABLE != 1)
#error "ANOS No ETH Enabled!" // 至少需要初始化一个以太网
#endif

    /*-------------------------------------------------------*\
                            Define
    \*-------------------------------------------------------*/
    //* EMAC PHY 相关
    // 速率定义

#define XBSP_EMACPS_PHY_SPEED_1000 XBSP_PHY_SPEED_1000
#define XBSP_EMACPS_PHY_SPEED_100 XBSP_PHY_SPEED_100
#define XBSP_EMACPS_PHY_SPEED_10 XBSP_PHY_SPEED_10

    // PHY检测寄存器

#define XBSP_EMACPS_PHY_CTRL_REG XBSP_PHY_REG_BMCR
#define XBSP_EMACPS_PHY_STATUS_REG XBSP_PHY_REG_BMSR
#define XBSP_EMACPS_PHY_ID1_REG XBSP_PHY_REG_PHYIDR1
#define XBSP_EMACPS_PHY_ID2_REG XBSP_PHY_REG_PHYIDR2

/**
 * @brief EMACPS_PHY 回环模式
 * @note 需要同步设置回环寄存器
 */
#define XBSP_EMACPS_PHY_MODE_LOOPBACK (0)
/**
 * @brief EMACPS_PHY 普通模式(手动配置)
 * @note 未测试
 */
#define XBSP_EMACPS_PHY_MODE_NORMAL (1)
/**
 * @brief EMACPS_PHY 自动协商普通模式
 * @note 自动协商普通模式(注意选择自动协商模式时设备会尽可能选择最高的全双工配置)
 */
#define XBSP_EMACPS_PHY_MODE_AN_NORMAL (2)

    //* Configuration Security UniT Registers (CSU) [ZYNQ7000系列旧版没此外设]

#define XBSP_CSU_VER_ADDR (XPAR_CSU_BASEADDR + XPAR_CSU_VER_OFFSET)
#define XBSP_CSU_PLATFORM_MASK 0xF000
#define XBSP_CSU_PLATFORM_SILICON 0x0000

    //* (CRL)

#define XBSP_CRL_GEM_DIV_MASK 0x003F3F00
#define XBSP_CRL_GEM_1G_DIV0 0x00000C00
#define XBSP_CRL_GEM_1G_DIV1 0x00010000

    //* System Level Control Registers (SLCR)

/**/ #define XBSP_SLCR_LOCK_ADDR (XPS_SYS_CTRL_BASEADDR + 0x4)
/**/ #define XBSP_SLCR_UNLOCK_ADDR (XPS_SYS_CTRL_BASEADDR + 0x8)
/**/ #define XBSP_SLCR_GEM0_CLK_CTRL_ADDR (XPS_SYS_CTRL_BASEADDR + 0x140)
/**/ #define XBSP_SLCR_GEM1_CLK_CTRL_ADDR (XPS_SYS_CTRL_BASEADDR + 0x144)
/**/ #define XBSP_SLCR_GEM_CLK_DIV_MASK (0xFC0FC0FF) // 详见UG585 Register GEM0_CLK_CTRL Details [v1.12.1-P1591]
/**/ #define XBSP_SLCR_GEM_RST_CTRL_ADDR (XPS_SYS_CTRL_BASEADDR + 0x214)

    // SLCR 上锁和解锁

/**/ #define XBSP_SLCR_LOCK_KEY_VALUE 0x767B
/**/ #define XBSP_SLCR_UNLOCK_KEY_VALUE 0xDF0D
/**/ #define XBSP_SLCR_UNLOCK()                                                         \
    do                                                                                  \
    {                                                                                   \
        *(volatile unsigned int *)(XBSP_SLCR_UNLOCK_ADDR) = XBSP_SLCR_UNLOCK_KEY_VALUE; \
    } while (0)
/**/ #define XBSP_SLCR_LOCK()                                                       \
    do                                                                              \
    {                                                                               \
        *(volatile unsigned int *)(XBSP_SLCR_LOCK_ADDR) = XBSP_SLCR_LOCK_KEY_VALUE; \
    } while (0)

//* Gigabit Ethernet Controller Registers
#define XBSP_EMACPS_MODULE_ID_ADDR (XPAR_PS7_ETHERNET_0_BASEADDR + 0xFC)

//* EMACPS BD/Frame Parameter
#define XBSP_EMACPS_JUMBO_FRAME_SIZE 10240 //(Bytes) Tx BD Length is 14 Bits width (rx is 13/12 Bits)
#define XBSP_EMACPS_FRAME_HDR_SIZE 18      //(Bytes) 802.3 Mac Header Length

//* EMACPS 0 Parameter
#define XBSP_EMACPS_0_DEVICE_ID XPAR_XEMACPS_0_DEVICE_ID // - PS ETH0 设备ID
#define XBSP_EMACPS_0_INTR_ID XPS_GEM0_INT_ID            // - PS ETH0 中断ID
#define XBSP_EMACPS_1_DEVICE_ID XPAR_XEMACPS_1_DEVICE_ID // - PS ETH1 设备ID (ADRV板卡 PL)
#define XBSP_EMACPS_1_INTR_ID XPS_GEM1_INT_ID            // - PS ETH1 中断ID (ADRV板卡 PL)

/**
 * @brief MAC地址索引,对应了以太网协议中的地址1-4
 *  	- \b XBSP_EMACPS_MAC_ADDR_INDEX_1
 *  	- \b XBSP_EMACPS_MAC_ADDR_INDEX_2
 *  	- \b XBSP_EMACPS_MAC_ADDR_INDEX_3
 *  	- \b XBSP_EMACPS_MAC_ADDR_INDEX_4
 */
#define XBSP_EMACPS_MAC_ADDR_INDEX_1 (1U)
#define XBSP_EMACPS_MAC_ADDR_INDEX_2 (2U)
#define XBSP_EMACPS_MAC_ADDR_INDEX_3 (3U)
#define XBSP_EMACPS_MAC_ADDR_INDEX_4 (4U)

    /**
     * @brief 以太网等待发送队列定义
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, eth_wait_trans);
    /**
     * @brief 以太网等待发送完成队列定义
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, eth_wait_done);
    /**
     * @brief 以太网等待接收队列定义
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, eth_wait_recv);
    /**
     * @brief 以太网等待处理队列定义
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, eth_wait_proc);

    /**
     * @brief 以太网队列容量
     */
#define ANOS_ETH_QUEUE_CAP (4096U)
#if (ANOS_ETH_QUEUE_CAP > ANOS_ETHERNET_BD_MAXNUM)
#error "ANOS_ETH_QUEUE_CAP > ANOS_ETH_QUEUE_CAP!"
#endif

    /**
     * @brief 以太网接收数据包最大长度
     */
#define ANOS_ETH_MAX_PKT_LENGTH (1024U + 512U + 256U)

    /**
     * @brief 以太网收端初始化分配BD数
     */
#define ANOS_ETH_INIT_BD_NUM (2048)
#if ((ANOS_ETH_INIT_BD_NUM > ANOS_ETHERNET_BD_MAXNUM) || (ANOS_ETH_INIT_BD_NUM > ANOS_ETH_QUEUE_CAP) || (ANOS_ETH_INIT_BD_NUM > ANOS_PBUF_BUFFER_MAXNUM))
#error "ANOS_ETH_INIT_BD_NUM > ANOS_ETHERNET_BD_MAXNUM! or ANOS_ETH_INIT_BD_NUM > ANOS_ETH_QUEUE_CAP! or ANOS_ETH_INIT_BD_NUM > ANOS_PBUF_BUFFER_MAXNUM!"
#endif

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    typedef XEmacPs_Handler eth_it_handler_fun_ptr;
    typedef XEmacPs_ErrHandler eth_err_it_handler_fun_ptr;

    /**
     * @brief emacps 设备队列指针结构
     * @param xbsp_emacps_dev_queue
     *        有效参数:
     *        - \b m_txWaitTransQ_ptr 发送等待传输队列(用户放入)
     *        - \b m_txWaitDoneQ_ptr 发送完成队列(等待确认)
     *        - \b m_rxWaitRecvQ_ptr 等待传输队列(等待数据)
     *        - \b m_rxWaitProcQ_ptr 接收等待处理队列(用户取出)
     */
    typedef struct
    {
        anos_queue_eth_wait_trans_t *m_txWaitTransQ_ptr;
        anos_queue_eth_wait_done_t *m_txWaitDoneQ_ptr;
        anos_queue_eth_wait_recv_t *m_rxWaitRecvQ_ptr;
        anos_queue_eth_wait_proc_t *m_rxWaitProcQ_ptr;

    } xbsp_emacps_dev_queue;

    /**
     * @brief xbsp_emacps_devd_t
     * @param  m_emacpsInst_ptr EMACPS 实例指针
     * @param  m_emacpsDevID EMACPS 设备ID
     * @param  m_emacpsIntrID EMACPS 中断ID
     * @param  m_emacpsSpeed EMACPS 速度
     *        有效参数:
     *        - \b XBSP_EMACPS_PHY_SPEED_1G
     *        - \b XBSP_EMACPS_PHY_SPEED_100M
     *        - \b XBSP_EMACPS_PHY_SPEED_10M
     * @param  m_isPhyFullDuplex EMACPS 物理层是否全双工
     * @param  m_phyMode EMACPS 物理层模式
     *        有效参数:
     *        - \b XBSP_EMACPS_PHY_MODE_LOOPBACK
     *        - \b XBSP_EMACPS_PHY_MODE_NORMAL
     *        - \b XBSP_EMACPS_PHY_MODE_AN_NORMAL
     * @param  m_phySpeed EMACPS 物理层速率
     *        有效参数: 一般与 m_emacpsSpeed 相同
     *        - \b XBSP_EMACPS_PHY_SPEED_1G
     *        - \b XBSP_EMACPS_PHY_SPEED_100M
     *        - \b XBSP_EMACPS_PHY_SPEED_10M
     * @param  m_emacpsRxCallbackNum EMACPS 进入 Rx 中断处理函数的次数
     * @param  m_emacpsErrCallbackNum EMACPS 进入 Err 中断处理函数的次数
     * @param  m_emacpsBDBufBaseaddr BD存储池首地址
     * @param  m_emacpsBDBufSize BD存储池大小 (Byte)
     * @param  m_emacpsBDBufNum BD存储池块数
     * @param  m_emacpsTxPktNum DMA 发送包数
     * @param  m_emacpsRxPktNum DMA 接收包数
     * @param  m_emacpsIntrPriority 中断优先级
     * @param  m_emacpsTxItHandler_ptr Tx 中断处理函数 类型固定为 XEMACPS_HANDLER_DMASEND
     * @param  m_emacpsRxItHandler_ptr Rx 中断处理函数 类型固定为 XEMACPS_HANDLER_DMARECV
     * @param  m_emacpsErrItHandler_ptr Err 中断处理函数 类型固定为 XEMACPS_HANDLER_ERROR
     * @param  m_emacpsQueue EMACPS 数据队列指针结构体
     * @param  m_gem_version (注释位于结构体内部)
     * @param  m_gem_plantform (注释位于结构体内部)
     * @note XBSP EMACPS 设备描述符
     */
    typedef struct
    {
        XEmacPs *m_emacpsInst_ptr;
        uint32_t m_emacpsDevID;
        uint32_t m_emacpsIntrID;
        uint32_t m_emacpsSpeed;
        anos_bool_t m_isPhyFullDuplex;
        uint32_t m_phyMode;
        uint32_t m_phySpeed;
        volatile uint64_t m_emacpsTxCallbackNum;
        volatile uint64_t m_emacpsRxCallbackNum;
        volatile uint64_t m_emacpsErrCallbackNum;
        uint32_t m_emacpsTxBDBufBaseaddr;
        uint32_t m_emacpsTxBDBufSize; // In Byte
        volatile uint32_t m_emacpsTxBDBufNum;
        uint32_t m_emacpsRxBDBufBaseaddr;
        uint32_t m_emacpsRxBDBufSize; // In Byte
        uint32_t m_emacpsRxBDBufNum;
        volatile uint64_t m_emacpsTxPktNum;
        volatile uint64_t m_emacpsRxPktNum;
        uint8_t m_emacpsIntrPriority;
        eth_it_handler_fun_ptr m_emacpsTxItHandler_ptr;
        eth_it_handler_fun_ptr m_emacpsRxItHandler_ptr;
        eth_err_it_handler_fun_ptr m_emacpsErrItHandler_ptr;

        xbsp_emacps_dev_queue m_emacpsQueue;

        /**
         * @brief 以太网ID(包含ETH硬件信息/版本等)在 ZYNQ7000
         * 		中存储在 XBSP_EMACPS_MODULE_ID_ADDR (BaseAddress + 0xFC)
         * 		寄存器中
         * GemVersion 参数:标识 GEM 控制器的硬件版本,通常为 0x2(Zynq-7000)或 0x3/0x4(Zynq UltraScale+).
         *	规则:由 Xilinx 定义,随 IP 核更新递增,驱动根据其值适配功能.
         *	适配型号:Zynq-7000 和 Zynq UltraScale+ 的 GEM,支持 Marvell TI 等 PHY.
         *	建议:在配置 GEM 时,参考 TRM(UG585 或 UG1085)和设备树,确保驱动与硬件版本一致.
         */
        uint32_t m_gem_version;
        /**
         * @brief 以太网平台
         * fg_gem_version <= 2 通常对应较老的 Zynq-7000 系列,其硬件架构中可能没有 CSU 模块,
         * 						或者 CSU 的版本寄存器不可用/无意义
         * fg_gem_version > 2 表示 ZynqMP 或更新硬件,CSU 成为关键组件,因此读取其版本信息才
         * 						有意义
         * -//!! 注意:本驱动仅支持 = 2版本,故此成员不使用!
         */
        uint32_t m_gem_plantform;
        /**
         * @brief 相关PHY控制描述符指针
         */
        xbsp_phy_ctrld_t *m_phyCtrld_ptr;
        /**
         * @brief 期望的物理层类型
         * @note 如果和实际物理层类型不符会报 CWR
         */
        xbsp_phy_type_t m_phyTypeExpected;

    } xbsp_emacps_devd_t;

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern XEmacPs g_eth0;
    extern const uint8_t const g_eth0_macAddr[XEMACPS_MAC_ADDR_SIZE];
    extern xbsp_emacps_devd_t g_eth0_emac_devd;
    extern anos_queue_eth_wait_trans_t *g_eth0_txWaitTransQ_ptr;
    extern anos_queue_eth_wait_done_t *g_eth0_txWaitDoneQ_ptr;
    extern anos_queue_eth_wait_proc_t *g_eth0_rxWaitProcQ_ptr;
    extern anos_queue_eth_wait_recv_t *g_eth0_rxWaitRecvQ_ptr;

    extern XEmacPs g_eth1;
    extern const uint8_t const g_eth1_macAddr[XEMACPS_MAC_ADDR_SIZE];
    extern xbsp_emacps_devd_t g_eth1_emac_devd;
    extern anos_queue_eth_wait_trans_t *g_eth1_txWaitTransQ_ptr;
    extern anos_queue_eth_wait_done_t *g_eth1_txWaitDoneQ_ptr;
    extern anos_queue_eth_wait_proc_t *g_eth1_rxWaitProcQ_ptr;
    extern anos_queue_eth_wait_recv_t *g_eth1_rxWaitRecvQ_ptr;

    extern anos_err_t xbsp_emacps_dev_init(xbsp_emacps_devd_t *const f_emacps_d_ptr,
                                           uint8_t f_macAddr[XEMACPS_MAC_ADDR_SIZE]);
    extern anos_err_t XBSP_EMACPS_Init(void);
    extern anos_err_t XBSP_EMACPS_It_Disable(xbsp_emacps_devd_t *const f_emacps_d_ptr);
    extern anos_err_t XBSP_EMACPS_It_Enable(xbsp_emacps_devd_t *const f_emacps_d_ptr);
    extern anos_err_t XBSP_EMACPS_Reset(xbsp_emacps_devd_t *const f_emacps_d_ptr);
    extern anos_err_t XBSP_EMACPS_PHY_Sup_Cfg(xbsp_emacps_devd_t *const f_emacps_d_ptr,
                                              xbsp_phy_mdio_read_fun_ptr f_readFun,
                                              xbsp_phy_mdio_write_fun_ptr f_writeFun,
                                              xbsp_phy_delayms_fun_ptr f_delayFun);
    extern anos_pktd_t *ANOS_Pktd_Eth_Tx_Wait_TransQ_Deq(anos_queue_eth_wait_trans_t *f_ethTransQ_ptr);
    extern anos_err_t ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(anos_pktd_t *f_enqElem_ptr, anos_queue_eth_wait_trans_t *f_ethTransQ_ptr);
    extern anos_pktd_t *ANOS_Pktd_Eth_Tx_Wait_DoneQ_Deq(anos_queue_eth_wait_done_t *f_ethDoneQ_ptr);
    extern anos_err_t ANOS_Pktd_Eth_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr, anos_queue_eth_wait_done_t *f_ethDoneQ_ptr);
    extern anos_pktd_t *ANOS_Pktd_Eth_Rx_Wait_RecvQ_Deq(anos_queue_eth_wait_recv_t *f_ethRecvQ_ptr);
    extern anos_err_t ANOS_Pktd_Eth_Rx_Wait_RecvQ_Enq(anos_pktd_t *f_enqElem_ptr, anos_queue_eth_wait_recv_t *f_ethRecvQ_ptr);
    extern anos_pktd_t *ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq(anos_queue_eth_wait_proc_t *f_ethRecvQ_ptr);
    extern anos_err_t ANOS_Pktd_Eth_Rx_Wait_ProcQ_Enq(anos_pktd_t *f_enqElem_ptr, anos_queue_eth_wait_proc_t *f_ethProcQ_ptr);

    extern anos_err_t XBSP_EMACPS_Tx_BDRing_To_Hw(xbsp_emacps_devd_t *const f_emacps_tx_d_ptr,
                                                  anos_queue_eth_wait_trans_t *const f_ethTxQ_ptr,
                                                  anos_queue_eth_wait_done_t *const f_ethDoneQ_ptr);
    extern anos_err_t XBSP_EMACPS_Rx_BDRing_To_Hw(xbsp_emacps_devd_t *const f_emacps_rx_d_ptr,
                                                  anos_queue_eth_wait_proc_t *const f_ethRxQ_ptr);

    /**
     * @brief 检查 PHY 地址的有效性
     * @param f_phyAddr PHY 地址
     * @return anos_err_t 操作状态(ANOS_EOK 表示有效,ANOS_ERROR 表示无效)
     * @note MDIO 接口支持的 PHY 地址范围为 0-31,根据 GMII to RGMII IP 核配置,
     *       f_phyAddr 必须与 C_PHYADDR 设置一致且在有效范围内.
     */
    ANOS_INLINE anos_err_t xbsp_emacps_check_phy_addr(uint8_t f_phyAddr)
    {
        if (f_phyAddr > 31U)
        {
            LOCAL_PRINTF("ERR: PHY address %u exceeds valid range (0-31)\n\r", f_phyAddr);
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    extern anos_err_t XBSP_EMACPS_0_Send(anos_pktd_t *f_pktd_ptr,
                                         uint8_t *f_dst_addr,
                                         uint16_t f_type);
    extern anos_err_t *XBSP_EMACPS_0_Recv(anos_pktd_t **f_pktd_pp);
    extern anos_err_t XBSP_EMACPS_1_Send(anos_pktd_t *f_pktd,
                                         uint8_t *f_dst_addr,
                                         uint16_t f_type);
    extern anos_err_t *XBSP_EMACPS_1_Recv(anos_pktd_t **f_pktd_pp);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_ETH_H_PROTECT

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