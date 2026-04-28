//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-18 09:55:06
 * File Name: anos80211frm.h
 * Module Name: ANOS 802.11n-lite Frame
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-18
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANSO80211FRM_H_PROTECT
#define __ANSO80211FRM_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anos80211def.h"
#include "anospktgen.h"
#include "anosibss.h"
#include "anossta.h"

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
#define IEEE80211_FCS_LEN 4 /* Bit 0: To DS */
/* IEEE 802.11 Frame Control Field Bit Positions */
#define IEEE80211_FRAME_CTRL_TO_DS_BIT 0      /* Bit 0: To DS */
#define IEEE80211_FRAME_CTRL_FROM_DS_BIT 1    /* Bit 1: From DS */
#define IEEE80211_FRAME_CTRL_MORE_FRAGS_BIT 2 /* Bit 2: More Fragments */
#define IEEE80211_FRAME_CTRL_RETRY_BIT 3      /* Bit 3: Retry */
#define IEEE80211_FRAME_CTRL_PWR_MGMT_BIT 4   /* Bit 4: Power Management */
#define IEEE80211_FRAME_CTRL_MORE_DATA_BIT 5  /* Bit 5: More Data */
#define IEEE80211_FRAME_CTRL_PROTECTED_BIT 6  /* Bit 6: Protected Frame */
#define IEEE80211_FRAME_CTRL_ORDER_BIT 7      /* Bit 7: Order */

/* To DS / From DS Combinations (Bits 0-1) */
#define IEEE80211_DIR_ADHOC 0x00     /* ToDS=0, FromDS=0 */
#define IEEE80211_DIR_STA_TO_AP 0x01 /* ToDS=1, FromDS=0 */
#define IEEE80211_DIR_AP_TO_STA 0x02 /* ToDS=0, FromDS=1 */
#define IEEE80211_DIR_WDS 0x03       /* ToDS=1, FromDS=1 */

/* More Fragments Flag (Bit 2) */
// 标识当前帧是否为分片帧的中间片段(非最后一片)
#define IEEE80211_MF_NOT_FRAGMENTED 0x00
#define IEEE80211_MF_MORE_FRAGS 0x04 /* (1 << 2) */

/* Retry Flag (Bit 3) */
// 标识此帧是否为重传帧
#define IEEE80211_RETRY_FIRST_ATTEMPT 0x00
#define IEEE80211_RETRY_RETRANSMISSION 0x08 /* (1 << 3) */

/* Power Management (Bit 4) */
// 0:STA处于活跃模式
#define IEEE80211_PM_ACTIVE_MODE 0x00
// 1:STA进入节能模式
#define IEEE80211_PM_POWER_SAVE 0x10 /* (1 << 4) */

/* More Data Flag (Bit 5) */
// AP用此位指示有更多数据待发送给处于节能模式的STA
#define IEEE80211_MD_NO_MORE_DATA 0x00
#define IEEE80211_MD_BUFFERED_DATA 0x20 /* (1 << 5) */

/* Protected Frame (Bit 6) */
// 帧未加密
#define IEEE80211_PROT_UNENCRYPTED 0x00
// 帧已加密(WEP/WPA/WPA2)
#define IEEE80211_PROT_ENCRYPTED 0x40 /* (1 << 6) */

/* Order Flag (Bit 7) */
// 标识帧是否必须按严格顺序处理(802.11n中通常为0)
#define IEEE80211_ORDER_NOT_REQUIRED 0x00
#define IEEE80211_ORDER_STRICT 0x80 /* (1 << 7) */

/**
 * @brief 构建完整的802.11帧控制字段
 * @param dir   方向字段 (IEEE80211_DIR_*)
 * @param mf    分片标志 (IEEE80211_MF_*)
 * @param retry 重传标志 (IEEE80211_RETRY_*)
 * @param pm    电源管理 (IEEE80211_PM_*)
 * @param md    更多数据 (IEEE80211_MD_*)
 * @param prot  加密标志 (IEEE80211_PROT_*)
 * @param order 顺序标志 (IEEE80211_ORDER_*)
 * @return 合成的8位帧控制字段
 */
#define IEEE80211_BUILD_FRAME_CTRL(dir, mf, retry, pm, md, prot, order) \
    ((uint8_t)((dir) | (mf) | (retry) | (pm) | (md) | (prot) | (order)))

/* 增强版:带参数验证的构建宏 */
#define IEEE80211_BUILD_FRAME_CTRL_SAFE(dir, mf, retry, pm, md, prot, order) \
    ((uint8_t)(((dir) & 0x03) |   /* 确保方向字段只占2位 */                  \
               ((mf) & 0x04) |    /* 验证分片标志位 */                       \
               ((retry) & 0x08) | /* 验证重传标志位 */                       \
               ((pm) & 0x10) |    /* 验证电源管理位 */                       \
               ((md) & 0x20) |    /* 验证更多数据位 */                       \
               ((prot) & 0x40) |  /* 验证加密标志位 */                       \
               ((order) & 0x80)   /* 验证顺序标志位 */                       \
               ))

#define ANOS_HYBRID_ACCESS_BEACON_PKT_TYPE (0x80)
#define ANOS_HYBRID_ACCESS_CAT_BEACON_PKT_TYPE (0x80)
#define ANOS_HYBRID_ACCESS_BEACON_PKT_FLAG (0x00)
#define ANOS_HYBRID_ACCESS_BEACON_LEVEL_MASK (0xff000000) //(0x0000ff)
#define ANOS_HYBRID_ACCESS_DTAT_NOACK_PKT_TYPE (0x08)     // 无 ACK DATA
#define ANOS_HYBRID_ACCESS_DTAT_ACK_PKT_TYPE (0x18)       // ACK DATA
#define ANOS_HYBRID_ACCESS_DTAT_NO_FLAG (0x00)            // 无额外FLAG

//* BA 相关的管理帧类别和功能字段宏
#define ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK (0x03)
#define ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_REQUEST (0x00)
#define ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_RESPONSE (0x01)
#define ANOS_HA_MANAGE_FRAME_ACTION_DELBA (0x02)

//* BA 原因码(Reason Codes)
// --- 通用原因码 ---
#define IEEE80211_REASON_UNSPECIFIED_REASON (0x0001)         // 未指定的原因
#define IEEE80211_REASON_PREV_AUTH_NOT_VALID (0x0002)        // 上一次认证不再有效
#define IEEE80211_REASON_DISASSOC_DUE_TO_INACTIVITY (0x0004) // 因不活跃而断开关联
#define IEEE80211_REASON_STA_LEAVING (0x0008)                // STA正在离开BSS
// --- DELBA 专用原因码 ---
#define IEEE80211_REASON_QOS_END_BA (0x0033)     // 正常结束Block Ack会话
#define IEEE80211_REASON_QOS_UNKNOWN_BA (0x0034) // 未知的Block Ack会话
#define IEEE80211_REASON_QOS_TIMEOUT (0x0039)    // Block Ack会话因超时而拆除

// //* BA 相关掩码
// #define ANOS_HA_BLOCK_ACK_BAR_ACK_POLICY_MASK (0x01)
// #define ANOS_HA_BLOCK_ACK_BAR_MULTI_TID_MASK (0x01)
// #define ANOS_HA_BLOCK_ACK_BAR_BITMAP_MASK (0x01)
// #define ANOS_HA_BLOCK_ACK_BAR_TID_NUM_MASK (0x0f)
// #define ANOS_HA_BLOCK_ACK_BAR_RESERVED_MASK (0x000)

//* BA 帧中压缩点阵图的大小
#define IEEE80211_BA_FRAME_COMPRESS_BITMAP_SIZE (8U)
#define IEEE80211_BA_FRAME_UNCOMPRESSED_BITMAP_SIZE (128U)

    /*-------------------------------*\
               Ctrl Frame
    \*-------------------------------*/

    //* RTS Frame Define

    /**
     * @brief RTS帧结构 (Request To Send)
     * @param frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param duration_id 持续时间/标识字段,表示后续数据传输的预计时长(单位:微秒),用于NAV(网络分配向量)设置
     * @param addr_ra 接收地址(Receiver Address),目标设备的MAC地址,长度由ANOS_HIGH_MAC_ADDR_MAXLEN定义(通常为6字节)
     * @param addr_ta 发送地址(Transmitter Address),发送设备的MAC地址,长度由ANOS_HIGH_MAC_ADDR_MAXLEN定义(通常为6字节)
     * @param fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性(注释中已禁用,MAC层自动填充)
     * @note //! 如果底层 LOWMAC 使用 XPU 则此帧体不启用,因为XPU接管了所有控制帧的收发
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t frmCtrl;         // 帧控制字段,2字节
        uint16_t duration_id;                       // 持续时间/标识,2字节
        uint8_t addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 接收地址,通常6字节
        uint8_t addr_ta[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 发送地址,通常6字节

        // uint32_t fcs;                       //! 帧校验序列,4字节(注释掉,MAC层自动填充)
    } __anos_align(2) ieee80211_rts_frm_t;

    //* CTS Frame Define

    /**
     * @brief CTS帧结构 (Clear To Send)
     * @param frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param duration_id 持续时间/标识字段,表示剩余的数据传输时长(单位:微秒),用于更新NAV
     * @param addr_ra 接收地址(Receiver Address),目标设备的MAC地址,长度由ANOS_HIGH_MAC_ADDR_MAXLEN定义(通常为6字节)
     * @param fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性(注释中已禁用,MAC层自动填充)
     * @note //! 如果底层 LOWMAC 使用 XPU 则此帧体不启用,因为XPU接管了所有控制帧的收发
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t frmCtrl;         // 帧控制字段,2字节
        uint16_t duration_id;                       // 持续时间/标识,2字节
        uint8_t addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 接收地址,通常6字节

        // uint32_t fcs;                       //! 帧校验序列,4字节(注释掉,MAC层自动填充)
    } __anos_align(2) ieee80211_cts_frm_t;

    //* ACK Frame Define

    /**
     * @brief ACK帧结构 (Acknowledgment)
     * @param frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param duration_id 持续时间/标识字段,通常设置为0(无后续传输),或用于指示后续传输的时长(单位:微秒)
     * @param addr_ra 接收地址(Receiver Address),目标设备的MAC地址,长度由ANOS_HIGH_MAC_ADDR_MAXLEN定义(通常为6字节)
     * @param fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性(注释中已禁用,MAC层自动填充)
     * @note //! 如果底层 LOWMAC 使用 XPU 则此帧体不启用,因为XPU接管了所有控制帧的收发
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t frmCtrl;         // 帧控制字段,2字节
        uint16_t duration_id;                       // 持续时间/标识,2字节
        uint8_t addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 接收地址,通常6字节

        // uint32_t fcs;                       //! 帧校验序列,4字节(注释掉,MAC层自动填充)
    } __anos_align(2) ieee80211_ack_frm_t;

    /*-------------------------------------------------------*\
                    Block ACK Related Frame Def
    \*-------------------------------------------------------*/

    //* BA 帧版本，包括 8 字节版本和 128 字节版本
    typedef enum
    {
        e_8_byte_ba = 0,
        e_128_byte_ba
    } BA_version;

    /**
     * @brief BAR (Block ACK Requset) 帧或 BA (Block ACK) 的 BAR/BA 控制信息结构体
     * @param m_ack_policy 确认策略
     *        有效参数:
     *        - \b 1 : BAR/BA 帧不需要 ACK 响应
     *        - \b 0 : BAR/BA 帧需要 ACK 响应
     * @param m_multi_TID 代表是否是多 TID BAR/BA 帧
     *        有效参数:
     *        - \b 1 : 是多 TID BAR/BA 帧
     *        - \b 0 : 不是多 TID BAR/BA 帧
     * @param m_bitmap 压缩点阵图
     *        有效参数:
     *        BAR :
     *        - \b 1 : 需要一个带有压缩点阵图的 BA
     *        - \b 0 : 不需要一个带有压缩点阵图的 BA
     *        BA :
     *        - \b 1 : 压缩过的 8 字节点阵图
     *        - \b 0 : 非压缩的 128 字节点阵图
     * @param m_reserved 保留
     * @param m_TID_or_TID_num 如果不是多 TID BAR/BA 帧
     *        则为该会话的 TID, 否则为 TID 的数目
     * @note
     */
    typedef struct
    {
        uint16_t m_ack_policy : 1;
        uint16_t m_multi_TID : 1;
        uint16_t m_bitmap : 1;
        uint16_t m_reserved : 9;
        uint16_t m_TID_or_TID_num : 4;
    } __anos_packed ieee80211_BAR_BA_ctrl_t;

    /**
     * @brief BAR (Block ACK Requset) 帧结构
     * @param m_frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param m_duration_id 持续时间/标识字段,通常设置为 0 (无后续传输),或用于指示后续传输的时长(单位:微秒)
     * @param m_addr_ra 接收地址(Receiver Address), 目标设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_addr_ta 发送地址(Transmitter Address), 源设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_BAR_ctrl BAR 帧中携带的控制信息
     * @param m_start_SN 相应的会话的数据包起始序号(在 ieee 802.11n 中, 低 4 位保留， 高 12 位有效)
     * @param m_fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性( MAC 层自动填充)
     * @return None
     * @note 该结构体为完整 BAR 的MAC帧结构，包括 FCS
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t m_frmCtrl;         // 帧控制字段,2字节
        uint16_t m_duration_id;                       // 持续时间/标识,2字节
        uint8_t m_addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 接收地址,通常6字节
        uint8_t m_addr_ta[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 发送地址,通常6字节
        ieee80211_BAR_BA_ctrl_t m_BAR_ctrl;           // BAR 控制信息, 2字节
        uint16_t m_start_SN;                          // 起始序列控制, 2字节
        uint32_t m_fcs;                               // CRC,  4字节
    } __anos_align(2) ieee80211_BAR_frm_t;

    /**
     * @brief 8 字节点阵图版 BA (Block ACK) 帧结构
     * @param m_frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param m_duration_id 持续时间/标识字段,通常设置为 0 (无后续传输),或用于指示后续传输的时长(单位:微秒)
     * @param m_addr_ra 接收地址(Receiver Address), 目标设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_addr_ta 发送地址(Transmitter Address), 源设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_BA_ctrl BA 帧中携带的控制信息
     * @param m_start_SN 相应的会话的数据包起始序号(在 ieee 802.11n 中, 低 4 位保留， 高 12 位有效)
     * @param m_bitmap_ptr 压缩点阵图，包含正确接收到的帧的信息, 8 字节
     * @param m_fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性( MAC 层自动填充)
     * @return None
     * @note 该结构体为完整 BA 的MAC帧结构，包括 FCS
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t m_frmCtrl;                          // 帧控制字段,2字节
        uint16_t m_duration_id;                                        // 持续时间/标识,2字节
        uint8_t m_addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN];                  // 接收地址,通常6字节
        uint8_t m_addr_ta[ANOS_HIGH_MAC_ADDR_MAXLEN];                  // 发送地址,通常6字节
        ieee80211_BAR_BA_ctrl_t m_BA_ctrl;                             // BA 控制信息, 2字节
        uint16_t m_start_SN;                                           // 起始序列控制, 2字节
        uint8_t m_bitmap_ptr[IEEE80211_BA_FRAME_COMPRESS_BITMAP_SIZE]; // 压缩点阵图, 8 字节
        uint32_t m_fcs;                                                // CRC,  4字节
    } __anos_align(2) ieee80211_COMPRESS_BA_frm_t;

    /**
     * @brief 128 字节点阵图版 BA (Block ACK) 帧结构
     * @param m_frmCtrl 帧控制字段,定义帧的类型和控制信息(如主类型 子类型 标志位等)
     * @param m_duration_id 持续时间/标识字段,通常设置为 0 (无后续传输),或用于指示后续传输的时长(单位:微秒)
     * @param m_addr_ra 接收地址(Receiver Address), 目标设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_addr_ta 发送地址(Transmitter Address), 源设备的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义(通常为6字节)
     * @param m_BA_ctrl BA 帧中携带的控制信息
     * @param m_start_SN 相应的会话的数据包起始序号(在 ieee 802.11n 中, 低 4 位保留， 高 12 位有效)
     * @param m_bitmap_ptr 压缩点阵图，包含正确接收到的帧的信息, 128 字节
     * @param m_fcs 帧校验序列(Frame Check Sequence),32位CRC校验值,用于检测帧的完整性( MAC 层自动填充)
     * @return None
     * @note 该结构体为完整 BA 的MAC帧结构，包括 FCS
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t m_frmCtrl;                              // 帧控制字段,2字节
        uint16_t m_duration_id;                                            // 持续时间/标识,2字节
        uint8_t m_addr_ra[ANOS_HIGH_MAC_ADDR_MAXLEN];                      // 接收地址,通常6字节
        uint8_t m_addr_ta[ANOS_HIGH_MAC_ADDR_MAXLEN];                      // 发送地址,通常6字节
        ieee80211_BAR_BA_ctrl_t m_BA_ctrl;                                 // BA 控制信息, 2字节
        uint16_t m_start_SN;                                               // 起始序列控制, 2字节
        uint8_t m_bitmap_ptr[IEEE80211_BA_FRAME_UNCOMPRESSED_BITMAP_SIZE]; // 压缩点阵图, 128 字节
        uint32_t m_fcs;                                                    // CRC,  4字节
    } __anos_align(2) ieee80211_UNCOMPRESSED_BA_frm_t;

    /*-------------------------------*\
          Management Frame Body
    \*-------------------------------*/

    //* Enhanced Beacon Frame Define (RAT)

    /**
     * @brief 增强Beacon帧体
     * @param ssid 服务集标识符(SSID),无线网络的名称,最长32字节
     * @param reserve 保留字段,用于未来扩展或对齐,当前未使用
     * @param src_level 源节点等级,仅支持单跳,因此源节点即发送节点,取值表示节点优先级
     * @param timestamp 网络时间戳,由PS(协议栈)填写,表示发送时间,要求不严格
     * @param tso_timestamp 时间片偏移时间戳(Time Slot Offset Timestamp),由PL LowMac填充,低49位有效,上层填0
     * @param variable 可变长字段,包含后续信息元素(如FH Params DS Params CF Params IBSS Params TIM等)
     *        有效参数:
     *        - \b FH_Params: 跳频参数(Frequency Hopping Parameters)
     *        - \b DS_Params: 直接序列参数(Direct Sequence Parameters)
     *        - \b CF_Params: 无竞争参数(Contention-Free Parameters)
     *        - \b IBSS_Params: 独立服务集参数(IBSS Parameters)
     *        - \b TIM: 流量指示图(Traffic Indication Map)
     * @note
     */
    typedef struct
    {
        //* Basic
        // char ssid[IEEE80211_SSID_MAXLEN]; // 服务集标识符,最大32字节
        uint64_t reserve; // 保留字段,8字节

        //* Enhanced Info
        uint32_t reserve_HT;
        uint32_t src_level;     // 源节点等级,4字节(高8位有效)
        uint64_t tso_timestamp; // 时间片偏移时间戳,8字节(低49位有效)
        uint64_t timestamp;     // 网络时间戳,8字节

        // followed by some FH Params, DS Params, CF Params, IBSS Params, TIM
        uint8_t variable[0]; // 可变长字段,信息元素起始点
    } __anos_packed ieee80211_ehbeacon_frmbody_t;

    //* About Association Frame Define (Not Support)
    // none

    //* Probe Request Frame Define

    /**
     * @brief 探测请求帧体
     * @param variable 可变长字段,包含信息元素,通常包括SSID和支持速率(Supported Rates)
     *        有效参数:
     *        - \b SSID: 服务集标识符,指定要探测的网络名称
     *        - \b Supported Rates: 支持的传输速率
     * @note 一般此帧无固定字段,仅包含可变信息元素
     */
    typedef struct
    {
        // only variable items: SSID, Supported rates
        uint8_t variable[0]; // 可变长字段,包含SSID和支持速率等
    } __anos_packed ieee80211_probe_req_frmbody_t;

    //* Probe Response Frame Define

    /**
     * @brief 探测响应帧体
     * @param timestamp 时间戳,表示接入点发送此帧的时间(单位:微秒)
     * @param beacon_interval 信标间隔,表示两个信标帧之间的时间间隔(单位:TU,1 TU = 1024微秒)
     * @param capabilities 能力信息字段,指示接入点的功能(如支持的加密模式 是否为IBSS等)
     * @param variable 可变长字段,包含后续信息元素
     *        有效参数:
     *        - \b SSID: 服务集标识符,响应中的网络名称
     *        - \b Supported Rates: 支持的传输速率
     *        - \b FH Params: 跳频参数
     *        - \b DS Params: 直接序列参数
     *        - \b CF Params: 无竞争参数
     *        - \b IBSS Params: 独立服务集参数
     * @note
     */
    typedef struct
    {
        uint64_t timestamp;       // 时间戳,8字节
        uint16_t beacon_interval; // 信标间隔,2字节
        uint16_t capabilities;    // 能力信息,2字节

        // followed by some of SSID, Supported rates, FH Params, DS Params, CF Params, IBSS Params
        uint8_t variable[0]; // 可变长字段,信息元素起始点
    } __anos_packed ieee80211_probe_resp_frmbody_t;

    //-------------------------------------------------------
    //	Supported Rates Element Define
    //-------------------------------------------------------
    // 支持速率元素
    typedef struct ieee_80211_supported_rates_element
    {
        uint8_t supported_rates[8];
    } __anos_packed ieee80211_sup_rates_elem_t; // 8 bytes

    //-------------------------------------------------------
    //	IBSS Parameter Set Element Define
    //-------------------------------------------------------
    // 参数集元素
    typedef struct ieee_80211_ibss_parameter_set_element
    {
        // 表示IBSS网络中STA(站点)唤醒监听广播消息的时间窗口(单位:毫秒)
        // 用于Ad-hoc网络的节能管理
        uint16_t atim_window;
    } __anos_packed ieee80211_ibss_param_elem_t; // 2 bytes

    //* Authentication Frame Define

    /**
     * @brief 认证帧体
     * @param auth_algthm 认证算法编号,指示使用的认证方法(0 = 开放系统认证,1 = 共享密钥认证)
     * @param auth_transaction_seq_num 认证事务序列号,表示认证过程中的步骤(通常从1开始)
     * @param status_code 状态码,表示认证结果(0 = 成功,非0表示失败原因)
     * @param variable 可变长字段,可能包含挑战文本(Challenge Text)等信息元素
     *        有效参数:
     *        - \b Challenge Text: 共享密钥认证中的挑战文本,用于验证身份
     */
    typedef struct
    {
        uint16_t auth_algthm;              // 认证算法,2字节
        uint16_t auth_transaction_seq_num; // 事务序列号,2字节
        uint16_t status_code;              // 状态码,2字节

        // possibly followed by Challenge text
        uint8_t variable[0]; // 可变长字段,信息元素起始点
    } __anos_packed ieee80211_auth_frmbody_t;

    //* Deauthentication Frame Define

    /**
     * @brief 去认证帧体
     * @param reason_code 原因码,表示去认证的原因(如1 = 未指定原因,4 = 超时等)
     *        有效参数:
     *        - \b e_ieee80211_reason_unspecified: 未指定原因
     *        - \b e_ieee80211_reason_prev_auth_not_valid: 前次认证无效
     *        - \b e_ieee80211_reason_deauth_leaving: 去认证因离开
     *        - \b 其他: 参考IEEE 802.11标准定义的原因码
     */
    typedef struct
    {
        uint16_t reason_code; // 原因码,2字节
    } __anos_packed ieee80211_deauth_frmbody_t;

    /**
     * @brief IEEE 802.11 原因码 (Reason Codes)
     * @note  用于DELBA或Disassoc等通知帧, 表明执行该动作的原因。
     */
    typedef enum
    {
        e_ieee80211_reason_qos_end_ba = IEEE80211_REASON_QOS_END_BA,
        e_ieee80211_reason_qos_timeout = IEEE80211_REASON_QOS_TIMEOUT,
        e_ieee80211_reason_qos_unknown_ba = IEEE80211_REASON_QOS_UNKNOWN_BA,
        e_ieee80211_reason_unspecified_reason = IEEE80211_REASON_UNSPECIFIED_REASON,
        e_ieee80211_reason_disassoc_due_to_inactivity = IEEE80211_REASON_DISASSOC_DUE_TO_INACTIVITY,
        e_ieee80211_reason_sta_leaving = IEEE80211_REASON_STA_LEAVING
    } ieee80211_reason_code_e;
    /**
     * @brief ADDBA Request/Response 帧协商参数
     * @param m_TID TID 类型
     * @param m_buffer_size 发送端希望接收端的缓存大小（单位MPDU）
     * @param m_AMSDU_support 1 - 支持聚合帧; 0 - 不支持聚合帧
     * @param m_BA_policy 1 - 收到 BAR 后立即回复 BA ; 0 - 收到 BAR 后不需要立即回复 BA
     * @note 该结构体为 802.11 中 ADDBA Request/Response 帧中的协商参数结构体
     */
    typedef struct
    {
        uint16_t m_AMSDU_support : 1;
        uint16_t m_BA_policy : 1;
        uint16_t m_TID : 4;
        uint16_t m_buffer_size : 10;
    } __anos_packed ieee80211_addba_param_t;

    /**
     * @brief DELBA 帧协商参数
     * @param m_TID TID 类型
     * @param m_reserved_bit 保留
     * @param m_initiator 终止会话操作的发起端
     *        \b 1 - 发送端发起终止
     *        \b 0 - 接收端发起终止
     * @param m_reserved 保留
     * @note 该结构体为 802.11 中 DELBA 帧中的协商参数结构体
     */
    typedef struct
    {
        uint16_t m_reserved : 11;
        uint16_t m_initiator : 1;
        uint16_t m_TID : 4;
    } __anos_packed ieee80211_delba_param_t;

    /**
     * @brief 功能帧 帧体
     * @param m_category 类别, 标识 BA 功能帧, 固定为 ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK
     * @param m_action 功能, 标识 ADDBA Requset 帧, 固定为 ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_REQUEST
     * @param variable 可变长字段
     */
    typedef struct
    {
        uint8_t m_category;
        uint8_t m_action;
        uint8_t variable[0]; // 可变长字段,信息元素起始点
    } __anos_packed ieee80211_action_frmbody_t;

    /**
     * @brief ADDBA Request 帧体
     * @param m_category 类别, 标识 BA 功能帧, 固定为 ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK
     * @param m_action 功能, 标识 ADDBA Requset 帧, 固定为 ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_REQUEST
     * @param m_dialog_token 会话令牌，用于匹配 Request 和 Response
     * @param m_parameter 协商参数，携带会话的参数信息
     * @param m_timeout_val 超时时间, 单位为 100 TU ( 1TU = 1024 us ), 超过该值的代表时间没有收到数据包即认为会话超时，即结束会话
     * @param m_start_SN 数据起始序列号
     * @note
     */
    typedef struct
    {
        uint8_t m_category;
        uint8_t m_action;
        uint8_t m_dialog_token;
        ieee80211_addba_param_t m_parameter;
        uint16_t m_timeout_val;
        uint16_t m_start_SN;
        uint32_t m_fcs; // CRC,  4字节
    } __anos_packed ieee80211_addba_req_frmbody_t;

    /**
     * @brief ADDBA Response 帧体
     * @param m_category 类别, 标识 BA 功能帧, 固定为 ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK
     * @param m_action 功能, 标识 ADDBA Response 帧, 固定为 ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_RESPONSE
     * @param m_status_code 收端状态码
     * @param m_dialog_token 会话令牌，用于匹配 Request 和 Response
     * @param m_parameter 协商参数，携带会话的参数信息
     * @param m_timeout_val 超时时间, 单位为 100 TU ( 1TU = 1024 us ), 超过该值的代表时间没有收到数据包即认为会话超时，即结束会话
     * @note
     */
    typedef struct
    {
        uint8_t m_category;
        uint8_t m_action;
        uint8_t m_dialog_token;
        ieee80211_status_code_t m_status_code;
        ieee80211_addba_param_t m_parameter;
        uint16_t m_timeout_val;
        uint32_t m_fcs; // CRC,  4字节
    } __anos_packed ieee80211_addba_resp_frmbody_t;

    /**
     * @brief DELBA 帧体
     * @param m_category 类别, 标识 BA 功能帧, 固定为 ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK
     * @param m_action 功能, 标识 DELBA 帧, 固定为 ANOS_HA_MANAGE_FRAME_ACTION_DELBA
     * @param m_parameter 协商参数，携带删除会话操作的参数信息
     * @param m_reason_code 删除会话的原因码
     * @note
     */
    typedef struct
    {
        uint8_t m_category;
        uint8_t m_action;
        ieee80211_delba_param_t m_parameter;
        ieee80211_reason_code_e m_reason_code;
        uint32_t m_fcs; // CRC,  4字节
    } __anos_packed ieee80211_delba_frmbody_t;

    /**
     * @brief IEEE 802.11管理帧结构体定义
     * @param frmCtrl 帧控制字段,包含协议版本 类型 子类型等信息
     * @param duration_id 持续时间或标识字段,用于NAV设置或站点标识
     * @param dest_addr 目标地址(Addr 1 DA),接收方MAC地址,长度为ANOS_HIGH_MAC_ADDR_MAXLEN字节
     * @param src_addr 源地址(Addr 2 SA),发送方MAC地址,长度为ANOS_HIGH_MAC_ADDR_MAXLEN字节
     * @param bssid BSSID地址(Addr 3 BSSID),基本服务集标识符,长度为ANOS_HIGH_MAC_ADDR_MAXLEN字节
     * @param seq_ctrl 序列控制字段,包含序列号和分片号
     * @param frm_body 帧体联合体,根据帧类型包含不同管理帧内容
     *        有效成员:
     *        - \b auth 认证帧体(ieee80211_auth_frmbody_t)
     *        - \b deauth 去认证帧体(ieee80211_deauth_frmbody_t)
     *        - \b ehbeacon 扩展信标帧体(ieee80211_ehbeacon_frmbody_t)
     *        - \b probe_req 探测请求帧体(ieee80211_probe_req_frmbody_t)
     *        - \b probe_resp 探测响应帧体(ieee80211_probe_resp_frmbody_t)
     * @return None
     * @note FCS校验和预留4字节,由XPU填写,DMA传输时需额外传输4字节; 当前不支持所有关联帧类型
     */
    typedef struct
    {
        ieee80211_frm_ctrl_field_t frmCtrl;           // 帧控制字段
        uint16_t duration_id;                         // 持续时间或标识字段
        uint8_t dest_addr[ANOS_HIGH_MAC_ADDR_MAXLEN]; // Addr 1 DA: 目标地址
        uint8_t src_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];  // Addr 2 SA: 源地址
        uint8_t bssid[ANOS_HIGH_MAC_ADDR_MAXLEN];     // Addr 3 BSSID: BSSID地址
        uint16_t seq_ctrl;                            // 序列控制字段

        union
        {
            ieee80211_auth_frmbody_t auth;             // 认证帧体
            ieee80211_deauth_frmbody_t deauth;         // 去认证帧体
            ieee80211_ehbeacon_frmbody_t ehbeacon;     // 扩展信标帧体
            ieee80211_probe_req_frmbody_t probe_req;   // 探测请求帧体
            ieee80211_probe_resp_frmbody_t probe_resp; // 探测响应帧体
            //* 所有关联帧均不支持

        } frm_body; // 帧体联合体

        // uint32_t fcs; // 这里的校验和是预留的4字节,由XPU填写,DMA向下传输时需要多传4字节即可
    } __anos_align(2) ieee80211_mgmt_frm_t;

    /**
     * @brief IEEE 802.11数据帧结构体定义(ANOS私有协议扩展)
     * @param m_mac_hdr MAC头部,包含帧控制 地址字段等IEEE 802.11 MAC层信息
     * @param m_usrData 用户数据字段,可变长字段,信息元素或数据的起始点
     *        有效参数:
     *        - \b 长度为0时表示无用户数据
     * @return None
     * @note FCS校验和预留4字节,由XPU填写,DMA传输时需额外传输4字节
     */
    typedef struct
    {
        ieee80211_mac_hdr_t m_mac_hdr; // 802.11 MAC头部
        uint8_t m_usrData[0];          // 可变长字段,信息元素起始点

        //! uint32_t fcs; // 这里的校验和是预留的4字节,由XPU填写,DMA向下传输时需要多传4字节即可
    } __anos_packed ieee80211_data_frm_t;

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/
    extern anos_pktd_t *hybrid_access_bss_build_probe_req(const uint8_t *f_dest_addr,
                                                          const uint8_t *f_ssid,
                                                          const uint32_t f_ssid_len);
    extern anos_pktd_t *hybrid_access_bss_build_probe_resp(anos_ibss_t *f_bss_ptr,
                                                           uint8_t *f_dest_addr,
                                                           uint64_t f_tsf);
    extern anos_pktd_t *hybrid_access_bss_build_auth(anos_ibss_t *f_bss_ptr,
                                                     uint16_t f_transaction,
                                                     uint16_t f_auth_alg,
                                                     ieee80211_status_code_t f_status_code,
                                                     const uint8_t *f_dest_addr);
    extern anos_pktd_t *hybrid_access_bss_build_deauth(anos_ibss_t *f_bss_ptr,
                                                       const uint8_t *f_dest_addr,
                                                       ieee80211_reason_code_t f_reason_code);

    extern anos_pktd_t *hybrid_access_bss_build_cat_dataack(uint8_t *f_Ra_t, uint16_t f_sn);

    extern anos_err_t hybrid_access_bss_build_beacon(anos_pktd_t *f_pkt_node_p,
                                                     const uint8_t *f_bssid,
                                                     const uint64_t f_time_stamp,
                                                     const uint8_t f_MCS,
                                                     const uint8_t f_level,
                                                     const anos_bool_t f_cat_beacon);
    extern anos_err_t hybrid_access_bss_build_data(anos_pktd_t *f_pkt_node_p,
                                                   const uint8_t *f_bssid,
                                                   const uint8_t f_MCS,
                                                   const uint8_t *f_dstAddr,
                                                   anos_bool_t f_isNeedAck,
                                                   uint8_t f_rat_queue_idx);
    anos_pktd_t *hybrid_access_bss_build_addba_req(anos_ibss_t *f_bss_ptr,
                                                   const uint8_t *f_dest_addr,
                                                   const uint8_t f_tid,
                                                   const uint16_t f_start_SN,
                                                   const uint16_t f_buffer_size,
                                                   const uint16_t f_timeout_val,
                                                   const uint8_t dialog_token);
    anos_pktd_t *hybrid_access_bss_build_addba_resp(anos_ibss_t *f_bss_ptr,
                                                    const uint8_t *f_dest_addr,
                                                    const uint8_t f_dialog_token,
                                                    const uint16_t f_status_code,
                                                    const uint8_t f_tid,
                                                    const uint16_t f_buffer_size,
                                                    const uint16_t f_timeout_val);
    anos_pktd_t *hybrid_access_bss_build_delba(anos_ibss_t *f_bss_ptr,
                                               const uint8_t *f_dest_addr,
                                               uint8_t f_tid,
                                               uint8_t f_is_initiator,
                                               uint16_t f_reason_code);
    anos_pktd_t *hybrid_access_build_BAR_frame(uint8_t *f_ra_addr,
                                               ieee80211_BAR_BA_ctrl_t f_bar_ctrl,
                                               uint16_t f_start_sn);
    anos_pktd_t *hybrid_access_build_BA_frame(const uint8_t *f_ra_addr,
                                              BA_version f_ba_ver,
                                              ieee80211_BAR_BA_ctrl_t f_ba_ctrl,
                                              uint16_t f_start_sn,
                                              const uint8_t *f_bitmap_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANSO80211FRM_H_PROTECT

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