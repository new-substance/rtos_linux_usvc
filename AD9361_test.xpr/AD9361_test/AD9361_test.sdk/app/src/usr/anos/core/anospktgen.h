//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-01 11:28:04
 * File Name: anospktgen.h
 * Module Name: anos pkt generator
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-01
 * ------------------
 * Description:
 * 生成包
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSPKTGEN_H_PROTECT
#define __ANOSPKTGEN_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anospktd.h"
#include "anos_hmacdef.h"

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
                    Define/Enum/Union/Struct
    \*-------------------------------------------------------*/

    // // [12:0]  num_dma_symbol
    // // [13]    pkt_need_ack
    // // [17:14] retry_limit_nums
    // // [20:18] queue_idx
    // // [31:21] phy_tx_sn
    // // [35:32] rate_signal_value
    // // [39:36] cts_rate_signal_value
    // // [55:40] cts_duration
    // // [60:56] wave_type_def
    // // [61]    cts_use_traffic_rate
    // // [63:62] rts_cts_select

    // typedef struct
    // {
    // 	uint64_t m_rat_dma_trans_num : 13;
    // 	uint64_t m_rat_need_ack : 1;
    // 	uint64_t m_rat_retrans_num : 4;
    // 	uint64_t m_rat_queue_idx : 3;
    // 	uint64_t m_rat_tx_sn : 11;
    // 	uint64_t m_rat_rate_signal_value : 4;
    // 	uint64_t m_rat_cts_rate_signal_value : 4;
    // 	uint64_t m_rat_cts_duration : 16;
    // 	uint64_t m_rat_wave_type_def : 5;
    // 	uint64_t m_rat_cts_use_traffic_rate : 1;
    // 	uint64_t m_rat_rts_cts_select : 2;

    // } rat_cfg_hdr;

    ANOS_INLINE anos_err_t anos_set_rat_cfg_hdr_tx_sn(anos_pktd_t *f_pktd_p, uint16_t f_sn)
    {
        if (f_pktd_p == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the pkt that is going to modify rat cfg hdr is NULL!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_p);
            return ANOS_ERROR;
        }

        if (f_pktd_p->m_isUsed == 0)
        {
            LOCAL_PRINTF("ERR: the pkt that is going to modify rat cfg hdr is not be used!\n\r");
            return ANOS_ERROR;
        }

        f_pktd_p->m_rat_cfg_hdr_ptr->m_rat_tx_sn = f_sn;

        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                            Phy Layer
    \*-------------------------------------------------------*/
#define PKTGEN_HY_PHY_CTRL_LEN (16U)
#define PKTGEN_HY_PHY_CTRL_OFFSET (0U)

#define PKTGEN_MAC_80211_HDR_LEN (ANOS_HIGH_MAC_80211_MAC_HDR_LEN)
#define PKTGEN_MAC_80211_MANAGE_HDR_LEN (ANOS_HIGH_MAC_80211_MAC_MANAGE_HDR_LEN)
#define PKTGEN_MAC_80211_HDR_OFFSET (PKTGEN_HY_PHY_CTRL_OFFSET + PKTGEN_HY_PHY_CTRL_LEN)

#define PKTGEN_MAC_8023_HDR_LEN (ANOS_HIGH_MAC_8023_MAC_HDR_LEN)
#define PKTGEN_MAC_8023_HDR_OFFSET (PKTGEN_HY_PHY_CTRL_OFFSET + PKTGEN_HY_PHY_CTRL_LEN)

#define PKTGEN_NET_IPV4_HDR_LEN (20U)
#define PKTGEN_NET_IPV4_HDR_OFFSET (PKTGEN_MAC_80211_HDR_OFFSET + PKTGEN_MAC_80211_HDR_LEN)

#define PKTGEN_NET_IPV6_HDR_LEN (40U)
#define PKTGEN_NET_IPV6_HDR_OFFSET (PKTGEN_MAC_80211_HDR_OFFSET + PKTGEN_MAC_80211_HDR_LEN)

#define PKTGEN_TRANS_UDP_V6_HDR_LEN (8U)
#define PKTGEN_TRANS_UDP_V6_HDR_OFFSET (PKTGEN_NET_IPV6_HDR_OFFSET + PKTGEN_NET_IPV6_HDR_LEN)

#define PKTGEN_TRANS_UDP_V4_HDR_LEN (8U)
#define PKTGEN_TRANS_UDP_V4_HDR_OFFSET (PKTGEN_NET_IPV4_HDR_LEN + PKTGEN_NET_IPV4_HDR_OFFSET)
#define CAT_LMAC_FCS_LENGTH (4U)
    /*-------------------------------------------------------*\
                            Phy Layer
    \*-------------------------------------------------------*/
    // /**
    //  * @brief PHY Header (16 bytes)
    //  *
    //  * - 11a:
    //  *		[ 2: 0] SIGNAL
    //  *		[ 4: 3] SERVICE (must be 0)
    //  *		[15: 5] Reserved (should be 0)
    //  *		[ N:16] MAC payload - first hdr byte at [16]
    //  * - 11n:
    //  *		[ 2: 0] L-SIG (same format as 11a SIGNAL)
    //  *		[ 8: 3] HT-SIG
    //  *		[10: 9] SERVICE (must be 0)
    //  *		[15:11] Reserved (should be 0)
    //  *		[ N:16] MAC payload - first hdr byte at [16]
    //  *
    //  */

#define PHY_HYBRID_HDR_MCS_OFFSET 0
#define PHY_HYBRID_HDR_LENGTH_OFFSET 0
#define PHY_HYBRID_HDR_PARITY_TAIL_OFFSET 2

#define PHY_HYBRID_HDR_LENGTH_LOW_OFFSET 5
#define PHY_HYBRID_HDR_LENGTH_HIGH_OFFSET 3
#define PHY_HYBRID_HDR_LENGTH_TOP_BIT_OFFSET 15

#define PHY_HYBRID_HDR_MCS_MASK 0x0f
#define PHY_HYBRID_HDR_LENGTH_LOW_MASK 0x07
#define PHY_HYBRID_HDR_PARITY_MASK 0x01
#define PHY_HYBRID_HDR_TAIL_MASK 0x81

#define PHY_DISTINGUISH_RAT_CAT_MASK (0x0c)
#define PHY_DISTINGUISH_RAT_CAT_IS_CAT_CFG ((uint8_t)ANOS_BIT2 | (uint8_t)ANOS_BIT3)
    /**
     * @brief 设置物理层混合头部中的MCS(调制与编码策略)字段
     * @param f_pbuf_ptr 包描述符指针,用于定位数据包缓冲区
     * @param f_hyPhyHdr_ptr 物理层头部缓冲区指针,必须已初始化
     * @param f_mcs 调制与编码策略索引,取值范围0-15(4位掩码)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效或指针位置错误
     * @note 该字段仅适用于802.11n及以上协议,影响OFDM调制方式和编码速率.
     */
    ANOS_INLINE anos_err_t pktgen_phy_set_hchdr_mcs(anos_pktd_t *const f_pbuf_ptr, uint8_t f_mcs)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_phy_set_hchdr_mcs: f_hyPhyHdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[PHY_HYBRID_HDR_MCS_OFFSET] = (uint8_t)(f_mcs)&PHY_HYBRID_HDR_MCS_MASK;
        return ANOS_EOK;
    }

    /**
     * @brief 设置物理层混合头部中的帧长度字段
     * @param f_pbuf_ptr 包描述符指针,用于定位数据包缓冲区
     * @param f_hyPhyHdr_ptr 物理层头部缓冲区指针,必须已初始化
     * @param f_len 总帧长度(单位:字节,包含物理层头部)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效或指针位置错误
     * @note 长度字段采用分片存储策略:
     *       - 低3位存储在第0字节的高5-7位
     *       - 中间8位存储在第1字节
     *       - 最高位存储在第2字节的最低位
     */
    ANOS_INLINE anos_err_t pktgen_phy_set_hchdr_len(anos_pktd_t *const f_pbuf_ptr, uint16_t f_len)
    {

        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_phy_set_hchdr_len: f_hyPhyHdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[PHY_HYBRID_HDR_LENGTH_OFFSET + 0] |= ((uint8_t)(f_len)&PHY_HYBRID_HDR_LENGTH_LOW_MASK) << PHY_HYBRID_HDR_LENGTH_LOW_OFFSET;
        f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[PHY_HYBRID_HDR_LENGTH_OFFSET + 1] = (uint8_t)((f_len) >> PHY_HYBRID_HDR_LENGTH_HIGH_OFFSET);
        f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[PHY_HYBRID_HDR_LENGTH_OFFSET + 2] = (uint8_t)((f_len) >> PHY_HYBRID_HDR_LENGTH_TOP_BIT_OFFSET);

        return ANOS_EOK;
    }

    // *设置校验码和尾部
    /**
     * @brief 设置物理层混合头部的校验码和尾部字段
     * @param f_pbuf_ptr 包描述符指针
     * @param f_hyPhyHdr_ptr 物理层头部缓冲区指针(需已初始化)
     * @return anos_err_t
     * @note 校验码和尾部字段由基带计算并填入,这里只需留下空间
     */
    ANOS_INLINE anos_err_t pktgen_phy_set_parity_tail(anos_pktd_t *const f_pbuf_ptr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_phy_set_hchdr_len: f_hyPhyHdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        uint32_t i;
        f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[PHY_HYBRID_HDR_PARITY_TAIL_OFFSET] &= PHY_HYBRID_HDR_PARITY_MASK;
        for (i = 3; i < PKTGEN_HY_PHY_CTRL_LEN; i++)
        {
            f_pbuf_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[i] = PHY_HYBRID_HDR_TAIL_MASK;
        }

        return ANOS_EOK;
    }

    extern anos_err_t pktgen_phy_hdr_gen(anos_pktd_t *f_pktd_ptr,
                                         uint8_t f_MCS,
                                         //   uint64_t f_cfg_data,
                                         uint8_t f_rat_queue_idx,
                                         uint8_t f_cts_MCS,
                                         uint16_t f_cts_duration,
                                         uint8_t f_wave_type_def,
                                         uint8_t f_cts_use_traffic_rate,
                                         uint8_t f_rts_cts_select);

    /*-------------------------------------------------------*\
                            MAC Layer
    \*-------------------------------------------------------*/
//* 802.11g Ndbps
#define ANOS_80211G_BPSK12_NDBPS (24U)
#define ANOS_80211G_BPSK34_NDBPS (36U)
#define ANOS_80211G_QPSK12_NDBPS (48U)
#define ANOS_80211G_QPSK34_NDBPS (72U)
#define ANOS_80211G_16QAM12_NDBPS (96U)
#define ANOS_80211G_16QAM34_NDBPS (144U)
#define ANOS_80211G_64QAM23_NDBPS (192U)
#define ANOS_80211G_64QAM34_NDBPS (216U)

//* 802.11g MCS
#define ANOS_80211G_BPSK12_MCS (0xB)
#define ANOS_80211G_BPSK34_MCS (0xF)
#define ANOS_80211G_QPSK12_MCS (0xA)
#define ANOS_80211G_QPSK34_MCS (0xE)
#define ANOS_80211G_16QAM12_MCS (0x9)
#define ANOS_80211G_16QAM34_MCS (0xD)
#define ANOS_80211G_64QAM23_MCS (0x8)
#define ANOS_80211G_64QAM34_MCS (0xC)

#define ANOS_OFDM_SIGNAL_DURATION_40M_LOG2 (1U)
#define ANOS_OFDM_SIGNAL_DURATION_20M_LOG2 (2U)
#define ANOS_OFDM_TAIL_BITS (6U)

//* 控制帧主类型
#define ANOS_CTRL_FRAME_MAIN_TYPE (0x4)

//* 数据帧主类型
#define ANOS_DATA_FRAME_MAIN_TYPE (0x8)

//* 管理帧主类型
#define ANOS_MANAGE_FRAME_MAIN_TYPE (0x0)

//* CAT 主类型
#define ANOS_CAT_FARME_MAIN_TYPE (0xc)
//* CAT 数据帧类型
#define ANOS_CAT_DATA_FRAME_TYPE (0x0c)

//* CAT BA 相关的管理帧(无需确认的功能帧)子类型
#define ANOS_BLOCK_NOACK_MANAGE_FRAME_SUB_TYPE (0xe)
//* CAT BA 相关的管理帧(需要确认的功能帧)子类型
#define ANOS_BLOCK_ACK_MANAGE_FRAME_SUB_TYPE (0xd)
//* CAT BA 相关的控制帧子类型
#define ANOS_BLOCK_ACK_CTRL_FRAME_SUB_TYPE (0x9)
#define ANOS_BLOCK_ACK_REQ_CTRL_FRAME_SUB_TYPE (0x8)

//* CAT ACK and Retrans
#define CAT_LMAC_ACK_PKT_PAYLOAD_LENGTH (CAT_LMAC_FCS_LENGTH)
#define CAT_LMAC_ACK_PKT_TYPE (0xdc)
#define CAT_LMAC_ACK_PKT_MCS ANOS_80211G_BPSK12_MCS
#define CAT_RETRANS_MAX_WAIT_TIME (100) // 单位ms
#define CAT_CTRL_FRAME_RETRANS_ATTRIBUTE (ANOS_FALSE)
#define CAT_CTRL_FRAME_RETRANS_MAX_NUM (0)
#define CAT_DATA_FRAME_RETRANS_ATTRIBUTE (ANOS_TRUE)
#define CAT_DATA_FRAME_RETRANS_MAX_NUM (5)
#define CAT_MANAGE_FRAME_RETRANS_ATTRIBUTE (ANOS_FALSE)
#define CAT_MANAGE_FRAME_RETRANS_MAX_NUM (0)
#define PKT_QOS_NEED_ACK (0x0000)
#define PKT_QOS_NOT_NEED_ACK (0x0010)

#define ANOS_PKT_NEED_ACK_MASK (0x0030)

//* RAT 控制字段
#define ANOS_HYBRID_ACCESS_RAT_CFG_LOWEST_BYTE_MASK (0x00000000000000ff)
#define ANOS_HYBRID_ACCESS_RAT_CFG_OFFSET (8U)
#define ANOS_HYBRID_ACCESS_RAT_CFG_BYTES_NUM (8U)

// Beacon 对应的配置头控制字段
#define ANOS_HYBRID_ACCESS_RAT_BEACON_CFG_DATA (0x0000000b00c8000a) // 0x0a, 0x00, 0xc8, 0x00, 0x0b, 0x00, 0x00, 0x00

//* 设置帧控制字段(2字节)
#define SINGLE_BIT_MASK 0x1
#define MAC_FRAME_CTRL_TYPE_MASK 0x3f
#define MAC_FRAME_CTRL_FLAG_MASK 0xff

//* 获取帧控制flag字段(1字节)
#define PKTGEN_MAC_80211_GET_FRAME_CONTROL_FLAGS(fc) ((uint8_t *)((char *)&(fc) + sizeof(fc.u)))
    /**
     * @brief 设置802.11 MAC帧控制字段(Frame Control Field)
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_type 帧类型与子类型,8位值(前4位类型,后4位子类型)
     *                   示例:
     *                   - 0x00: 管理帧-关联请求
     *                   - 0x08: 数据帧-QoS数据
     * @param f_flag 控制标志位,8位掩码
     *                   Bit定义:
     *                   - 0: To DS(发往分布式系统)
     *                   - 1: From DS(来自分布式系统)
     *                   - 2: More Fragments(多分片标识)
     *                   - 3: Retry(重传帧标识)
     *                   - 4: Power Management(电源管理模式)
     *                   - 5: More Data(更多数据缓存)
     *                   - 6: Protected Frame(加密保护标识)
     *                   - 7: Order(严格顺序传输)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_frm_ctrl(anos_pktd_t *const f_pbuf_ptr, uint8_t f_type, uint8_t f_flag)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_frm_ctrl: invalid error.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type = f_type;
        *PKTGEN_MAC_80211_GET_FRAME_CONTROL_FLAGS(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl) = f_flag;
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的持续时间(Duration)或标识(ID)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_dura_or_id 持续时间或标识值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_dura_or_id(anos_pktd_t *const f_pbuf_ptr, uint16_t f_dura_or_id)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_dura_or_id: invalid error.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_duration_id = f_dura_or_id;

        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的目标地址(Destination Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_addr1_ptr 指向目标地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_dest_addr(anos_pktd_t *const f_pbuf_ptr, uint8_t *f_addr1_ptr) // 地址1
    {
        uint32_t i;
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_dest_addr: invalid error.\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1[i] = f_addr1_ptr[i];
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的源地址(Source Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_addr2_ptr 指向源地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_src_addr(anos_pktd_t *const f_pbuf_ptr, uint8_t *f_addr2_ptr) // 地址2
    {
        uint32_t i;
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_src_addr: invalid error.\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_2[i] = f_addr2_ptr[i];
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的BSSID字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_addr3_ptr 指向BSSID地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_bssid(anos_pktd_t *const f_pbuf_ptr, uint8_t *f_addr3_ptr) // 地址3
    {
        uint32_t i;
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_bssid: invalid error.\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_3[i] = f_addr3_ptr[i];
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的序列控制(Sequence Control)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_seq_ctrl 序列控制值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_seq_ctrl(anos_pktd_t *const f_pbuf_ptr, uint16_t f_seq_ctrl)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_seq_ctrl: invalid error.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl = f_seq_ctrl;
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的第四地址(Address 4)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_addr4_ptr 指向第四地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_addr_4(anos_pktd_t *const f_pbuf_ptr, uint8_t *f_addr4_ptr)
    {
        uint32_t i;

        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_addr_4: invalid error.\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_4[i] = f_addr4_ptr[i];
        }

        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的QoS(Quality of Service)控制字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_qos QoS控制值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_qos(anos_pktd_t *const f_pbuf_ptr, uint16_t f_qos)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_qos: invalid error.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_qosCtrl = f_qos;
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 MAC头部中的HT(High Throughput)控制字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_ht HT控制值,32位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_80211_set_ht(anos_pktd_t *const f_pbuf_ptr, uint32_t f_ht)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_mac_80211_set_ht: f_ieee80211MacHdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_htCtrl = f_ht;
        return ANOS_EOK;
    }

    extern anos_err_t pktgen_mac_80211_set_manage_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                          uint8_t f_type,
                                                          uint8_t f_flag,
                                                          uint8_t f_MCS,
                                                          uint8_t *f_dst_addr,
                                                          uint8_t *f_bssid);
    extern anos_err_t pktgen_mac_80211_set_data_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                        uint8_t f_type,
                                                        uint8_t f_flag,
                                                        uint8_t f_MCS,
                                                        uint8_t *f_Ra_t,
                                                        uint8_t *f_bssid);
    extern anos_err_t pktgen_mac_80211_set_ctrl_rts_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                            uint8_t f_type,
                                                            uint8_t f_flag,
                                                            uint8_t f_MCS,
                                                            uint8_t *f_Ra_t,
                                                            uint8_t *f_Ta_t);
    extern anos_err_t pktgen_mac_80211_set_ctrl_cts_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                            uint8_t f_type,
                                                            uint8_t f_flag,
                                                            uint8_t f_MCS,
                                                            uint8_t *f_Ra_t);
    extern anos_err_t pktgen_mac_80211_set_ctrl_ack_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                            uint8_t f_type,
                                                            uint8_t f_flag,
                                                            uint8_t f_MCS,
                                                            uint8_t *f_Ra_t,
                                                            uint8_t *f_Ta_t);

    extern uint16_t pktgen_mac_80211_calculate_duration(anos_pktd_t *f_pktd_ptr, uint8_t f_MCS);

    /*-------------------------------------------------------*\
                            ETH MAC Layer
    \*-------------------------------------------------------*/

    /**
     * @brief 设置802.3 MAC头部中的目标地址字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_dst_addr 指向目标地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_8023_set_dst_addr(anos_pktd_t *f_pbuf_ptr, uint8_t *f_dst_addr)
    {
        uint32_t i;
        if (f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr == ANOS_NULL || f_dst_addr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the eth addr or dst addr is empty in eth_set_dst_addr !\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr[i] = f_dst_addr[i];
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.3 MAC头部中的源地址字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_src_addr 指向源地址的字节数组指针(6字节,MAC地址长度)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_8023_set_src_addr(anos_pktd_t *f_pbuf_ptr, uint8_t *f_src_addr)
    {
        uint32_t i;
        if (f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_src_addr == ANOS_NULL || f_src_addr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the eth addr or src addr is empty in eth_set_src_addr !\n\r");
            return ANOS_ERROR;
        }
        for (i = 0; i < ANOS_HIGH_MAC_ADDR_MAXLEN; i++)
        {
            f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_src_addr[i] = f_src_addr[i];
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.3 MAC头部中的类型字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_type 类型值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_mac_8023_set_type(anos_pktd_t *f_pbuf_ptr, uint16_t f_type)
    {
        if (&(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr) == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the eth addr is empty in eth_set_type_Addr !\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type = f_type;
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                            Net Layer
    \*-------------------------------------------------------*/

    /*---------------------------*\
                IPV4
    \*---------------------------*/

    /**
     * @brief 设置IPv4头部中的版本(Version)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_version 版本号,8位无符号整数(通常为4表示IPv4)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_version(anos_pktd_t *const f_pbuf_ptr, uint8_t f_version)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_version: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->version = f_version;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的IHL(Internet Header Length)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_ihl IHL值,8位无符号整数,表示头部长度(以4字节为单位)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_ihl(anos_pktd_t *const f_pbuf_ptr, uint8_t f_ihl)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_ihl: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->ihl = f_ihl;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的TOS(Type of Service)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_tos TOS值,8位无符号整数,表示服务类型
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_tos(anos_pktd_t *const f_pbuf_ptr, uint8_t f_tos)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_tos: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->tos = f_tos;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的总长度(Total Length)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param tot_len 总长度值,16位无符号整数,表示数据包总长度(包括头部和数据)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_tot_len(anos_pktd_t *const f_pbuf_ptr, uint16_t tot_len)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_tot_len: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->tot_len = tot_len;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的TTL(Time to Live)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_ttl TTL值,8位无符号整数,表示最大存活时间(跳数)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_ttl(anos_pktd_t *const f_pbuf_ptr, uint8_t f_ttl)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_tot_len: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->ttl = f_ttl;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的协议(Protocol)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_protocol 协议值,8位无符号整数,表示上层协议类型(如TCP UDP)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_protocol(anos_pktd_t *const f_pbuf_ptr, uint8_t f_protocol)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_tot_len: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->protocol = f_protocol;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的源地址(Source Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_src_addr 源地址值,ip_addr_t类型,表示IPv4源地址
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_src_addr(anos_pktd_t *const f_pbuf_ptr, ip_addr_t f_src_addr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_src_addr: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }

        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->src_addr = f_src_addr;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的目的地址(Destination Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_dest_addr 目的地址值,ip_addr_t类型,表示IPv4目的地址
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_dest_addr(anos_pktd_t *const f_pbuf_ptr, ip_addr_t f_dest_addr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_dest_addr: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->dest_addr = f_dest_addr;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv4头部中的分片偏移(Fragment Offset)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_frag_offset 分片偏移值,16位无符号整数,表示分片偏移量(以8字节为单位)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv4_set_frag_offset(anos_pktd_t *const f_pbuf_ptr, uint16_t f_frag_offset)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv4_set_frag_offset: f_ipv4_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr->frag_offset = f_frag_offset;
        return ANOS_EOK;
    }

    /*---------------------------*\
                IPV6
    \*---------------------------*/

    /**
     * @brief 设置IPv6头部中的版本(Version) 流量类(Traffic Class)和流标签(Flow Label)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_v 版本号,32位无符号整数(通常为6表示IPv6)
     * @param f_tc 流量类值,32位无符号整数,表示流量类别
     * @param f_fl 流标签值,32位无符号整数,表示流标签
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_vtcfl(anos_pktd_t *const f_pbuf_ptr, uint32_t f_v, uint32_t f_tc, uint32_t f_fl)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_vtcfl: f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->v_tc_fl = anos_htonl(((f_v & 0xF) << 28) | ((f_tc & 0xFF) << 20) | (f_fl & 0xFFFFF));
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv6头部中的有效载荷长度(Payload Length)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_plen 有效载荷长度值,16位无符号整数,表示有效载荷长度(不包括头部)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_payload_len(anos_pktd_t *const f_pbuf_ptr, uint16_t f_plen)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_payload_len:ipv6 f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->plen = f_plen;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv6头部中的下一个头部(Next Header)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_next_hdr 下一个头部值,8位无符号整数,表示下一个头部类型
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_next_hdr(anos_pktd_t *const f_pbuf_ptr, uint8_t f_next_hdr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_next_hdr:ipv6 f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->next_hdr = f_next_hdr;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv6头部中的跳数限制(Hop Limit)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_hop_limit 跳数限制值,8位无符号整数,表示最大跳数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_hop_limit(anos_pktd_t *const f_pbuf_ptr, uint8_t f_hop_limit)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_hop_limit:ipv6 f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->hop_lim = f_hop_limit;
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv6头部中的目的地址(Destination Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_dest_ptr 指向IPv6目的地址的指针
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_dest_addr(anos_pktd_t *const f_pbuf_ptr, const ipv6_addr_t *f_dest_ptr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_dest_addr:ipv6 f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        ipv6_addr_copy(f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->dest_addr, *f_dest_ptr);
        return ANOS_EOK;
    }

    /**
     * @brief 设置IPv6头部中的源地址(Source Address)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_src_ptr 指向IPv6源地址的指针
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_net_ipv6_set_src_addr(anos_pktd_t *const f_pbuf_ptr, const ipv6_addr_t *f_src_ptr)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_net_ipv6_set_src_addr:ipv6 f_ipv6_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        ipv6_addr_copy(f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr->src_addr, *f_src_ptr);
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                            Trans Layer
    \*-------------------------------------------------------*/

    /*--------------------------*\
                UDP
    \*--------------------------*/

#define PKTGEN_TRANS_UDP_V6_HDR_LEN (8U)
#define PKTGEN_TRANS_UDP_V6_HDR_OFFSET (PKTGEN_NET_IPV6_HDR_OFFSET + PKTGEN_NET_IPV6_HDR_LEN)

#define PKTGEN_TRANS_UDP_V4_HDR_LEN (8U)
#define PKTGEN_TRANS_UDP_V4_HDR_OFFSET (PKTGEN_NET_IPV4_HDR_LEN + PKTGEN_NET_IPV4_HDR_OFFSET)

    /**
     * @brief 设置UDP头部中的源端口(Source Port)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_local_port 源端口值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_trans_udp_set_src_port(anos_pktd_t *const f_pbuf_ptr, uint16_t f_local_port)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_trans_udp_set_src_port:f_udp_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->m_udpHdr_ptr->src_port = f_local_port;
        return ANOS_EOK;
    }

    /**
     * @brief 设置UDP头部中的目的端口(Destination Port)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_remote_port 目的端口值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_trans_udp_set_dest_port(anos_pktd_t *const f_pbuf_ptr, uint16_t f_remote_port)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_trans_udp_set_dest_port:f_udp_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->m_udpHdr_ptr->dest_port = f_remote_port;
        return ANOS_EOK;
    }

    /**
     * @brief 设置UDP头部中的长度(Length)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_plen 长度值,16位无符号整数,表示UDP数据包总长度(包括头部和数据)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_trans_udp_set_plen(anos_pktd_t *const f_pbuf_ptr, uint16_t f_plen)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_trans_udp_set_plen:f_udp_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->m_udpHdr_ptr->len = f_plen;
        return ANOS_EOK;
    }

    /**
     * @brief 设置UDP头部中的校验和(Checksum)字段
     * @param f_pbuf_ptr 包描述符指针,指向数据包缓冲区
     * @param f_chksum 校验和值,16位无符号整数
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 设置成功
     *         - ANOS_ERROR: 输入参数无效
     */
    ANOS_INLINE anos_err_t pktgen_trans_udp_set_chksum(anos_pktd_t *const f_pbuf_ptr, uint16_t f_chksum)
    {
        if (f_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:pktgen_trans_udp_set_chksum:f_udp_hdr_ptr is a nullptr.\n\r");
            return ANOS_ERROR;
        }
        f_pbuf_ptr->m_udpHdr_ptr->chksum = f_chksum;
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                    convergence layer(弃用)
    \*-------------------------------------------------------*/

    // // #define PKTGEN_LTP_V4_HDR_LEN (6U)
    // // #define PKTGEN_LTP_V4_HDR_OFFSET (PKTGEN_TRANS_UDP_V4_HDR_OFFSET + PKTGEN_TRANS_UDP_V4_HDR_LEN)

    // // #define PKTGEN_LTP_V6_HDR_LEN (6U)
    // // #define PKTGEN_LTP_V6_HDR_OFFSET (PKTGEN_TRANS_UDP_V6_HDR_OFFSET + PKTGEN_TRANS_UDP_V6_HDR_LEN)
    // // #define LTP_HDR_OFFSET ((UDP_V6_HDR_OFFSET + UDP_HDR_LEN))

    // // #define LTP_VERSION_NUMBER_OFFSET (LTP_HDR_OFFSET + 0)
    // // #define LTP_SEGMENT_TYPE_FLAGS_OFFSET (LTP_VERSION_NUMBER_OFFSET + 0)
    // // #define LTP_SESSION_ID_OFFSET (LTP_SEGMENT_TYPE_FLAGS_OFFSET + 4)
    // // #define LTP_HEADER_EXTENSION_CNT_OFFSET (LTP_SESSION_ID_OFFSET + 1)
    // // #define LTP_TRAILER_EXTENSION_CNT_OFFSET (LTP_SESSION_ID_OFFSET + 1)

    // ...

    /*-------------------------------------------------------*\
                        Other Operation
    \*-------------------------------------------------------*/

    extern anos_pktd_t *pktgen_pkt_copy(anos_pktd_t *f_srcPktd_ptr);

    /*-------------------------------------------------------*\
                        Example Helper
    \*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSPKTGEN_H_PROTECT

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
