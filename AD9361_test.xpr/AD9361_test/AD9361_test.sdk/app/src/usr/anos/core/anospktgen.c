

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
 * 包生成
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------


/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anos_usrcfg.h"
#include "anospktd.h"
#include "anospktgen.h"
#include "anos_ha_lmacdef.h"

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

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void pktgen_set_rat_config_data(anos_pktd_t *f_pktd_ptr,
                                           // uint64_t f_cfg_data,
                                           uint8_t f_queue_idx,
                                           uint8_t f_rate_signal_value,
                                           uint8_t f_cts_rate_signal_value,
                                           uint16_t f_cts_duration,
                                           uint8_t f_wave_type_def,
                                           uint8_t f_cts_use_traffic_rate,
                                           uint8_t f_rts_cts_select);
    static anos_err_t pktgen_set_retrans_ctrl_info(anos_pktd_t *f_pktd_ptr,
                                                   anos_bool_t f_need_retrans,
                                                   uint8_t f_retrans_num);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief 配置 RAT 配置头信息
     * @param f_pktd_ptr anos_pktd_t *
     *        有效参数:
     *        - \b 已分配的包描述符
     * @param f_cfg_data uint64_t
     *        有效参数:
     *        - \b 非空
     * @return void
     * @note 配置 RAT 发送需要的配置信息
     *
     * 配置信息位域说明:
     * anos_pktd_t 结构体内可以提取:
     * [12:0]  num_dma_symbol     - DMA传输符号数(8字节单位)
     * [13]    pkt_need_ack       - 包是否需要ACK
     * [17:14] retry_limit_nums   - 最大重试次数
     * [20:18] queue_idx          - 队列索引
     * [31:21] phy_tx_sn          - 物理层发送序列号
     * [35:32] rate_signal_value  - 速率信号值
     *
     * 需用户指定字段:
     * [39:36] cts_rate_signal_value - CTS速率信号值
     * [55:40] cts_duration          - CTS持续时间
     * [60:56] wave_type_def         - 波形类型定义
     * [61]    cts_use_traffic_rate  - CTS是否使用业务速率
     * [63:62] rts_cts_select        - RTS/CTS模式选择
     *
     * 函数将64位配置数据按小端序分解为8字节,
     * 存储到包描述符的RAT配置头数组
     */
    void pktgen_set_rat_config_data(anos_pktd_t *f_pktd_ptr,
                                    // uint64_t f_cfg_data,
                                    uint8_t f_queue_idx,
                                    uint8_t f_rate_signal_value,
                                    uint8_t f_cts_rate_signal_value,
                                    uint16_t f_cts_duration,
                                    uint8_t f_wave_type_def,
                                    uint8_t f_cts_use_traffic_rate,
                                    uint8_t f_rts_cts_select)
    {
        // int i;
        // rat_cfg_hdr cfg_hdr;
        // uint64_t cfg_data;
        uint32_t length;

        length = ((uint32_t)(f_pktd_ptr->m_payload_end_ptr - f_pktd_ptr->m_pbuf_start_offset_ptr + 1)) % 8;
        if (length > 0)
        {
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_dma_trans_num = (((uint64_t)(f_pktd_ptr->m_payload_end_ptr - f_pktd_ptr->m_pbuf_start_offset_ptr + 1)) >> 3) + 1;
        }
        else
        {
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_dma_trans_num = (((uint64_t)(f_pktd_ptr->m_payload_end_ptr - f_pktd_ptr->m_pbuf_start_offset_ptr + 1)) >> 3);
        }

        if (f_pktd_ptr->m_retrans_ctr.m_needAck)
        {
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_need_ack = 1;
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_retrans_num = f_pktd_ptr->m_retrans_ctr.m_retransNumMax;
        }
        else
        {
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_need_ack = 0;
            f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_retrans_num = 0;
        }

        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_queue_idx = f_queue_idx;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_tx_sn = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_rate_signal_value = f_rate_signal_value;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_cts_rate_signal_value = f_cts_rate_signal_value;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_cts_duration = f_cts_duration;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_wave_type_def = f_wave_type_def;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_cts_use_traffic_rate = f_cts_use_traffic_rate;
        f_pktd_ptr->m_rat_cfg_hdr_ptr->m_rat_rts_cts_select = f_rts_cts_select;

        // cfg_data = *((uint64_t *)(&cfg_hdr));

        // for (i = 0; i < ANOS_HYBRID_ACCESS_RAT_CFG_BYTES_NUM; i++)
        // {
        // 	// f_pktd_ptr->m_hyPhyCtrl_ptr->mu_g_phy_ctrl.m_usrCtrl[i] = (uint8_t)(f_cfg_data & ANOS_HYBRID_ACCESS_RAT_CFG_LOWEST_BYTE_MASK);
        // 	f_pktd_ptr->m_rat_cfg_hdr_ptr[i] = (uint8_t)(cfg_data & ANOS_HYBRID_ACCESS_RAT_CFG_LOWEST_BYTE_MASK);
        // 	cfg_data = cfg_data >> ANOS_HYBRID_ACCESS_RAT_CFG_OFFSET;
        // }
        return;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
     */
    anos_err_t pktgen_set_retrans_ctrl_info(anos_pktd_t *f_pktd_ptr,
                                            anos_bool_t f_need_retrans,
                                            uint8_t f_retrans_num)
    {
        if (f_pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the pkt is NULL in pktgen_set_retrans_ctrl_info !\n\r");
            return ANOS_ERROR;
        }

        if (f_need_retrans)
        {
            f_pktd_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
            f_pktd_ptr->m_retrans_ctr.m_needAck = ANOS_TRUE;
            f_pktd_ptr->m_retrans_ctr.m_needRetrans = ANOS_TRUE;
            f_pktd_ptr->m_retrans_ctr.m_retransNum = 0;
            f_pktd_ptr->m_retrans_ctr.m_retransNumMax = f_retrans_num;
            f_pktd_ptr->m_retrans_ctr.m_retransTimeMax = CAT_RETRANS_MAX_WAIT_TIME;
        }
        else
        {
            f_pktd_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
            f_pktd_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
            f_pktd_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
            f_pktd_ptr->m_retrans_ctr.m_retransNum = 0;
            f_pktd_ptr->m_retrans_ctr.m_retransNumMax = 0;
            f_pktd_ptr->m_retrans_ctr.m_retransTimeMax = 0;
        }

        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                            Phy Layer
    \*-------------------------------------------------------*/

    anos_err_t pktgen_phy_hdr_gen(anos_pktd_t *f_pktd_ptr,
                                  uint8_t f_MCS,
                                  //   uint64_t f_cfg_data,
                                  uint8_t f_rat_queue_idx,
                                  uint8_t f_cts_MCS,
                                  uint16_t f_cts_duration,
                                  uint8_t f_wave_type_def,
                                  uint8_t f_cts_use_traffic_rate,
                                  uint8_t f_rts_cts_select)
    {

        anos_err_t r;
        uint16_t len;

        r = pktgen_phy_set_hchdr_mcs(f_pktd_ptr, f_MCS);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt phy header MCS filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        len = (uint16_t)(f_pktd_ptr->m_payload_end_ptr - ((uint8_t *)(f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr)) + 1);
        r = pktgen_phy_set_hchdr_len(f_pktd_ptr, len);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt phy header len filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        //* 区分RAT 和 CAT
        if ((f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type & PHY_DISTINGUISH_RAT_CAT_MASK) == PHY_DISTINGUISH_RAT_CAT_MASK)
        {
            // CAT
            r = pktgen_phy_set_parity_tail(f_pktd_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: set pkt phy header parity ans tail filed failed!\n\r");
                ANOS_Pktd_Free_ItMask(f_pktd_ptr);
                return ANOS_ERROR;
            }
        }
        else
        {
            // RAT
            pktgen_set_rat_config_data(f_pktd_ptr,
                                       f_rat_queue_idx,
                                       f_MCS,
                                       f_cts_MCS,
                                       f_cts_duration,
                                       f_wave_type_def,
                                       f_cts_use_traffic_rate,
                                       f_rts_cts_select);
        }

        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                            MAC Layer
    \*-------------------------------------------------------*/

    /**
     * @brief 计算802.11帧的持续时间
     * @details 根据数据包的长度和调制与编码策略(MCS)索引,计算 IEEE 802.11 帧的持续时间(以微秒为单位).
     *          通过包描述符指针计算 MAC 帧长度(包括 FCS),结合 MCS 对应的每符号数据位数(NDBPS)确定符号数,
     *          并根据是否有剩余位调整持续时间.
     *
     * @param f_pktd_ptr 包描述符指针,指向数据包,类型为 anos_pktd_t*
     *        有效参数:
     *        - \b 非 NULL: 已分配且初始化的数据包描述符,包含有效的 MAC 头部和缓冲区指针
     *        - \b ANOS_NULL: 无效参数
     * @param f_MCS 调制与编码策略索引,类型为 uint8_t
     *        有效参数:
     *        - \b 符合 ANOS_80211G_*_MCS 定义的 MCS 值(如 ANOS_80211G_BPSK12_MCS ANOS_80211G_64QAM34_MCS 等)
     *        - \b 无效值将默认使用 ANOS_80211G_BPSK12_MCS
     * @return uint16_t
     *         - \b 非零值: 计算得到的持续时间(单位:微秒)
     *         - \b 0: 计算失败(通常为参数无效,如 f_pktd_ptr 为 ANOS_NULL)
     *
     * @note - 持续时间计算基于 MAC 帧长度(包括 FCS 和默认头部长度 PKTGEN_MAC_80211_HDR_LEN,36 字节起).
     *       - MAC 帧长度通过 f_pktd_ptr->m_payload_end_ptr 和 mu_macHdr_ptr.ieee80211MacHdr_ptr 的指针差计算.
     *       - 不同 MCS 对应不同的 NDBPS(每符号数据位数),如 ANOS_80211G_BPSK12_NDBPS 等.
     *       - 若有剩余位(remain > 0),会额外增加一个符号的持续时间.
     *       - 持续时间单位为微秒,用于物理层(PL)时间调度器.
     *       - 调用者需确保 f_pktd_ptr 非空且其字段(m_payload_end_ptr 和 mu_macHdr_ptr)已正确初始化.
     *       - 失败时记录错误日志,便于调试.
     *       - 函数不显式包含临界区保护,若多线程访问需由调用者确保线程安全.
     *
     * @see anos_pktd_t, PKTGEN_MAC_80211_HDR_LEN, ANOS_OFDM_TAIL_BITS, ANOS_OFDM_SIGNAL_DURATION_40M_LOG2
     */
    uint16_t pktgen_mac_80211_calculate_duration(anos_pktd_t *f_pktd_ptr, uint8_t f_MCS)
    {

        uint16_t duration; // 单位us
        uint16_t length_of_mac;
        uint16_t result;
        uint16_t remain;

        if (f_pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the pktd to calculate duration is NULL!\n\r");
            return 0;
        }

        switch (f_MCS & PHY_HYBRID_HDR_MCS_MASK)
        {
        case ANOS_80211G_BPSK12_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_BPSK12_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_BPSK12_NDBPS;
            break;
        }
        case ANOS_80211G_BPSK34_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_BPSK34_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_BPSK34_NDBPS;
            break;
        }
        case ANOS_80211G_QPSK12_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_QPSK12_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_QPSK12_NDBPS;
            break;
        }
        case ANOS_80211G_QPSK34_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_QPSK34_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_QPSK34_NDBPS;
            break;
        }
        case ANOS_80211G_16QAM12_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_16QAM12_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_16QAM12_NDBPS;
            break;
        }
        case ANOS_80211G_16QAM34_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_16QAM34_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_16QAM34_NDBPS;
            break;
        }
        case ANOS_80211G_64QAM23_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_64QAM23_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_64QAM23_NDBPS;
            break;
        }
        case ANOS_80211G_64QAM34_MCS:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_64QAM34_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_64QAM34_NDBPS;
            break;
        }
        default:
        {
            length_of_mac = f_pktd_ptr->m_payload_end_ptr - (uint8_t *)(f_pktd_ptr->m_payload_start_ptr) + 1 + 2 /*服务字段*/; // 包括FCS
            remain = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) % ANOS_80211G_BPSK12_NDBPS;
            result = (((PKTGEN_MAC_80211_HDR_LEN + length_of_mac) << 3) + ANOS_OFDM_TAIL_BITS) / ANOS_80211G_BPSK12_NDBPS;
            break;
        }
        }

        if (remain > 0)
        {
            duration = (5 + result + 1) << ANOS_OFDM_SIGNAL_DURATION_40M_LOG2;
        }
        else
        {
            duration = (5 + result) << ANOS_OFDM_SIGNAL_DURATION_40M_LOG2;
        }

        //* 检测帧类型,然后根据CAT或RAT来判断Duration是否合法
        //* 合法条件由时隙长度和发送提前量来决定
        //* 这里直接减了 1us 是因为PL处理时会添加时钟提前量(以周期为单位),C上约束严格一些能保证绝对不会出问题
        uint8_t *frmType = &(f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field);
        anos_bool_t isCATFrame = (((*frmType) & PHY_DISTINGUISH_RAT_CAT_MASK) == PHY_DISTINGUISH_RAT_CAT_IS_CAT_CFG);

        if (isCATFrame == ANOS_TRUE)
        {
            if (duration > ANOS_CAT_PERIOD_IN_US_DEFAULT - 1)
            {
                LOCAL_PRINTF("ERR: CAT Duration Overflow!\n\r");
                return 0;
            }
        }
        else
        {
            //* OA和GI时隙一般不开启或远小于 ANOS_RAT_PERIOD_IN_US_DEFAULT,
            //* 所以此处默认减去 ANOS_OA_PERIOD_IN_US_DEFAULT 和 ANOS_OA_PERIOD_IN_US_DEFAULT
            //* (OA时隙是属于RAT的)
            if (duration > ANOS_RAT_PERIOD_IN_US_DEFAULT -
                               ANOS_OA_PERIOD_IN_US_DEFAULT -
                               ANOS_GI_PERIOD_IN_US_DEFAULT - 1)
            {
                LOCAL_PRINTF("ERR: RAT Duration Overflow!\n\r");
                return 0;
            }
        }

        return duration;
    }

    /**
     * @brief 生成802.11 MAC层 管理帧头部
     * @details 为指定的数据包生成完整的 IEEE 802.11 MAC帧头部,包括帧控制 持续时间
     * 			地址字段 序列控制 QoS控制和高吞吐量(HT)字段.操作涉及多个子函数调用,
     * 			确保线程安全(依赖子函数的临界区保护).
     *
     * @param f_pktd_ptr 包描述符指针,指向待生成头部的数据包,类型为 anos_pktd_t*
     *        有效参数:
     *        - \b 非 NULL: 已分配且初始化的数据包描述符
     *        - \b ANOS_NULL: 无效参数
     * @param f_type 帧类型与子类型,类型为 uint8_t
     *        有效参数:
     *        - \b 符合 IEEE 802.11 标准的帧类型和子类型值(数据帧)
     *        - \b 不支持 ACK 等控制帧
     * @param f_flag 控制标志位,类型为 uint8_t
     *        有效参数:
     *        - \b 符合 IEEE 802.11 标准的帧控制标志(如 To DS From DS 等)
     * @param f_MCS 调制与编码策略索引,类型为 uint8_t
     *        有效参数:
     *        - \b 有效的 MCS 索引值,用于计算持续时间
     * @param f_dst_addr 目标地址指针,类型为 uint8_t*
     *        有效参数:
     *        - \b 非 NULL: 指向 6 字节 MAC 地址的指针
     *        - \b ANOS_NULL: 无效参数
     * @param f_bssid BSSID 地址指针,类型为 uint8_t*
     *        有效参数:
     *        - \b 非 NULL: 指向 6 字节 BSSID 地址的指针
     *        - \b ANOS_NULL: 无效参数
     * @return anos_err_t
     *         - \b ANOS_EOK: MAC 帧头部生成成功
     *         - \b ANOS_ERROR: 生成失败(参数无效 子函数调用失败或持续时间计算错误)
     *
     * @note - 本函数用于生成完整的 802.11 MAC 帧头部,不适用于 ACK 等控制帧.
     *       - 依赖多个子函数(如 pktgen_mac_80211_set_frm_ctrl pktgen_mac_80211_calculate_duration 等)的正确性.
     *       - 若任一子函数失败,调用 ANOS_Pktd_Free_ItMask 释放数据包描述符,避免内存泄漏.
     *       - 调用者需确保 f_pktd_ptr f_dst_addr 和 f_bssid 非空,且 f_pktd_ptr 已正确初始化.
     *       - 失败时记录详细错误日志,便于调试.
     *       - 假设子函数(如 ANOS_Task_Reg_ItMask 等)提供临界区保护,若无保护,需显式添加.
     *
     * @see pktgen_mac_80211_set_frm_ctrl, pktgen_mac_80211_set_dura_or_id, pktgen_mac_80211_set_dest_addr,
     *      pktgen_mac_80211_set_src_addr, pktgen_mac_80211_set_bssid, pktgen_mac_80211_set_seq_ctrl,
     *      pktgen_mac_80211_set_addr_4, pktgen_mac_80211_set_qos, pktgen_mac_80211_set_ht,
     *      pktgen_mac_80211_calculate_duration, ANOS_Pktd_Free_ItMask
     */
    anos_err_t pktgen_mac_80211_set_manage_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                   uint8_t f_type,
                                                   uint8_t f_flag,
                                                   uint8_t f_MCS,
                                                   uint8_t *f_dst_addr,
                                                   uint8_t *f_bssid)
    {
        anos_err_t r;
        uint16_t duration;

        // 配置 RAT/CAT 重传相关信息 (管理帧默认不重传)
        pktgen_set_retrans_ctrl_info(f_pktd_ptr,
                                     CAT_MANAGE_FRAME_RETRANS_ATTRIBUTE,
                                     CAT_MANAGE_FRAME_RETRANS_MAX_NUM);

        // 构建MAC帧头

        r = pktgen_mac_80211_set_frm_ctrl(f_pktd_ptr, f_type, f_flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(f_pktd_ptr, f_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dura_or_id(f_pktd_ptr, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dest_addr(f_pktd_ptr, f_dst_addr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_src_addr(f_pktd_ptr, g_anos_ha_macAddr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header source address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_bssid(f_pktd_ptr, f_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header BSSID(addr3) filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        // 管理帧默认不用SN 0xffff
        r = pktgen_mac_80211_set_seq_ctrl(f_pktd_ptr, 0xffff);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief 设置802.11 DATA 帧头部
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note SN不在此处设置,默认为0xffff,addr4默认为 f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr
     */
    anos_err_t pktgen_mac_80211_set_data_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                 uint8_t f_type,
                                                 uint8_t f_flag,
                                                 uint8_t f_MCS,
                                                 uint8_t *f_Ra_t,
                                                 uint8_t *f_bssid)
    {
        anos_err_t r;
        uint16_t duration;

        // 配置 RAT/CAT 重传相关信息
        pktgen_set_retrans_ctrl_info(f_pktd_ptr,
                                     CAT_DATA_FRAME_RETRANS_ATTRIBUTE, // t_bug 现在默认重传,如果要选择要把参数引出去
                                     CAT_DATA_FRAME_RETRANS_MAX_NUM);

        r = pktgen_mac_80211_set_frm_ctrl(f_pktd_ptr, f_type, f_flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(f_pktd_ptr, f_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dura_or_id(f_pktd_ptr, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dest_addr(f_pktd_ptr, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_src_addr(f_pktd_ptr, g_anos_ha_macAddr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header source address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        r = pktgen_mac_80211_set_bssid(f_pktd_ptr, f_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header BSSID(addr3) filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        //* 此处默认不填写SN,由CAT发送入队前填写
        r = pktgen_mac_80211_set_seq_ctrl(f_pktd_ptr, 0xffff);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        //* 标准中无设置,这里默认本包地址
        //		r = pktgen_mac_80211_set_addr_4(f_pktd_ptr, f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
        //		if (r != ANOS_EOK)
        //		{
        //			LOCAL_PRINTF("ERR: set mac frame header addr4 filed failed!\n\r");
        //			ANOS_Pktd_Free_ItMask(f_pktd_ptr);
        //			return ANOS_ERROR;
        //		}

        //* Qos
        if (f_pktd_ptr->m_retrans_ctr.m_needAck)
        {
            r = pktgen_mac_80211_set_qos(f_pktd_ptr, PKT_QOS_NEED_ACK);
        }
        else
        {
            r = pktgen_mac_80211_set_qos(f_pktd_ptr, PKT_QOS_NOT_NEED_ACK);
        }
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header Qos filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        //		r = pktgen_mac_80211_set_ht(f_pktd_ptr, f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
        //		if (r != ANOS_EOK)
        //		{
        //			LOCAL_PRINTF("ERR: set mac frame header HT filed failed!\n\r");
        //			ANOS_Pktd_Free_ItMask(f_pktd_ptr);
        //			return ANOS_ERROR;
        //		}

        return ANOS_EOK;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note //! 此函数不会使用 RAT RTS 由CSMA LowMAC自行管理
     */
    anos_err_t pktgen_mac_80211_set_ctrl_rts_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                     uint8_t f_type,
                                                     uint8_t f_flag,
                                                     uint8_t f_MCS,
                                                     uint8_t *f_Ra_t,
                                                     uint8_t *f_Ta_t)
    {
        anos_err_t r;
        uint16_t duration;

        r = pktgen_mac_80211_set_frm_ctrl(f_pktd_ptr, f_type, f_flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(f_pktd_ptr, f_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dura_or_id(f_pktd_ptr, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dest_addr(f_pktd_ptr, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_src_addr(f_pktd_ptr, f_Ta_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header source address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note //! 此函数不会使用 RAT CTS 由CSMA LowMAC自行管理
     */
    anos_err_t pktgen_mac_80211_set_ctrl_cts_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                     uint8_t f_type,
                                                     uint8_t f_flag,
                                                     uint8_t f_MCS,
                                                     uint8_t *f_Ra_t)
    {
        anos_err_t r;
        uint16_t duration;

        r = pktgen_mac_80211_set_frm_ctrl(f_pktd_ptr, f_type, f_flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(f_pktd_ptr, f_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dura_or_id(f_pktd_ptr, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dest_addr(f_pktd_ptr, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note //! 此函数不会使用 RAT ACK 由CSMA LowMAC自行管理
     */
    anos_err_t pktgen_mac_80211_set_ctrl_ack_pkt_hdr(anos_pktd_t *const f_pktd_ptr,
                                                     uint8_t f_type,
                                                     uint8_t f_flag,
                                                     uint8_t f_MCS,
                                                     uint8_t *f_Ra_t,
                                                     uint8_t *f_Ta_t)
    {
        anos_err_t r;
        uint16_t duration;

        r = pktgen_mac_80211_set_frm_ctrl(f_pktd_ptr, f_type, f_flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(f_pktd_ptr, f_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dura_or_id(f_pktd_ptr, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_NULL;
        }

        r = pktgen_mac_80211_set_dest_addr(f_pktd_ptr, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief 复制整个数据包,包括其帧内存.
     * @param f_srcPktd_ptr 源数据包描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_pktd_t 数据包描述符.
     * @return anos_pktd_t*
     *         - \b 非空指针,表示成功分配并复制的新数据包描述符.
     *         - \b ANOS_NULL,表示输入无效或内存分配失败.
     * @note 默认进入临界区(包拷贝会导致时间占用较长,仅在特殊情况下才会用到).
     *       直接拷贝整个帧内存(长度 ANOS_PBUF_BUFFER_PER_SIZE).
     */
    anos_pktd_t *pktgen_pkt_copy(anos_pktd_t *f_srcPktd_ptr)
    {
        if (f_srcPktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: pktgen_pkt_copy Invalid!\n\r");
            return ANOS_NULL;
        }
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = ANOS_Pktd_Alloc(e_pktd_alloc_dbg, ANOS_PBUF_BUFFER_PER_SIZE);
        if (r_pktd_ptr == ANOS_NULL)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: pktgen_pkt_copy Alloc Error!\n\r");
            return ANOS_NULL;
        }
        memcpy(r_pktd_ptr->m_pbuf_start_ptr, f_srcPktd_ptr->m_pbuf_start_ptr, ANOS_PBUF_BUFFER_PER_SIZE);
        _critical_sec_end();

        return r_pktd_ptr;
    }

#ifdef __cplusplus // Compatible C++
}
#endif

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
