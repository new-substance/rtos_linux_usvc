//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-20 13:07:09
 * File Name: anoscatlmac.h
 * Module Name: anos cat retrans
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-20
 * ------------------
 * Description:
 * ANOS 受控接入 low mac 重传逻辑
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSCATLMAC_H_PROTECT
#define __ANOSCATLMAC_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anospktd.h"
#include "anospktgen.h"
#include "anoshash.h"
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
                            Define
    \*-------------------------------------------------------*/
#define BA_SESSION_HASH_TABLE_SIZE (256U) // BA会话哈希表大小
#define ANOS_MAX_TX_WAIT_ACK_LIST_LENGTH (512U)

#define MAX_SN (4096U)                                  // 序列号是12位的，范围是 0-4095
#define BA_MAX_BITMAP_SIZE (128U)                       // 对应结构体中 receive_bitmap[128] 的固定大小
#define ADDBA_REQUEST_TIMEOUT_MS (1500U)                // 等待ADDBA响应的单次超时时间 （单位ms）
#define INITIATOR_SESSION_TIMEOUT_TU (3000UL)           // 等待会话超时时间 （单位TU = 1024μs）
#define BA_BUFFER_SIZE ANOS_MAX_TX_WAIT_ACK_LIST_LENGTH // 建议的接收缓冲区大小
#define BAR_TRIGGER_INTERVAL_PKTS (BA_BUFFER_SIZE / 4)  // 发送BAR重传间隔包数

    /*-------------------------------------------------------*\
                           Enum/Union/Struct
        \*-------------------------------------------------------*/

    typedef struct
    {
        uint8_t m_peer_mac[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 对端设备的MAC地址 （数据接收方）
        uint8_t m_tid;                                 // 要建立BA会话的TID
    } ba_session_key_t;

    /**
     * @brief 发送会话交互事务的状态
     */
    typedef enum
    {
        STATE_IDLE,      // 空闲状态
        STATE_PENDING,   // 请求已发送, 正在等待响应
        STATE_ACTIVE,    // 会话处于活跃中
        STATE_FAILED,    // 失败 (超时或被拒绝)
        STATE_TIMED_OUT, // 明确因超时而失败
        STATE_INACTIVE,  // 会话处于不活跃中

    } ba_tx_session_state_e;

    /**
     * @brief BA发送端会话交互参数结构体
     * @note  这个结构体封装了一次完整的 ADDBA Request -> Response 事务
     */
    typedef struct
    {
        // --- 发送端会话的标识 ---
        ba_session_key_t m_session_key; // 会话键 (对端MAC地址 + TID)
        // --- 内部管理参数 ---
        uint16_t m_starting_sequence_number;          // 起始序列号
        ba_tx_session_state_e m_state;                // 当前事务的状态
        anos_time_t m_tx_time_us;                     // 请求发送的时间戳 (用于超时计算)
        uint16_t m_sequence_number_pool;              // 该会话的数据包序列池 (用于匹配ACK)
        uint16_t m_last_bar_sn;                       // 上次发送BAR时的包序列号
        anos_hash_table_t *cat_wait_ack_hash_table_t; // 该会话数据包等待ACK哈希表

        // --- 交互参数 ---
        uint8_t m_dialog_token;                // 本次事务所使用的对话令牌
        ieee80211_status_code_t m_status_code; // 从addba响应中获取的状态码
        uint16_t m_negotiated_buffer_size;     // 协商确定的缓冲区大小 (即窗口大小)
                                               //   uint16_t       negotiated_timeout_val;

    } ba_tx_session_t;
    /**
     * @brief BA接收端会话交互参数结构体
     * @note  这个结构体用于接收端, 长期存储一个已建立的BA会话的状态。
     */
    typedef struct
    {
        // --- 接收端会话的标识 ---
        ba_session_key_t m_session_key; // 会话键 (对端MAC地址 + TID)

        // --- 内部管理参数 ---
        // uint64_t receive_bitmap; // 压缩的接收位图
        uint8_t m_receive_bitmap[128];  // 非压缩接收位图
        anos_time_t m_rx_time_us;       // 请求发送的时间戳 (用于超时计算)
        anos_pktd_t **m_reorder_buffer; // 重排序缓冲区指针数组

        // --- 交互参数 ---
        uint8_t m_dialog_token;              // 本次事务所使用的对话令牌
        uint16_t m_starting_sequence_number; // 协商确定的起始序列号
        uint16_t m_buffer_size;              // 协商确定的缓冲区大小 (即窗口大小)
        uint16_t m_timeout_val;              // 协商确定的超时值

    } ba_rx_session_t;
    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t ANOS_CAT_LMAC_Init(void);
    extern anos_err_t ANOS_CAT_Tx_Wait_ACK_Add(anos_pktd_t *f_enqElem_ptr);
    extern anos_err_t ANOS_CAT_LMAC_Trans(anos_pktd_t *f_enqElem_ptr);
    anos_err_t ANOS_CAT_LMAC_Recv_Proc(anos_pktd_t *f_pktd_ptr);
    anos_err_t ANOS_CAT_BA_Timeout_Handle(void);
    anos_err_t ANOS_CAT_BA_Session_Pre_build(void);
    void ANOS_CAT_BA_Reorder_And_Pass_Up(ba_rx_session_t *session, anos_list_t *f_pass_up_list);
    anos_bool_t ANOS_CAT_Responder_Recv_CATData(anos_pktd_t *f_pktd_ptr, ba_rx_session_t **ret_rx_session_ptr);
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSCAT_RETRANS_H_PROTECT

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