//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-01 11:28:04
 * File Name: anospktd.h
 * Module Name: anos network packet description
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-01
 * ------------------
 * Description:
 * 网络包描述符相关代码,包含了网络包的数据结构,包调度管理等内容(包内容等函数在anospktgen.c/h内)
 *
 * 	N = ANOS_PBUF_BUFFER_MAXNUM			    		 anos_pktd_t
 * 													      ^
 * 							m_pktdNode				      |
 * 								 |					   /-----\
 *						   	   +-|-+ +---+ +---+        +---+ +---+ +---+
 *						   	   | V | |   | |   |        |   | |   | |   |
 * g_anosPktdList_ptr -> O <->* <-> * <-> * <-. . . -> * <-> * <-> * <----
 *							^  |   | |   | |   |        |   | |   | |   |   |
 *							|  |   | |   | |   |        |   | |   | |   |   |
 *							|  +---+ +---+ +---+        +---+ +---+ +---+   |
 *							|              anos_pktd_t x N               |
 *							-------------------------------------------------
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSNETPKT_H_PROTECT
#define __ANOSNETPKT_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anosmp.h"
#include "anostime.h"
#include "anoslist.h"
#include "anosqueue.h"
#include "anosethdef.h"
#include "anos80211def.h"
#include "ipv4.h"
#include "ipv6.h"
#include "udp.h"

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
                    Define/Enum/Union/Struct
    \*-------------------------------------------------------*/

/**
 * @brief 包处理状态追踪深度定义
 * @note 定义了包位置信息(pktd_proc_sts_t)要被追踪多少深度
 */
#define ANOS_PKTD_PROCESS_TRACE_DEEPTH 32U

/**
 * @note 各队列容量(初始化确定,小心内存溢出!)
 * 最小的包算20Bytes,一般调度器以50us(快速则是25us)的周期进行调度
 * 则缓冲支持的极限速率是 20B/50us * Cap = 3.2Mbps * 2048 = 6.4Gbsp
 * 这和底层 64bit-100MHz DMA速度匹配,故选择2048容量(你也可以选择开满)
 */
#define ANOS_RX_WAIT_ACKQ_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_RX_WAIT_PROCQ_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_RAT_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_CTRL0_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_CTRL1_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_CTRL2_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_CTRL3_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_DATA0_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_DATA1_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_DATA2_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_TRANSQ_DATA3_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)
#define ANOS_TX_WAIT_DONE_CAP (ANOS_PBUF_BUFFER_MAXNUM / 1 + 1)

/**
 * @note 包通信模式(Communication Mod)
 */
#define ANOS_PACKET_COMM_MOD_UNKNOWN 0U   /* Unknown */
#define ANOS_PACKET_COMM_MOD_HOST 1U      /* To us */
#define ANOS_PACKET_COMM_MOD_BROADCAST 2U /* To all */
#define ANOS_PACKET_COMM_MOD_MULTICAST 3U /* To group */
#define ANOS_PACKET_COMM_MOD_OTHERHOST 4U /* To someone else */
#define ANOS_PACKET_COMM_MOD_OUTGOING 5U  /* Outgoing of any type */
#define ANOS_PACKET_COMM_MOD_LOOPBACK 6U  /* MC/BRD frame looped back */

/**
 * @brief anos_pkt_set_pkt_comm_mod
 * @param f_pktd_ptr 网络包描述符
 * @param f_comm_mod 包通信模式
 *        有效参数:
 *        - \b ANOS_PACKET_COMM_MOD_UNKNOWN
 *        - \b ANOS_PACKET_COMM_MOD_HOST
 *        - \b ANOS_PACKET_COMM_MOD_BROADCAST
 *        - \b ANOS_PACKET_COMM_MOD_MULTICAST
 *        - \b ANOS_PACKET_COMM_MOD_OTHERHOST
 *        - \b ANOS_PACKET_COMM_MOD_OUTGOING
 *        - \b ANOS_PACKET_COMM_MOD_LOOPBACK
 * @note 设置网络包通信模式
 */
#define anos_pkt_set_pkt_comm_mod(f_pktd_ptr, f_comm_mod) ((f_pktd_ptr)->m_pktCommMod = f_comm_mod)

    /**
     * @brief anos_pkt_lsts_t 包位置(Location)状态
     */
    typedef uint32_t anos_pkt_lsts_t;

#define ANOS_PKTD_LOCATION_IS_IDLE_INP_BUF_MASK 0x00000000 // 刚申请到或在未使用链表中的包
#define ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK ANOS_BIT0    // 以太网接收包
#define ANOS_PKTD_LOCATION_IS_EMAC_TO_TRANS_MASK ANOS_BIT1 // 以太网待发送包
#define ANOS_PKTD_LOCATION_IS_RAT_RCVED_MASK ANOS_BIT2     // RAT接收包(单基带版本不使用)
#define ANOS_PKTD_LOCATION_IS_RAT_TO_TRANS_MASK ANOS_BIT3  // RAT待发送包
#define ANOS_PKTD_LOCATION_IS_CAT_RCVED_MASK ANOS_BIT4     // CAT接收包(单基带版本不使用)
#define ANOS_PKTD_LOCATION_IS_CAT_IN_QUEUE_MASK ANOS_BIT5  // CAT在发送队列中
#define ANOS_PKTD_LOCATION_IS_CAT_TO_TRANS_MASK ANOS_BIT6  // CAT待发送包
#define ANOS_PKTD_LOCATION_IS_RX_RCVED_MASK ANOS_BIT7      // 从PL基带经过滤器接收包

/**
 * @brief anos_pkt_set_pktlsts
 * @param f_pktd_ptr 网络包描述符
 * @param f_locaMask anos_pkt_lsts_t 包位置掩码
 *        有效参数:
 *        - \b ANOS_PKTD_LOCATION_IS_IDLE_INP_BUF_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_EMAC_RCVED_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_EMAC_TO_TRANS_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_RAT_RCVED_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_RAT_TO_TRANS_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_CAT_RCVED_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_CAT_IN_QUEUE_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_CAT_TO_TRANS_MASK
 *        - \b ANOS_PKTD_LOCATION_IS_RX_RCVED_MASK
 * @note 设置网络包位置状态
 */
#define anos_pkt_set_pkt_lsts(f_pktd_ptr, f_locaMask) ((f_pktd_ptr)->m_pktLSts = f_locaMask)

    /**
     * @brief anos_pkt_csts_t 包组份(Components)状态
     */
    typedef uint32_t anos_pkt_csts_t;

#define ANOS_PKTD_COMPONENTS_IDLE_DATA_MASK 0x00000000        // 刚申请到或在未使用链表中的包
#define ANOS_PKTD_COMPONENTS_WITH_APPLOAD_DATA_MASK ANOS_BIT0 // 带有用户负载的包
#define ANOS_PKTD_COMPONENTS_WITH_UDPHDR_DATA_MASK ANOS_BIT1  // 带有UDP头的包
#define ANOS_PKTD_COMPONENTS_WITH_IPHDR_DATA_MASK ANOS_BIT2   // 带有IP头的包
#define ANOS_PKTD_COMPONENTS_WITH_MACHDR_DATA_MASK ANOS_BIT3  // 带有802.11n MAC头的包
#define ANOS_PKTD_COMPONENTS_WITH_EMACHDR_DATA_MASK ANOS_BIT4 // 带有以太网(802.3)MAC头的包(eth mac hdr)
#define ANOS_PKTD_COMPONENTS_WITH_HPHYHDR_DATA_MASK ANOS_BIT5 // 带有混合物理头的包(hybrid phy hdr)

/**
 * @brief anos_pkt_add_pktpsts
 * @param f_pktd_ptr 网络包描述符
 * @param f_compMask anos_pkt_csts_t 包组份掩码
 *        有效参数:
 *        - \b ANOS_PKTD_COMPONENTS_WITH_APPLOAD_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_UDPHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_IPHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_MACHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_EMACHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_HPHYHDR_DATA_MASK
 * @return None
 * @note 追加网络包组份状态(追加 ANOS_PKTD_COMPONENTS_IDLE_DATA_MASK无效)
 */
#define anos_pkt_add_pkt_csts(f_pktd_ptr, f_compMask) ((f_pktd_ptr)->m_pktCSts |= f_compMask)

/**
 * @brief anos_pkt_set_pktpsts
 * @param f_pktd_ptr 网络包描述符
 * @param f_compMask anos_pkt_csts_t
 *        有效参数:
 *        - \b ANOS_PKTD_COMPONENTS_IDLE_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_APPLOAD_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_UDPHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_IPHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_MACHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_EMACHDR_DATA_MASK
 *        - \b ANOS_PKTD_COMPONENTS_WITH_HPHYHDR_DATA_MASK
 * @return None
 * @note 设置网络包组份状态
 */
#define anos_pkt_set_pkt_csts(f_pktd_ptr, f_compMask) ((f_pktd_ptr)->m_pktCSts = f_compMask)

    /**
     * @brief anos_pkt_psts_t 包协议(Protocol)状态
     */
    typedef uint32_t anos_pkt_psts_t;

#define ANOS_PKTD_PROTOCOL_IS_80211_PKT 0x00000000 // 802.11n协议包(无线)
#define ANOS_PKTD_PROTOCOL_IS_8023_PKT ANOS_BIT0   // 802.3以太网协议包(有线)
#define ANOS_PKTD_PROTOCOL_IS_USR_PKT ANOS_BIT1    // 用户自定义MAC层协议包
#define ANOS_PKTD_PROTOCOL_IS_OTHER_PKT ANOS_BIT2  // 其他用户自定义MAC层协议包

/**
 * @brief anos_pkt_set_pktpsts
 * @param f_pktd_ptr 网络包描述符
 * @param f_protMask anos_pkt_psts_t 包协议掩码
 *        有效参数:
 *        - \b ANOS_PKTD_PROTOCOL_IS_80211_PKT
 *        - \b ANOS_PKTD_PROTOCOL_IS_8023_PKT
 *        - \b ANOS_PKTD_PROTOCOL_IS_USR_PKT
 *        - \b ANOS_PKTD_PROTOCOL_IS_OTHER_PKT
 * @note 设置网络包位置状态
 */
#define anos_pkt_set_pkt_psts(f_pktd_ptr, f_protMask) ((f_pktd_ptr)->m_pktPSts = f_protMask)

    /**
     * @brief pktd_proc_sts_t 包描述符处理(Process)状态
     * @note 参考包调度visio图
     */
    typedef uint32_t pktd_proc_sts_t;

#define ANOS_PKTD_PROCESS_IN_PBUF_POOL_MASK 0x00000000                // 未申请的 PKTD
#define ANOS_PKTD_PROCESS_FLOAT_MASK ANOS_BIT0                        // 刚申请到的 PKTD
#define ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK ANOS_BIT1          // 在 等待DMA数据传输链表中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK ANOS_BIT2         // 被 POP出等待DMA数据传输链表的 PKTD
#define ANOS_PKTD_PROCESS_IN_RX_WAIT_ACK_QUEUE_MASK ANOS_BIT3         // 在 等待DMA数据传输确认队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK ANOS_BIT4        // 被 DEQ出等待DMA数据传输确认队列的 PKTD
#define ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK ANOS_BIT5        // 在 等待接收处理队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_RX_WAIT_PROC_QUEUE_MASK ANOS_BIT6       // 被 DEQ出等待接收处理队列的 PKTD (接收包处理轮询函数断言项)
#define ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK ANOS_BIT7         // 在 等待发送处理链表中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK ANOS_BIT8        // 被 POP出等待发送处理链表的 PKTD
#define ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK ANOS_BIT9   // 在 RAT等待发送队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK ANOS_BIT10 // 被 DEQ出RAT等待发送队列的 PKTD
#define ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_DONE_QUEUE_MASK ANOS_BIT10   // 在 RAT等待发送完成队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_DONE_QUEUE_MASK ANOS_BIT11  // 被 DEQ出RAT等待发送完成队列的 PKTD
#define ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK ANOS_BIT12  // 在 CAT等待发送队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK ANOS_BIT13 // 被 DEQ出CAT等待发送队列的 PKTD
#define ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK ANOS_BIT14   // 在 CAT等待发送完成队列中的 PKTD
#define ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK ANOS_BIT15  // 被 DEQ出CAT等待发送完成队列的 PKTD
#define ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_TRANS_MASK ANOS_BIT16        // 发端等待传输队列的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK ANOS_BIT17       // 发端已传输的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_DONE_MASK ANOS_BIT18         // 发端等待传输完成的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_RECV_MASK ANOS_BIT19         // 收端等待接收的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_RECV_MASK ANOS_BIT20        // 收端已接收的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_PROC_MASK ANOS_BIT21         // 收端等待处理的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_PROC_MASK ANOS_BIT22        // 收端处理过的 Eth PKTD
#define ANOS_PKTD_PROCESS_ETH2HA_MASK ANOS_PKTD_PROCESS_FLOAT_MASK    // 有线转无线 PKTD
#define ANOS_PKTD_PROCESS_HA2ETH_MASK ANOS_PKTD_PROCESS_FLOAT_MASK    // 无线转有线 PKTD

#define ANOS_PKTD_PROCESS_CAT_RESTRANS_MASK ANOS_BIT23 // CAT重传
/**
 * @brief PBUF起始地址偏移
 * @note 为了方便 ETH DMA 接收内存四字节对齐
 */
#define ANOS_PBUF_START_OFFSET_SIZE (2U + 8U)

/**
 * @brief anos_pkt_set_pktd_procsts
 * @param f_pktd_ptr 网络包描述符
 * @param f_procMask pktd_proc_sts_t 包描述符处理状态掩码
 *        有效参数:
 *        - \b ANOS_PKTD_PROCESS_IN_PBUF_POOL_MASK
 *        - \b ANOS_PKTD_PROCESS_FLOAT_MASK
 *        - \b ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK
 *        - \b ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK
 *        - \b ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK
 *        - \b ANOS_PKTD_PROCESS_OUT_RX_WAIT_PROC_QUEUE_MASK
 *        - \b ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK
 *        - \b ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK
 *        - \b ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK
 *        - \b ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASKs
 *        - \b ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK
 *        - \b ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK
 * 		  - \b ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK
 * 		  - \b ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_TRANS_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_DONE_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_RECV_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_RECV_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_PROC_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_PROC_MASK
 * 		  - \b ANOS_PKTD_PROCESS_ETH2HA_MASK
 * 		  - \b ANOS_PKTD_PROCESS_HA2ETH_MASK
 * @note 设置包描述符处理状态
 */
#define anos_pkt_set_pktd_procsts(f_pktd_ptr, f_ix, f_procMask) (((f_pktd_ptr)->m_pktd_proc_sts[f_ix]) = f_procMask)

    /**
     * @brief hybrid_phy_ctrl_t
     * @param m_hyPhyCtrlBytes 方便直接操作各个字节
     * @param m_g_phy_ctrl 兼容802.11g的物理控制头
     * @param m_n_phy_ctrl 兼容802.11n-ht的物理控制头
     * @note 混合接入物理层控制信息,此头与自定义物理头重叠,
     * 		也占据802.3MAC头前16Bytes位置
     */
    typedef struct
    {
        union
        {
            uint8_t m_hyPhyCtrlBytes[16];
            ieee80211g_phy_ctrl_t mu_g_phy_ctrl;
            ieee80211n_phy_ctrl_t mu_n_phy_ctrl;
        };

    } __anos_packed hybrid_phy_ctrl_t;

#define HYBRID_PHY_CTRL_LEN sizeof(hybrid_phy_ctrl_t)

    /**
     * @brief cat lowmac 重传信息结构体(发端)
     * @param m_needRetrans 是否需要进行重传
     * @param m_isRetrans 是否为重传包
     * @param m_needAck 是否需要ACK
     * @param m_retransNum 重传次数
     * @param m_retransNumMax 最大重传次数限制
     * @param m_retransTimeMax 最大重传等待时间
     * @param m_sn 发送标号
     * @param m_rn 接收标号
     * @note 未测试
     */
    typedef struct
    {
        anos_bool_t m_needRetrans;
        anos_bool_t m_isRetrans;
        anos_bool_t m_needAck;

        uint8_t m_retransNum;
        uint8_t m_retransNumMax;
        uint32_t m_retransTimeMax;

        uint16_t m_sn;
        uint16_t m_rn;
    } anos_retrans_ctr_t;

    // [12:0]  num_dma_symbol
    // [13]    pkt_need_ack
    // [17:14] retry_limit_nums
    // [20:18] queue_idx
    // [31:21] phy_tx_sn
    // [35:32] rate_signal_value
    // [39:36] cts_rate_signal_value
    // [55:40] cts_duration
    // [60:56] wave_type_def
    // [61]    cts_use_traffic_rate
    // [63:62] rts_cts_select

    typedef struct
    {
        uint64_t m_rat_dma_trans_num : 13;
        uint64_t m_rat_need_ack : 1;
        uint64_t m_rat_retrans_num : 4;
        uint64_t m_rat_queue_idx : 3;
        uint64_t m_rat_tx_sn : 11;
        uint64_t m_rat_rate_signal_value : 4;
        uint64_t m_rat_cts_rate_signal_value : 4;
        uint64_t m_rat_cts_duration : 16;
        uint64_t m_rat_wave_type_def : 5;
        uint64_t m_rat_cts_use_traffic_rate : 1;
        uint64_t m_rat_rts_cts_select : 2;

    } rat_cfg_hdr;

    /**
     * @brief Network Packet Description (PKTD), 网络包描述符
     * @param m_pktdNode 包描述符链表节点,用于将描述符链接到链表中
     * @param m_pbuf_start_offset_ptr Pbuf起始指针,缓冲区起始地址(初始化时确定)
     * @param m_hyPhyCtrl_ptr 物理头控制信息指针
     * @param mu_macHdr_ptr MAC头指针联合体,指向不同类型的MAC层头部
     *        有效成员:
     *        - \b ieee80211MacHdr_ptr 802.11 MAC头
     *        - \b ieee8023MacHdr_ptr 802.3 MAC头 (填充后)
     * @param mu_ipHdr_ptr IP头指针联合体,指向不同类型的IP层头部
     *        有效成员:
     *        - \b m_ipv6Hdr_ptr IPv6头指针
     *        - \b m_ipv4Hdr_ptr IPv4头指针
     * @param m_udpHdr_ptr UDP头指针,指向UDP头部
     * @param m_appload_start_ptr 应用负载起始指针,应用层数据的起始地址
     * @param m_apploadLen 应用负载长度,应用层数据的字节数
     * @param m_appload_end_ptr 应用负载结束指针,应用层数据的结束地址
     * @param m_emptyLen Pbuf尾部剩余部分长度,缓冲区未使用部分的字节数
     * @param m_pbuf_end_ptr Pbuf结束指针,缓冲区结束地址(初始化时确定)
     * @param m_payload_start_ptr 头后负载起始指针,头部后的负载数据起始地址(常作为alloc返回)
     * @param m_payloadLen 头后负载长度,头部后的负载数据字节数(常作为alloc返回)
     * @param m_payload_end_ptr 头后负载结束指针,头部后的负载数据结束地址(常作为alloc返回)
     * @param m_i_netdev_ptr 输入(input)网络设备 (anos_netdevd_t*)
     * @param m_o_netdev_ptr 输出(output)网络设备 (anos_netdevd_t*)
     * @param m_uid 描述符唯一ID,每个描述符的全局唯一标识符(初始化时确定)
     * @param m_isUsed 描述符使用状态,指示描述符是否被使用(1:使用,无法申请; 0:未使用,无法释放)
     * @param m_recOpTimestamp 最近操作时间戳,记录最近操作的时间(毫秒)
     * @param m_pktTransTime 包传输用时,记录包传输所花费的时间(单位未定义)
     * @param m_priority 包优先级,根据通信模式 位置状态和协议状态等计算得出
     * @param m_pktCommMod 包通信模式,指示包的通信方式
     * @param m_pktd_proc_sts PKTD处理状态,描述符的当前处理状态
     * @param m_pktLSts 包位置状态,指示包在网络中的位置
     * @param m_pktCSts 包组份状态,指示包的组成部分状态
     * @param m_pktPSts 包协议状态,指示包的协议栈状态
     * @param m_retrans_ctr 包重传控制,用于CAT Lowmac的重传机制
     * @note 网络包描述符; 未启用字段(如网络设备指针)已注释; 对齐要求为4字节
     */
    typedef struct
    {
        //* list node
        anos_list_t m_pktdNode; // 包描述符链表节点

        //* Pbuf description
        uint8_t *m_pbuf_start_ptr;        // pbuf起始指针(初始化确定)
        uint8_t *m_pbuf_start_offset_ptr; // pbuf起始指针+偏移(初始化确定)

        /**
         * @brief  ANOS RAT 配置头
         * @note CAT 和 RAT 向下传输的包的结构不同,RAT 需要多加一个 8 Bytes
         *       配置头, CAT 不传输这些数据
         */
        rat_cfg_hdr *m_rat_cfg_hdr_ptr;

        /**
         * @brief 802.11n物理头控制像信息(16Bytes)指针
         * @note 802.11实际上没有所谓物理头的说法,他们是根据前导码等组合而成的
         * 		因此这里的802.11物理头仅仅起占位作用,不用填写,其由物理层自动生成
         * 		但是帧对物理层的控制仍然需要考虑,因此引入了混合物理头,本质上是一段
         * 		C对物理层的控制信息,其兼容了802.11普通物理层和支持HT模式的物理层
         * 		这个字段内的某些值必须填写.
         */
        hybrid_phy_ctrl_t *m_hyPhyCtrl_ptr;

        union
        {
            ieee80211_mac_hdr_t *ieee80211MacHdr_ptr; // 802.11 MAC头
            anos_eth_pad_hdr_t *ieee8023MacHdr_ptr;   // 802.3 MAC头 (填充后)
        } mu_macHdr_ptr;                              // MAC头指针

        union
        {
            ipv6_hdr_t *m_ipv6Hdr_ptr; // ipv6头指针
            ipv4_hdr_t *m_ipv4Hdr_ptr; // ipv4头指针
        } mu_ipHdr_ptr;                // IP头指针

        udp_hdr_t *m_udpHdr_ptr; // UDP头指针

        uint8_t *m_appload_start_ptr; // APP负载起始指针
        uint16_t m_apploadLen;        // APP负载长度
        uint8_t *m_appload_end_ptr;   // APP负载结束指针
        uint16_t m_emptyLen;          // pbuf尾部剩余部分长度
        uint8_t *m_pbuf_end_ptr;      // pbuf结束指针(初始化确定)

        //* pkt generate para
        uint8_t *m_payload_start_ptr; // 头后负载起始指针(常作为alloc的返回)
        uint16_t m_payloadLen;        // 头后负载长度(常作为alloc的返回)
        uint8_t *m_payload_end_ptr;   // 头后负载结束指针(常作为alloc的返回)

        //* nework device
        void *m_i_netdev_ptr; // 输入(input)网络设备 (anos_netdevd_t*)
        void *m_o_netdev_ptr; // 输出(output)网络设备 (anos_netdevd_t*)

        //* pktd status
        uint32_t m_uid;       // 每个描述符的唯一ID(初始化确定)
        anos_bool_t m_isUsed; // 描述符使用(1:被使用 0:未使用 若被使用则无法被申请(正常申请后使用置位),若未使用则无法被释放(正常释放后使用复位))

        //* pkt status
        anos_time_t m_recOpTimestamp; // 最近操作时间戳 Recent operation timestamp (ms)
        anos_time_t m_pktTransTime;   // 包传输用时(/)
        uint8_t m_priority;           // 包优先级(通过m_pktCommMod m_pktLSts m_pktPSts 等参数计算出)

        uint8_t m_pktCommMod;                                            // 包通信模式
        pktd_proc_sts_t m_pktd_proc_sts[ANOS_PKTD_PROCESS_TRACE_DEEPTH]; // pktd 处理状态
        anos_pkt_lsts_t m_pktLSts;                                       // 包位置(Location)状态
        anos_pkt_csts_t m_pktCSts;                                       // 包组份(Components)状态
        anos_pkt_psts_t m_pktPSts;                                       // 包s协议(Protocol)状态
        anos_retrans_ctr_t m_retrans_ctr;                                // 包重传控制(CAT Lowmac)

    } __anos_align(4) anos_pktd_t;

#if 0

typedef struct
{
    anos_list_t m_pktdNode;                    // offset 0   (0x00), size 8
    uint8_t *m_pbuf_start_ptr;                 // offset 8   (0x08), size 4
    uint8_t *m_pbuf_start_offset_ptr;          // offset 12  (0x0C), size 4
    rat_cfg_hdr *m_rat_cfg_hdr_ptr;            // offset 16  (0x10), size 4
    hybrid_phy_ctrl_t *m_hyPhyCtrl_ptr;        // offset 20  (0x14), size 4
    union { ... } mu_macHdr_ptr;               // offset 24  (0x18), size 4
    union { ... } mu_ipHdr_ptr;                // offset 28  (0x1C), size 4
    udp_hdr_t *m_udpHdr_ptr;                   // offset 32  (0x20), size 4

    uint8_t *m_appload_start_ptr;              // offset 36  (0x24), size 4
    uint16_t m_apploadLen;                     // offset 40  (0x28), size 2
                                                // padding 2 bytes
    uint8_t *m_appload_end_ptr;                // offset 44  (0x2C), size 4
    uint16_t m_emptyLen;                       // offset 48  (0x30), size 2
                                                // padding 2 bytes
    uint8_t *m_pbuf_end_ptr;                   // offset 52  (0x34), size 4

    uint8_t *m_payload_start_ptr;              // offset 56  (0x38), size 4
    uint16_t m_payloadLen;                     // offset 60  (0x3C), size 2
                                                // padding 2 bytes
    uint8_t *m_payload_end_ptr;                // offset 64  (0x40), size 4

    void *m_i_netdev_ptr;                      // offset 68  (0x44), size 4
    void *m_o_netdev_ptr;                      // offset 72  (0x48), size 4

    uint32_t m_uid;                            // offset 76  (0x4C), size 4
    anos_bool_t m_isUsed;                      // offset 80  (0x50), size 1
                                                // padding 7 bytes (for 8-byte align of uint64_t)
    anos_time_t m_recOpTimestamp;              // offset 88  (0x58), size 8
    anos_time_t m_pktTransTime;                // offset 96  (0x60), size 8
    uint8_t m_priority;                        // offset 104 (0x68), size 1
    uint8_t m_pktCommMod;                      // offset 105 (0x69), size 1
                                                // padding 2 bytes
    pktd_proc_sts_t m_pktd_proc_sts[32];       // offset 108 (0x6C), size 128
    anos_pkt_lsts_t m_pktLSts;                 // offset 236 (0xEC), size 4
    anos_pkt_csts_t m_pktCSts;                 // offset 240 (0xF0), size 4
    anos_pkt_psts_t m_pktPSts;                 // offset 244 (0xF4), size 4
    anos_retrans_ctr_t m_retrans_ctr;          // offset 248 (0xF8), size 16
} anos_pktd_t;                                  // total size 264 (0x108)

如果你的 ARM32 工具链把 uint64_t 只按 4 字节对齐，则差异是：
1. m_recOpTimestamp 偏移变为 84
2. m_pktTransTime 偏移变为 92
3. m_priority 偏移变为 100
4. m_pktCommMod 偏移变为 101
5. m_pktd_proc_sts 偏移变为 104
6. m_pktLSts/m_pktCSts/m_pktPSts 偏移分别为 232/236/240
7. m_retrans_ctr 偏移为 244
8. sizeof(anos_pktd_t)=260

#endif

//* pkt 适配链表操作 (固定了 c_type l_name 参数)
#define anos_pkt_list_add_head(f_l_head_ptr, f_newNode_ptr) anos_list_add_head((f_l_head_ptr), (f_newNode_ptr))
#define anos_pkt_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_pkt_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_pkt_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_pkt_list_pop_tail(f_l_head_ptr) anos_list_pop_tail((f_l_head_ptr))
#define anos_pkt_list_insert_after(f_l_head_ptr, f_refNode_ptr, f_newNode_ptr) anos_list_insert_after((f_l_head_ptr), (f_refNode_ptr), (f_newNode_ptr))
#define anos_pkt_list_insert_before(f_l_head_ptr, f_refNode_ptr, f_newNode_ptr) anos_list_insert_before((f_l_head_ptr), (f_refNode_ptr), (f_newNode_ptr))
#define anos_pkt_list_replace(f_l_head_ptr, f_oldNode_ptr, f_newNode_ptr) anos_list_replace((f_l_head_ptr), (f_oldNode_ptr), (f_newNode_ptr))
#define anos_pkt_list_find_node(f_l_head_ptr, f_node_ptr) anos_list_find_node((f_l_head_ptr), (f_node_ptr))

// l2 以下宏定义大部分未使用故注释
#define anos_pkt_list_entry(l_ptr) anos_list_entry((l_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_foreach(l_head_ptr, iterator_ptr) anos_list_foreach((l_head_ptr), ((iterator_ptr)))
// #define anos_pkt_list_foreach_safe(l_head_ptr, iterator_ptr, tmpNode_ptr) anos_list_foreach_safe((l_head_ptr), (iterator_ptr), (tmpNode_ptr))
// #define anos_pkt_list_foreach_r(l_head_ptr, iterator_ptr) anos_list_foreach_r((l_head_ptr), (iterator_ptr))
// #define anos_pkt_list_foreach_safe_r(l_head_ptr, iterator_ptr, tmpNode_ptr) anos_list_foreach_safe_r((l_head_ptr), (iterator_ptr), (tmpNode_ptr))
// #define anos_pkt_list_first_entry(l_head_ptr) anos_list_first_entry((l_head_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_first_entry_safe(l_head_ptr) anos_list_first_entry_safe((l_head_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_last_entry(l_head_ptr) anos_list_last_entry((l_head_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_last_entry_safe(l_head_ptr) anos_list_last_entry_safe((l_head_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_pre_entry(l_head_ptr) anos_list_pre_entry((l_head_ptr), anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_next_entry(l_node_ptr) anos_list_next_entry(l_node_ptr, anos_pktd_t, m_pktdNode)
// #define anos_pkt_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry((l_head_ptr), anos_pktd_t, m_pktdNode, (c_iterator_ptr))
// #define anos_pkt_list_foreach_entry_r(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry_r((l_head_ptr), anos_pktd_t, m_pktdNode, (c_iterator_ptr))
#define anos_pkt_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_pktd_t, m_pktdNode, (c_iterator_ptr), (tmpC_ptr))
// #define anos_pkt_list_foreach_entry_safe_r(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe_r((l_head_ptr), anos_pktd_t, m_pktdNode, (c_iterator_ptr), (tmpC_ptr))
// #define anos_pkt_list_dump_entry_member(l_head_ptr, memb_name, format) anos_list_dump_entry_member((l_head_ptr), anos_pktd_t, m_pktdNode, memb_name, format)

/**
 * @brief 对 PKTD 的简单宏操作
 */

// 获取所指向的pbuf的有效长度(除Empty Mem之外的长度)
#define anos_pktd_get_pbuf_len(f_pktd_ptr) ((f_pktd_ptr)->m_payload_end_ptr - (f_pktd_ptr)->m_pbuf_start_offset_ptr + 1)

    /**
     * @brief anos pkt 优先级 ctrl0 最高 data3 最低
     */
    typedef enum anos_tx_queue_prority
    {
        e_txQ_priority_ctrl0 = ANOS_QUEUE_PRIORITY_0,
        e_txQ_priority_ctrl1 = ANOS_QUEUE_PRIORITY_1,
        e_txQ_priority_ctrl2 = ANOS_QUEUE_PRIORITY_2,
        e_txQ_priority_ctrl3 = ANOS_QUEUE_PRIORITY_3,
        e_txQ_priority_data0 = ANOS_QUEUE_PRIORITY_4,
        e_txQ_priority_data1 = ANOS_QUEUE_PRIORITY_5,
        e_txQ_priority_data2 = ANOS_QUEUE_PRIORITY_6,
        e_txQ_priority_data3 = ANOS_QUEUE_PRIORITY_7
    } anos_tx_queue_prority_t;

    /**
     * @brief anos 接收包处理队列模版
     * @param rcvq 队列名组份
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, rcvq);

    /**
     * @brief anos 接收包确认队列模版
     * @param rcv_ackq 队列名组份
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, rcv_ackq);

    /**
     * @brief anos cat 发送包处理队列模版
     * @param cat_transq 队列名组份
     * @note 共有 4 ctrl, 4 data 8个优先级, ctrl0 为最高, data3 为最低
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, cat_transq);

    /**
     * @brief anos rat 发送包处理队列模版
     * @param rat_transq 队列名组份
     * @note 共有 4 ctrl, 4 data 8个优先级, ctrl0 为最高, data3 为最低
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, rat_transq);

    /**
     * @brief anos cat 发送包发送完成队列模版
     * @param cat_doneq 队列名组份
     * @note
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, cat_doneq);

    /**
     * @brief anos rat 发送包发送完成队列模版
     * @param rat_doneq 队列名组份
     * @note
     */
    ANOS_QUEUE_CREAT_DEF(anos_pktd_t *, rat_doneq);
    /**
     * @brief anos_pktd_atype_t 申请 pkt 描述符的类型
     * @param 有效参数:
     *        - \b e_pktd_alloc_dbg	一般包括所有有效数据
     *        - \b e_pktd_alloc_transport_v4
     *        - \b e_pktd_alloc_transport_v6
     *        - \b e_pktd_alloc_network_v4
     *        - \b e_pktd_alloc_network_v6
     *        - \b e_pktd_alloc_8023mac
     *        - \b e_pktd_alloc_80211mac
     * 		  - \b e_pktd_alloc_hphy
     *        - \b e_pktd_alloc_phy
     * @note 此类型只影响返回的 pktd 内的指针的位置
     */
    typedef enum anos_pktd_alloc_type
    {
        e_pktd_alloc_dbg = 0,
        e_pktd_alloc_transport_v4,
        e_pktd_alloc_transport_v6,
        e_pktd_alloc_network_v4,
        e_pktd_alloc_network_v6,
        e_pktd_alloc_8023mac,
        e_pktd_alloc_80211mac,
        e_pktd_alloc_80211mac_manage,
        e_pktd_alloc_80211mac_ctrl_ba,
        e_pktd_alloc_80211mac_ctrl_bar,
        e_pktd_alloc_80211mac_ctrl,
        e_pktd_alloc_hphy,
        e_pktd_alloc_phy
    } anos_pktd_atype_t;

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    /**
     ** @brief 全局链表与全局队列extern
     */
    //* 链表
    // 网络包描述符链表头实例(池子)(in anospktd.c)
    extern anos_list_t g_anosPktdList;
    // 网络包描述符链表头指针(池子)(in anospktd.c)
    extern anos_list_t *g_anosPktdList_ptr;

    // 接收等待DMA传输链表头实例(in anospktd.c)
    extern anos_list_t g_anosRxWaitRcvList;
    // 接收等待DMA传输链表头指针(in anospktd.c)
    extern anos_list_t *g_anosRxWaitRcvList_ptr;

    // 发送等待CPU处理链表头实例(in anospktd.c)
    extern anos_list_t g_anosTxWaitProcList;
    // 发送等待CPU处理链表头指针(in anospktd.c)
    extern anos_list_t *g_anosTxWaitProcList_ptr;

    //* 队列
    // 接收等待CPU处理队列实例
    extern anos_queue_rcvq_t g_anosRxWaitProcQ;
    // 接收等待CPU处理队列指针
    extern anos_queue_rcvq_t *g_anosRxWaitProcQ_ptr;

    // 接收等待确认处理队列实例
    extern anos_queue_rcv_ackq_t g_anosRxWaitAckQ;
    // 接收等待确认处理队列指针
    extern anos_queue_rcv_ackq_t *g_anosRxWaitAckQ_ptr;

    // RAT 发送队列实例
    extern anos_queue_rat_transq_t g_anosTxWaitTransQ_rat;
    // RAT 发送队列指针
    extern anos_queue_rat_transq_t *g_anosTxWaitTransQ_rat_ptr;

    // RAT 发送完成队列指针
    extern anos_queue_rat_doneq_t *g_anosTxWaitDoneQ_rat_ptr;
    // CAT Ctrl 0 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_ctrl0;
    // CAT Ctrl 0 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_ctrl0_ptr;

    // CAT Ctrl 1 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_ctrl1;
    // CAT Ctrl 1 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_ctrl1_ptr;

    // CAT Ctrl 2 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_ctrl2;
    // CAT Ctrl 2 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_ctrl2_ptr;

    // CAT Ctrl 3 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_ctrl3;
    // CAT Ctrl 3 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_ctrl3_ptr;

    // CAT Data 0 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_data0;
    // CAT Data 0 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_data0_ptr;

    // CAT Data 1 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_data1;
    // CAT Data 1 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_data1_ptr;

    // CAT Data 2 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_data2;
    // CAT Data 2 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_data2_ptr;

    // CAT Data 3 发送队列实例
    extern anos_queue_cat_transq_t g_anosTxWaitTransQ_data3;
    // CAT Data 3 发送队列指针
    extern anos_queue_cat_transq_t *g_anosTxWaitTransQ_data3_ptr;

    // CAT 发送完成队列指针
    extern anos_queue_cat_doneq_t *g_anosTxWaitDoneQ_cat_ptr;
    /**
     * @brief anos pkt api extern
     * @note 所有链表与队列操作全部带有临界区保护
     */

    // 包描述符处理状态跟踪

    extern anos_err_t anos_pktd_process_trace(anos_pktd_t *f_pktd_ptr, anos_pkt_lsts_t f_recentLoc);

    // 初始化

    extern anos_err_t ANOS_Pktd_Init(void);

    // 内存申请和释放 (g_anosPktdList)

    extern anos_pktd_t *ANOS_Pktd_Alloc(anos_pktd_atype_t f_atype, uint16_t f_payloadLen);        //(In It) ItMask
    extern anos_err_t ANOS_Pktd_Free(anos_pktd_t *f_pktd_ptr);                                    //(In It) ItMask
    extern anos_pktd_t *ANOS_Pktd_Alloc_ItMask(anos_pktd_atype_t f_atype, uint16_t f_payloadLen); //(Out It) ItMask
    extern anos_err_t ANOS_Pktd_Free_ItMask(anos_pktd_t *f_pktd_ptr);                             //(Out It) ItMask

    // 接收等待传输链表操作 (g_anosRxWaitRcvList)

    extern anos_err_t ANOS_Pktd_Rx_Wait_RcvL_Add(anos_pktd_t *f_enqElem_ptr); //(In It) ItMask
    extern anos_pktd_t *ANOS_Pktd_Rx_Wait_RcvL_Pop(void);                     //(Out It) ItMask

    // 接收等待处理确认队列操作 (g_anosRxWaitAckQ)

    extern anos_err_t ANOS_Pktd_Rx_Wait_AckQ_Enq(anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_Rx_Wait_AckQ_Deq(void);                     //(In It) ItMask

    // 接收等待处理队列操作 (g_anosRxWaitProcQ)

    extern anos_err_t ANOS_Pktd_Rx_Wait_ProcQ_Enq(anos_pktd_t *f_enqElem_ptr); //(In It) ItMask
    extern anos_pktd_t *ANOS_Pktd_Rx_Wait_ProcQ_Deq(void);                     //(Out It) ItMask

    // 发送等待处理链表操作 (g_anosTxWaitProcList)

    extern anos_err_t ANOS_Pktd_Tx_Wait_ProcL_Add(anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_Tx_Wait_ProcL_Pop(void);                     //(Out It) ItMask

    // RAT 发送等待传输队列操作 (g_anosTxWaitTransQ_rat)

    extern anos_err_t ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq(anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_RAT_Tx_Wait_TransQ_Deq(void);                     //(Out It) ItMask

    // RAT 发送等待完成队列操作 (g_anosTxWaitDoneQ_rat_ptr)

    extern anos_err_t ANOS_Pktd_RAT_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_RAT_Tx_Wait_DoneQ_Deq(void);                     //(Out It) ItMask
    // CAT 发送等待传输队列操作 (g_anosTxWaitTransQ_ctrl0-3/data0-3)

    extern anos_err_t ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(anos_tx_queue_prority_t f_qPriority, anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_CAT_Tx_Wait_TransQ_Deq(anos_tx_queue_prority_t f_qPriority);                           //(Out It) ItMask

    // CAT 发送等待完成队列操作 (g_anosTxWaitDoneQ_cat_ptr)

    extern anos_err_t ANOS_Pktd_CAT_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr); //(Out It) ItMask
    extern anos_pktd_t *ANOS_Pktd_CAT_Tx_Wait_DoneQ_Deq(void);                     //(Out It) ItMask
#ifdef __cplusplus                                                                 // Compatible C++
}
#endif
#endif // endif __ANOSNETPKT_H_PROTECT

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
