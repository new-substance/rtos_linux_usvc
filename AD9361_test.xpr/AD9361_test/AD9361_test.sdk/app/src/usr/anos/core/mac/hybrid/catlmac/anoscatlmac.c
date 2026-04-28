//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-20 13:13:19
 * File Name: anoscat_lmac.c
 * Module Name: anos cat retrans
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 *---------------
 * v-alpha  | 25-01-20
 *---------------
 * Description:
 * ANOS 受控接入 low mac 重传逻辑
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
            Include
\*---------------------------*/
#include "anoscore.h"
#include "anoscatlmac.h"
#include "xbsp_sgdma.h"
#include "xbsp_scutimer.h"
#include "anos_ha_lmac.h"
#include "anoshash.h"
#include "anoshash_ex.h"
#include "anos80211frm.h"
#include <stdint.h> // 确保包含了类型定义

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
#define MAC_ADDR_FMT "%02x:%02x:%02x:%02x:%02x:%02x"
#define MAC_ADDR_ARG(addr) (addr)[0], (addr)[1], (addr)[2], (addr)[3], (addr)[4], (addr)[5]

    anos_hash_table_t *g_txSession_hash_table_ptr;

    anos_hash_table_t *g_rxSession_hash_table_ptr;
    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static anos_bool_t anos_search_retrans_times(anos_pktd_t *pkt_raw);
    static anos_err_t anos_modify_retrans_status(anos_pktd_t *pkt_raw, anos_bool_t retrans);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief anos_search_retrans_times
     * @param pkt_raw anos_pktd_t * 将要修改的包
     * @note 查询数据包重传次数是否超过上限
     */
    static anos_bool_t anos_search_retrans_times(anos_pktd_t *pkt_raw)
    {
        if (pkt_raw == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the packet for inquire is NULL!\n\r");
            return ANOS_FALSE;
        }
        if (pkt_raw->m_retrans_ctr.m_retransNum >= pkt_raw->m_retrans_ctr.m_retransNumMax)
        {
            return ANOS_TRUE;
        }
        else
        {
            return ANOS_FALSE;
        }
    }

    /**
     * @brief anos_modify_retrans_status
     * @param pkt_raw anos_pktd_t * 将要修改的包
     * @param retrans anos_bool_t 是否将包状态改为重传
     * @note 发送数据包并将其加入等待ACK链表中
     */
    static anos_err_t anos_modify_retrans_status(anos_pktd_t *pkt_raw, anos_bool_t retrans)
    {
        if (pkt_raw == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the packet for modify status is NULL!\n\r");
            return ANOS_ERROR;
        }
        if (retrans)
        {
            pkt_raw->m_retrans_ctr.m_isRetrans = ANOS_TRUE;
            pkt_raw->m_retrans_ctr.m_retransNum++;
        }
        else
        {
            pkt_raw->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
            pkt_raw->m_retrans_ctr.m_retransNum = 0;
        }

        return ANOS_EOK;
    }

    /**
     * @brief 比较发送/接收会话哈希键值
     * @param f_key1_ptr 哈希键指针
     * @param f_key2_ptr 哈希键指针
     * @return anos_bool_t 比较结果:ANOS_TRUE-f_key1_ptr与f_key2_ptr匹配;ANOS_FALSE-f_key1_ptr与f_key2_ptr不匹配
     */
    static anos_bool_t anos_hash_ex_session_cmp(const void *f_key1_ptr, const void *f_key2_ptr)
    {
        uint8_t ix = 0;
        ba_session_key_t *session_key1_ptr = (uint8_t *)f_key1_ptr;
        ba_session_key_t *session_key2_ptr = (uint8_t *)f_key2_ptr;

        for (ix = 0; ix < ANOS_HIGH_MAC_ADDR_MAXLEN; ix++)
        {
            if (session_key1_ptr->m_peer_mac[ix] != session_key2_ptr->m_peer_mac[ix])
            {
                return ANOS_FALSE;
            }
        }
        if (session_key1_ptr->m_tid != session_key2_ptr->m_tid)
        {
            return ANOS_FALSE;
        }
        return ANOS_TRUE;
    }

    /**
     * @brief 在g_txSession_hash_table_ptr哈希表中查找匹配的发送会话（带中断屏蔽）
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_tx_session_t* 找到的会话指针,未找到返回ANOS_NULL
     */
    static ba_tx_session_t *find_tx_session_itmask(uint8_t *peer_mac, uint8_t tid)
    {
        ba_session_key_t session_key;
        session_key.m_tid = tid;
        memcpy(session_key.m_peer_mac, peer_mac, ANOS_HIGH_MAC_ADDR_MAXLEN);
        _critical_sec_start(find);
        ba_tx_session_t *foundSession_ptr = (ba_tx_session_t *)anos_hash_table_find(g_txSession_hash_table_ptr, &session_key);
        _critical_sec_end(find);
        if (foundSession_ptr != ANOS_NULL)
        {
            return foundSession_ptr;
        }
        return ANOS_NULL;
    }

    /**
     * @brief 在g_txSession_hash_table_ptr哈希表中查找匹配的发送会话（不带中断屏蔽）
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_tx_session_t* 找到的会话指针,未找到返回ANOS_NULL
     */
    static ba_tx_session_t *find_tx_session(uint8_t *peer_mac, uint8_t tid)
    {
        ba_session_key_t session_key;
        session_key.m_tid = tid;
        memcpy(session_key.m_peer_mac, peer_mac, ANOS_HIGH_MAC_ADDR_MAXLEN);
        ba_tx_session_t *foundSession_ptr = (ba_tx_session_t *)anos_hash_table_find(g_txSession_hash_table_ptr, &session_key);
        if (foundSession_ptr != ANOS_NULL)
        {
            return foundSession_ptr;
        }
        return ANOS_NULL;
    }

    /**
     * @brief 在g_rxSession_hash_table_ptr哈希表中查找匹配的发送会话（带中断屏蔽）
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_rx_session_t* 找到的会话指针,未找到返回ANOS_NULL
     */
    static ba_rx_session_t *find_rx_session_itmask(uint8_t *peer_mac, uint8_t tid)
    {
        ba_session_key_t session_key;
        session_key.m_tid = tid;
        memcpy(session_key.m_peer_mac, peer_mac, ANOS_HIGH_MAC_ADDR_MAXLEN);
        _critical_sec_start(find);
        ba_tx_session_t *foundSession_ptr = (ba_tx_session_t *)anos_hash_table_find(g_rxSession_hash_table_ptr, &session_key);
        _critical_sec_end(find);
        if (foundSession_ptr != ANOS_NULL)
        {
            return foundSession_ptr;
        }
        return ANOS_NULL;
    }

    /**
     * @brief 在g_rxSession_hash_table_ptr哈希表中查找匹配的发送会话（不带中断屏蔽）
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_rx_session_t* 找到的会话指针,未找到返回ANOS_NULL
     */
    static ba_rx_session_t *find_rx_session(uint8_t *peer_mac, uint8_t tid)
    {
        ba_session_key_t session_key;
        session_key.m_tid = tid;
        memcpy(session_key.m_peer_mac, peer_mac, ANOS_HIGH_MAC_ADDR_MAXLEN);
        ba_tx_session_t *foundSession_ptr = (ba_tx_session_t *)anos_hash_table_find(g_rxSession_hash_table_ptr, &session_key);
        if (foundSession_ptr != ANOS_NULL)
        {
            return foundSession_ptr;
        }
        return ANOS_NULL;
    }

    /**
     * @brief 分配或复用BA发送端会话
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_tx_session_t* 分配或复用的会话指针,失败返回ANOS_NULL
     */
    static ba_tx_session_t *tx_session_malloc(uint8_t *peer_mac, uint8_t tid)
    {
        // 根据 对端MAC地址 和 TID 查找是否已存在会话
        ba_tx_session_t *foundSession_ptr = find_tx_session_itmask(peer_mac, tid);

        // 判断会话是否存在，并进行相应处理
        if (ANOS_NULL == foundSession_ptr)
        {
            // 会话不存在，创建一个新的
            LOCAL_PRINTF("INF: No existing session for peer MAC [ " MAC_ADDR_FMT " ] TID %d. Creating a new one.\n\r", MAC_ADDR_ARG(peer_mac), tid);
            foundSession_ptr = (ba_tx_session_t *)anos_calloc(1, sizeof(ba_tx_session_t));
            if (ANOS_NULL == foundSession_ptr)
            {
                LOCAL_PRINTF("ERR: Failed to allocate memory for a new BA session.\n\r");
                return ANOS_NULL;
            }

            // 初始化新会话
            memset(foundSession_ptr, 0, sizeof(ba_tx_session_t));
            foundSession_ptr->m_state = STATE_IDLE;
            foundSession_ptr->m_session_key.m_tid = tid;
            foundSession_ptr->m_starting_sequence_number = foundSession_ptr->m_sequence_number_pool;
            foundSession_ptr->m_dialog_token = 1; // 非0，初始对话标记
            memcpy(foundSession_ptr->m_session_key.m_peer_mac, peer_mac, 6);
            foundSession_ptr->cat_wait_ack_hash_table_t = anos_hash_table_create(ANOS_MAX_TX_WAIT_ACK_LIST_LENGTH,
                                                                                 anos_hash_ex_modular_u16,
                                                                                 anos_hash_ex_keycmp_u16,
                                                                                 ANOS_NULL,
                                                                                 ANOS_NULL);
            if (foundSession_ptr->cat_wait_ack_hash_table_t == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Create CAT Tx Wait ACK Hash Table failed in tx_session_malloc!\n\r");
                return ANOS_NULL;
            }

            _critical_sec_start(add);
            if (anos_hash_table_add(g_txSession_hash_table_ptr, &foundSession_ptr->m_session_key, foundSession_ptr) != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Add txSession_ptr to g_txSession_hash_table_ptr failed in tx_session_malloc!\n\r");
                _critical_sec_end(add);
                return ANOS_NULL;
            }
            _critical_sec_end(add);
        }
        else
        {
            LOCAL_PRINTF("INF: Found existing session for peer MAC [ " MAC_ADDR_FMT " ] TID %d. Reusing it.\n\r", MAC_ADDR_ARG(peer_mac), tid);
        }
        return foundSession_ptr;
    }

    /**
     * @brief 分配或复用BA接收端会话
     * @param peer_mac 对端mac地址
     * @param tid 对端会话ID
     * @return ba_rx_session_t* 分配或复用的会话指针,失败返回ANOS_NULL
     */
    static ba_rx_session_t *rx_session_malloc(uint8_t *peer_mac, uint8_t tid)
    {
        // 检查是否已存在一个相同的会话
        ba_rx_session_t *foundSession_ptr = find_rx_session_itmask(peer_mac, tid);

        if (foundSession_ptr == ANOS_NULL)
        {
            // 决定是否接受请求 & 创建本地会话
            //  主要的拒绝理由是资源不足（无法分配会话内存）。
            foundSession_ptr = (ba_rx_session_t *)anos_calloc(1, sizeof(ba_rx_session_t));

            if (foundSession_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Failed to allocate memory for new RX session.\n\r");
                return ANOS_NULL;
            }
            else
            {
                memcpy(foundSession_ptr->m_session_key.m_peer_mac, peer_mac, ANOS_HIGH_MAC_ADDR_MAXLEN);
                foundSession_ptr->m_session_key.m_tid = tid;
                memset(foundSession_ptr->m_receive_bitmap, 0, BA_MAX_BITMAP_SIZE);
                _critical_sec_start(add);
                if (anos_hash_table_add(g_rxSession_hash_table_ptr, &foundSession_ptr->m_session_key, foundSession_ptr) != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: Add rxSession_ptr to g_rxSession_hash_table_ptr failed in rx_session_malloc!\n\r");
                    _critical_sec_end(add);
                    return ANOS_NULL;
                }
                _critical_sec_end(add);
            }
        }
        else
        {
            LOCAL_PRINTF("INF: Found existing RX session for peer MAC [ " MAC_ADDR_FMT " ] TID %d. Reusing it.\n\r", MAC_ADDR_ARG(peer_mac), tid);
        }
        return foundSession_ptr;
    }

    /**
     * @brief 清理BA接收会话和其中所有缓冲区中的数据包
     * @param rx_session_ptr 指向要清理的BA接收会话
     */
    static void rx_session_cleanup(ba_rx_session_t *rx_session_ptr)
    {
        if (rx_session_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: rx_session_ptr is NULL in rx_session_cleanup!\n\r");
            return;
        }

        // 从哈希表中移除该会话
        _critical_sec_start(del);
        anos_hash_table_del(g_rxSession_hash_table_ptr, &rx_session_ptr->m_session_key);

        // 释放缓冲区中的残留数据包
        for (uint16_t i = 0; i < rx_session_ptr->m_buffer_size; ++i)
        {
            if (rx_session_ptr->m_reorder_buffer[i] != ANOS_NULL)
            {
                ANOS_Pktd_Free_ItMask(rx_session_ptr->m_reorder_buffer[i]);
                rx_session_ptr->m_reorder_buffer[i] = ANOS_NULL;
            }
        }
        anos_free(rx_session_ptr->m_reorder_buffer);
        anos_free(rx_session_ptr);
        _critical_sec_end(del);
    }

    /**
     * @brief 清理BA发送会话和其中所有等待ACK的数据包
     * @param tx_session_ptr 指向要清理的BA发送会话
     */
    static void tx_session_cleanup(ba_tx_session_t *tx_session_ptr)
    {
        if (tx_session_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: tx_session_ptr is NULL in tx_session_cleanup!\n\r");
            return;
        }
        // 从哈希表中移除该会话
        _critical_sec_start(del);
        anos_hash_table_del(g_txSession_hash_table_ptr, &tx_session_ptr->m_session_key);

        anos_hash_node_t *it_hash_node = ANOS_NULL;
        anos_hash_node_t *next_hash_node = ANOS_NULL;
        anos_pktd_t *temp_pkt;
        anos_hash_table_foreach_safe(tx_session_ptr->cat_wait_ack_hash_table_t, it_hash_node, next_hash_node)
        {
            temp_pkt = (anos_pktd_t *)(it_hash_node->m_val_ptr);
            ANOS_Pktd_Free_ItMask(temp_pkt);
        }
        anos_hash_table_destroy(tx_session_ptr->cat_wait_ack_hash_table_t);
        anos_free(tx_session_ptr);
        _critical_sec_end(del);
    }

    /**
     * @brief 启动或轮询一个ADDBA事务 (发送请求并等待响应)
     * @param f_bss_ptr     当前BSS的上下文
     * @param f_session 指向本次ADDBA事务的上下文结构体
     * @return ANOS_OTHER 事务仍在进行中
     * @note 需要根据返回值和 f_session->m_state 判断最终结果。
     */
    static anos_err_t ANOS_CAT_Initiator_Send_AddbaReq(anos_ibss_t *f_bss_ptr,
                                                       ba_tx_session_t *f_session)
    {
        if (f_bss_ptr == ANOS_NULL || f_session == ANOS_NULL)
        {
            return ANOS_ERROR;
        }
        ieee80211_addba_req_frmbody_t *addba_req_ptr;
        // 状态机处理
        switch (f_session->m_state)
        {
        case STATE_IDLE:
        {
            // 状态: IDLE , 发送ADDBA请求
            LOCAL_PRINTF("INF: Starting ADDBA transaction for TID %d.\n\r", f_session->m_session_key.m_tid);
            uint16_t start_sn = f_session->m_starting_sequence_number << 4; // 序列号左移4位, 因为802.11帧中序列号字段的低4位是分段号

            // 构建ADDBA请求帧
            anos_pktd_t *addba_req_pktd = hybrid_access_bss_build_addba_req(f_bss_ptr,
                                                                            f_session->m_session_key.m_peer_mac,
                                                                            f_session->m_session_key.m_tid,
                                                                            start_sn,
                                                                            BA_BUFFER_SIZE,
                                                                            INITIATOR_SESSION_TIMEOUT_TU,
                                                                            f_session->m_dialog_token);
            if (addba_req_pktd == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Failed to build ADDBA Request packet.\n\r");
                f_session->m_state = STATE_FAILED;
                return ANOS_ERROR; // 事务失败结束
            }

            // 检测到有数据包，发送ADDBA请求帧，为使其先用数据包发送，直接加入Tx_Wait_TransQ队列
            anos_pktd_process_trace(addba_req_pktd, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);
            if (ANOS_EOK != ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, addba_req_pktd))
            {
                LOCAL_PRINTF("ERR: addba_req_pktd to wait process list failed!\n\r");
                f_session->m_state = STATE_FAILED;
                // ANOS_Pktd_Free_ItMask(addba_req_pktd);
                return ANOS_ERROR; // 事务失败结束
            }

            // 记录事务状态, 准备等待响应
            addba_req_ptr = (ieee80211_addba_req_frmbody_t *)addba_req_pktd->m_payload_start_ptr;
            f_session->m_tx_time_us = anos_get_gtime_us();
            f_session->m_state = STATE_PENDING;
            return ANOS_OTHER; // 事务正在进行中
        }
        case STATE_PENDING:
        {
            // 状态: PENDING 正在等待响应, 检查超时
            anos_time_t time_now = anos_get_gtime_us();
            anos_time_t timeout_threshold_us = (uint64_t)ADDBA_REQUEST_TIMEOUT_MS * 1000;
            if (time_now - f_session->m_tx_time_us > timeout_threshold_us)
            {
                LOCAL_PRINTF("CWR: ADDBA session timed out for TID %d.\n\r", f_session->m_session_key.m_tid);
                f_session->m_state = STATE_TIMED_OUT;
            }
            return ANOS_OTHER; // 事务正在进行中
        }

        case STATE_INACTIVE:
        case STATE_ACTIVE:
            // f_session->m_tx_time_us = anos_get_gtime_us();
            return ANOS_EOK;
        default:
            return ANOS_ERROR;
        }

        return ANOS_ERROR; // 不应到达这里
    }

    /**
     * @brief 当收到ADDBA响应时, 由主接收任务调用此函数
     * @param f_pktd_ptr 指向收到的ADDBA响应帧
     * @return ANOS_EOK 处理成功
     */
    static anos_err_t ANOS_CAT_Initiator_Recv_AddbaResp(anos_pktd_t *f_pktd_ptr)
    {
        ieee80211_mac_hdr_t *mac_hdr = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
        ieee80211_addba_resp_frmbody_t *resp_body = (ieee80211_addba_resp_frmbody_t *)f_pktd_ptr->m_payload_start_ptr;
        uint8_t *peer_mac = mac_hdr->m_addr_2; // 请求的发起方

        // 从响应帧的 BA Parameter Set 字段中提取TID
        uint8_t tid = resp_body->m_parameter.m_TID;
        // 查找匹配的会话
        //  找到那个Dialog Token和MAC地址都匹配的会话。
        ba_tx_session_t *foundSession_ptr = find_tx_session_itmask(peer_mac, tid);
        if (foundSession_ptr == ANOS_NULL)
        {
            // 这不一定是个错误。我们可能收到了一个过时的响应，
            // 其对应的请求事务可能已经超时被清除了。
            LOCAL_PRINTF("INF: Received an ADDBA response with no matching pending session (TID: %d, Token: %d). Ignoring.\n\r",
                         tid, resp_body->m_dialog_token);
            return ANOS_EOK;
        }
        if (foundSession_ptr->m_dialog_token != resp_body->m_dialog_token || foundSession_ptr->m_state != STATE_PENDING)
        {
            LOCAL_PRINTF("WAR: Received ADDBA response with mismatched dialog token or invalid session state (TID: %d, Token: %d). Ignoring.\n\r",
                         tid, resp_body->m_dialog_token);
            return ANOS_EOK;
        }

        // 处理响应并更新会话状态
        //  读取响应帧中的状态码字段,并更新时间戳
        foundSession_ptr->m_status_code = resp_body->m_status_code;
        foundSession_ptr->m_tx_time_us = anos_get_gtime_us();
        if (foundSession_ptr->m_status_code == e_ieee80211_status_success)
        {
            // 对方同意建立BA会话
            foundSession_ptr->m_state = STATE_ACTIVE;
            foundSession_ptr->m_negotiated_buffer_size = resp_body->m_parameter.m_buffer_size;
            // 从响应中解析其他参数（如对方建议的超时时间）并更新到session结构体中
            //...
            LOCAL_PRINTF("INF: Session setup SUCCESS for TID %d and peer MAC [ " MAC_ADDR_FMT " ]. Session is now ACTIVE.\n\r", foundSession_ptr->m_session_key.m_tid, MAC_ADDR_ARG(foundSession_ptr->m_session_key.m_peer_mac));
        }
        else
        {
            // 对方拒绝了请求
            foundSession_ptr->m_state = STATE_FAILED;
            LOCAL_PRINTF("CWR: Session setup FAILED for TID %d and peer MAC [ " MAC_ADDR_FMT " ] with status code %d.\n\r", foundSession_ptr->m_session_key.m_tid, MAC_ADDR_ARG(foundSession_ptr->m_session_key.m_peer_mac), foundSession_ptr->m_status_code);
        }
        // 释放接收到的响应帧
        ANOS_Pktd_Free_ItMask(f_pktd_ptr);
        return ANOS_EOK;
    }

    /**
     * @brief 处理接收到的非压缩BA (Block Ack)帧
     * @param f_pktd_ptr 指向BA帧的包指针
     * @return ANOS_EOK 处理成功
     * @note
     *      这是发送方(Initiator)的逻辑。收到对端回送的BA帧后，本函数负责：
     *      1. 判断该BA帧是否有效：只要BA帧的覆盖范围与本地发送窗口有任何交集，该BA帧就被认为是有效的。
     *          只遍历发送窗口与BA位图覆盖范围的交集部分。
     *      2. 更新状态：根据BA位图，将被确认(ACK)的数据包从等待列表中移除并释放。
     *         未被确认(NACK)的包则准备进行重传。
     *      3. 滑动窗口：向前滑动发送窗口，释放已被确认的序列号空间。
     *      4. 触发重传：对所有未被确认的数据包，检查其重传次数是否已达上限，若未达上限则将其加入重传列表。
     */
    static anos_err_t ANOS_CAT_Initiator_Recv_Uncompressed_BA(anos_pktd_t *f_pktd_ptr)
    {
        ieee80211_UNCOMPRESSED_BA_frm_t *ba_frame = (ieee80211_UNCOMPRESSED_BA_frm_t *)f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;

        uint16_t ba_start_sn = ba_frame->m_start_SN >> 4;

        ba_tx_session_t *session_ptr = (ba_tx_session_t *)find_tx_session_itmask(ba_frame->m_addr_ta, (ba_frame->m_BA_ctrl.m_TID_or_TID_num & 0x0F));
        if (session_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: No matching BA TX session found for received BA frame. Ignoring.\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        // 检查发送窗口与BA帧覆盖范围是否有交集
        const uint16_t sender_window_start_sn = session_ptr->m_starting_sequence_number;
        const uint16_t sender_window_size = session_ptr->m_negotiated_buffer_size;
        const uint16_t ba_coverage_size = IEEE80211_BA_FRAME_UNCOMPRESSED_BITMAP_SIZE * 8; // BA位图固定覆盖1024个SN

        // 判断发送端窗口和接收窗口是否有交集
        if (((ba_start_sn - sender_window_start_sn + MAX_SN) % MAX_SN) >= sender_window_size ||
            ((sender_window_start_sn - ba_start_sn + MAX_SN) % MAX_SN) >= sender_window_size)
        {
            // LOCAL_PRINTF("DBG: BA frame is too old. WinStart=%u, BA_Start=%u. No overlap. Ignoring.\n\r",
            //              sender_window_start_sn, ba_start_sn);
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_EOK;
        }

        // 交集的起始点
        uint16_t intersection_start_sn = ba_start_sn;
        // 交集的结束点
        uint16_t intersection_end_sn = (sender_window_start_sn + sender_window_size - 1) % MAX_SN;
        if (((sender_window_start_sn - ba_start_sn + MAX_SN) % MAX_SN) < sender_window_size)
        {
            intersection_start_sn = sender_window_start_sn;
            intersection_end_sn = (ba_start_sn + sender_window_size - 1) % MAX_SN;
        }

        uint16_t intersection_size = ((intersection_end_sn - intersection_start_sn + MAX_SN) % MAX_SN) + 1;

        uint16_t acked_count = 0;
        uint16_t nacked_count = 0;

        for (uint16_t i = 0; i < intersection_size; ++i)
        {
            uint16_t sn_to_check = (intersection_start_sn + i) % MAX_SN;
            uint16_t sn_key_in_hash = sn_to_check << 4;

            _critical_sec_start(find);
            anos_pktd_t *temp_pktd_ptr = anos_hash_table_find(session_ptr->cat_wait_ack_hash_table_t, &sn_key_in_hash);
            _critical_sec_end(find);

            // 如果哈希表中没有这个包（可能没发送，或已被之前的BA确认），则直接处理交集中的下一个SN。
            if (temp_pktd_ptr == ANOS_NULL)
            {
                continue;
            }

            uint16_t offset_in_ba = (sn_to_check - ba_start_sn + MAX_SN) % MAX_SN;

            uint16_t byte_idx_in_ba = offset_in_ba / 8;
            uint8_t bit_idx_in_ba = offset_in_ba % 8;

            if ((ba_frame->m_bitmap_ptr[byte_idx_in_ba] >> bit_idx_in_ba) & 0x01)
            {
                // 包被成功确认
                _critical_sec_start(del0);
                anos_hash_table_del(session_ptr->cat_wait_ack_hash_table_t, &sn_key_in_hash);
                _critical_sec_end(del0);
                ANOS_Pktd_Free_ItMask(temp_pktd_ptr);
                acked_count++;
            }
            else
            {
                // 包未被确认，需要重传
                if (anos_search_retrans_times(temp_pktd_ptr) == ANOS_TRUE)
                {
                    // 达到最大重传次数，放弃这个包
                    _critical_sec_start(del1);
                    anos_hash_table_del(session_ptr->cat_wait_ack_hash_table_t, &sn_key_in_hash);
                    _critical_sec_end(del1);
                    ANOS_Pktd_Free_ItMask(temp_pktd_ptr);
                }
                else
                {
                    // 未达到最大次数，将其重传
                    if (anos_modify_retrans_status(temp_pktd_ptr, ANOS_TRUE) != ANOS_EOK)
                    {
                        LOCAL_PRINTF("ERR: modify packet failed!\n\r");
                        return ANOS_ERROR;
                    }

                    anos_pktd_process_trace(temp_pktd_ptr, ANOS_PKTD_PROCESS_CAT_RESTRANS_MASK);

                    if (ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq((anos_tx_queue_prority_t)temp_pktd_ptr->m_priority, temp_pktd_ptr) != ANOS_EOK)
                    {
                        LOCAL_PRINTF("ERR: packet enqueue CAT Tx wait Trans Queue failed in ANOS_CAT_Initiator_Recv_Uncompressed_BA!\n\r");
                        return ANOS_ERROR;
                    }
                    nacked_count++;
                }
            }
        }

        // 更新窗口起始序列号：从当前窗口起点开始，向前找到第一个仍在等待ACK的包。
        uint16_t new_start_sn = session_ptr->m_starting_sequence_number;
        for (uint16_t offset = 0; offset < sender_window_size; ++offset)
        {
            uint16_t sn_to_check = (session_ptr->m_starting_sequence_number + offset) % MAX_SN;
            uint16_t sn_key = sn_to_check << 4;

            _critical_sec_start(find1);
            if (anos_hash_table_find(session_ptr->cat_wait_ack_hash_table_t, &sn_key) == ANOS_NULL)
            {
                new_start_sn = (sn_to_check + 1) % MAX_SN;
            }
            else
            {
                // 遇到第一个未被ACK的包，滑动停止
                break;
            }
            _critical_sec_end(find1);
        }
        session_ptr->m_starting_sequence_number = new_start_sn;

        static uint16_t info_count = 0;
        info_count++;
        if (info_count >= 100)
        {
            LOCAL_PRINTF("INF: BA processed. ACKed: %u, NACKed (for retrans): %u. New window start SN: %u.count = %d.\n\r",
                         acked_count, nacked_count, session_ptr->m_starting_sequence_number, info_count);
        }

        ANOS_Pktd_Free_ItMask(f_pktd_ptr);
        return ANOS_EOK;
    }

    /**
     * @brief 发送端(Initiator)发送一个BAR (Block Ack Request)帧
     * @param f_session 指向发送端的BA会话
     * @return ANOS_EOK 发送成功
     */
    static anos_err_t ANOS_CAT_Initiator_Send_BAR(ba_tx_session_t *f_session)
    {
        if (f_session == ANOS_NULL)
        {
            return ANOS_ERROR;
        }

        // BAR控制字段
        ieee80211_BAR_BA_ctrl_t bar_ctrl;
        bar_ctrl.m_ack_policy = 1; // BAR帧通常不需要ACK
        bar_ctrl.m_multi_TID = 0;
        bar_ctrl.m_bitmap = 0; // 请求一个不带压缩位图的BA
        bar_ctrl.m_TID_or_TID_num = f_session->m_session_key.m_tid;
        bar_ctrl.m_reserved = 0;

        //  使用会话的起始序列号作为BAR的起始序列号
        anos_pktd_t *bar_pktd_ptr = hybrid_access_build_BAR_frame(f_session->m_session_key.m_peer_mac,
                                                                  bar_ctrl,
                                                                  f_session->m_starting_sequence_number << 4);

        // 将构建好的BAR帧加入发送队列
        anos_pktd_process_trace(bar_pktd_ptr, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);
        if (ANOS_EOK != ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, bar_pktd_ptr))
        {
            LOCAL_PRINTF("ERR: bar_pktd_ptr to wait process list failed!\n\r");
            // ANOS_Pktd_Free_ItMask(bar_pktd_ptr);
            return ANOS_ERROR; // 事务失败结束
        }

        // LOCAL_PRINTF("INF: Sent BAR frame for TID %d and peer MAC [ " MAC_ADDR_FMT " ], starting_sequence_number %d.\n\r", f_session->m_session_key.m_tid, MAC_ADDR_ARG(f_session->m_session_key.m_peer_mac), f_session->m_starting_sequence_number);
        return ANOS_EOK;
    }

    /**
     * @brief 发送端(Initiator)发送一个DELBA (Delete Block Ack)帧来拆除会话
     * @param f_session 指向要被拆除的BA会话
     * @param f_reason_code 拆除会话的原因
     * @return ANOS_EOK 发送成功
     */
    static anos_err_t ANOS_CAT_Initiator_Send_DELBA(ba_tx_session_t *f_session, ieee80211_reason_code_e f_reason_code)
    {
        if (f_session == ANOS_NULL)
        {
            return ANOS_ERROR;
        }

        //  构建DELBA请求帧
        anos_pktd_t *delba_pktd = hybrid_access_bss_build_delba(&g_anos_ibss0,
                                                                f_session->m_session_key.m_peer_mac,
                                                                f_session->m_session_key.m_tid,
                                                                1, // 1表示由Initiator发起
                                                                f_reason_code);
        if (delba_pktd == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Failed to build DELBA Request packet.\n\r");
            return ANOS_ERROR;
        }

        //  将DELBA帧加入发送队列
        anos_pktd_process_trace(delba_pktd, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);
        if (ANOS_EOK != ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, delba_pktd))
        {
            LOCAL_PRINTF("ERR: delba_pktd to wait process list failed!\n\r");
            // ANOS_Pktd_Free_ItMask(delba_pktd);
            return ANOS_ERROR; // 事务失败结束
        }

        //   从本地会话列表中移除并释放会话资源
        //   DELBA发送后会话立即终止。

        tx_session_cleanup(f_session);

        return ANOS_EOK;
    }

    /**
     * @brief 将一个位图数组向左高效地滑动指定的位数。
     * @param bitmap              指向要操作的位图数组的指针。
     * @param amount              要向左滑动的总位数。
     * @param bitmap_size_bytes   位图数组的总大小（以字节为单位）。
     * @note  这是一个in-place操作，会直接修改传入的bitmap。
     *        滑动后，数组末尾空出的位将被清零。
     */
    static void _slide_bitmap(uint8_t *bitmap, uint16_t amount, const uint16_t bitmap_size_bytes)
    {
        // 1. 处理边界情况

        // 如果滑动位数为0，则无需任何操作。
        if (amount == 0)
        {
            return;
        }

        // 如果滑动位数大于或等于位图的总位数，则整个位图都被移出，
        // 结果就是一个全零的位图。
        if (amount >= (bitmap_size_bytes * 8))
        {
            memset(bitmap, 0, bitmap_size_bytes);
            return;
        }

        // 2. 分解滑动量

        // a. 计算需要移动的完整字节数。
        const uint16_t byte_shift = amount / 8;
        // b. 计算在字节内还需移动的位数。
        const uint8_t bit_shift_in_byte = amount % 8;

        // 3. 执行滑动操作

        // a. 如果有整字节的移动，使用 memmove 高效完成。
        //    memmove 可以安全地处理源和目标内存区域重叠的情况。
        if (byte_shift > 0)
        {
            memmove(bitmap,                          // 目标地址 (数组开头)
                    bitmap + byte_shift,             // 源地址 (从偏移处开始)
                    bitmap_size_bytes - byte_shift); // 要移动的字节数
        }

        // b. 如果还有字节内的位移，则进行处理。
        if (bit_shift_in_byte > 0)
        {
            // 遍历大部分字节，每个新字节的值由当前字节和下一个字节的位组合而成。
            // 注意循环的边界，防止访问数组越界。
            for (int i = 0; i < bitmap_size_bytes - byte_shift - 1; ++i)
            {
                // 当前字节向左移动，并从右边补上【下一个】字节的高位。
                bitmap[i] = (bitmap[i] >> bit_shift_in_byte) | (bitmap[i + 1] << (8 - bit_shift_in_byte));
            }

            // 单独处理最后一个有效的字节，它的右边没有可以补位的字节了。
            if (bitmap_size_bytes - byte_shift > 0)
            {
                bitmap[bitmap_size_bytes - byte_shift - 1] <<= bit_shift_in_byte;
            }
        }

        // 4. 清理末尾

        // 将滑动后在数组末尾留下的“旧数据”空间清零。
        if (byte_shift > 0)
        {
            memset(bitmap + (bitmap_size_bytes - byte_shift), 0, byte_shift);
        }
    }

    /**
     * @brief 根据传入的SN更新接收端BA会话的位图，并判断数据包是否为新的。
     * @param session 指向当前TID对应的接收端BA会话 (ba_rx_session_t)
     * @param sn      新到达数据包的12位序列号 (已经右移4位，不含分片号)
     * @return anos_bool_t
     *         - ANOS_TRUE:  该数据包是新的，并且已在位图中成功标记。上层应继续处理此包。
     *         - ANOS_FALSE: 该数据包是重复的或无效的。上层应立即丢弃此包。
     */
    static anos_bool_t update_rx_ba_bitmap(ba_rx_session_t *session, anos_pktd_t *f_pktd_ptr)
    {
        if (session == ANOS_NULL)
        {
            return ANOS_FALSE; // 无效会话
        }
        uint16_t sn = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl >> 4; // 提取12位序列号，去掉分片号
        // 计算SN相对于窗口起始的偏移量
        uint16_t offset = (sn - session->m_starting_sequence_number + MAX_SN) % MAX_SN;
        const uint16_t max_bitmap_capacity = session->m_buffer_size; // 位图的最大容量

        // 判断SN在窗口中的位置
        if (offset < max_bitmap_capacity)
        {
            // 情况1 & 2: SN在当前位图容量范围内

            uint16_t byte_index = offset / 8;
            uint8_t bit_index = offset % 8;

            // 检查位图中对应的位是否已为1
            if (session->m_receive_bitmap[byte_index] & (1U << bit_index))
            {
                // 情况1: 重复包，位已经是1了。
                LOCAL_PRINTF("DBG: Duplicate SN %d received.\n\r", sn);
                return ANOS_FALSE; // 告知上层丢弃
            }
            else
            {
                // 情况2: 新包，将该位置1。
                session->m_receive_bitmap[byte_index] |= (1U << bit_index);
                session->m_rx_time_us = anos_get_gtime_us();
                return ANOS_TRUE; // 告知上层继续处理
            }
        }
        else if (f_pktd_ptr->m_retrans_ctr.m_isRetrans == ANOS_TRUE)
        {
            // 情况4: 重传包且SN超出位图容量范围，直接丢弃
            LOCAL_PRINTF("DBG: Retransmitted SN %d beyond bitmap capacity. Discarding.\n\r", sn);
            return ANOS_FALSE; // 告知上层丢弃
        }
        else
        {
            // 情况3: SN超出当前位图容量范围，需要滑动窗口并丢弃旧的记录
            // 计算需要滑动的距离，让新SN刚好在位图的末尾
            uint16_t slide_amount = offset - (max_bitmap_capacity - 1);

            // 如果滑动远大于位图容量，则认为收到一个旧包，直接丢弃
            if (slide_amount >= max_bitmap_capacity)
            {
                LOCAL_PRINTF("CWR: Invalid slide_amount (%u) calculated! Exceeds capacity (%u). Flushing buffer.\n\r",
                             slide_amount, max_bitmap_capacity);

                return ANOS_FALSE; // 告知上层丢弃
            }

            // 在滑动窗口前，先处理并释放旧缓冲区中的残留数据包
            for (uint16_t i = 0; i < slide_amount; ++i)
            {
                if (session->m_reorder_buffer[i] != ANOS_NULL)
                {
                    // LOCAL_PRINTF("BA_RX: Freeing old packet SN %u due to window slide.\n\r",
                    //              (session->m_starting_sequence_number + i) % MAX_SN);
                    ANOS_Pktd_Free_ItMask(session->m_reorder_buffer[i]);
                    session->m_reorder_buffer[i] = ANOS_NULL;
                }
            }

            // 滑动缓冲区和位图
            memmove(&session->m_reorder_buffer[0], &session->m_reorder_buffer[slide_amount], (max_bitmap_capacity - slide_amount) * sizeof(anos_pktd_t *));
            memset(&session->m_reorder_buffer[max_bitmap_capacity - slide_amount], 0, slide_amount * sizeof(anos_pktd_t *));
            _slide_bitmap(session->m_receive_bitmap, slide_amount, BA_MAX_BITMAP_SIZE);

            // 更新窗口起始序列号
            session->m_starting_sequence_number = (session->m_starting_sequence_number + slide_amount) % MAX_SN;

            // 在新位图的末尾位置标记新SN
            uint16_t new_offset = max_bitmap_capacity - 1;
            uint16_t new_byte_index = new_offset / 8;
            uint8_t new_bit_index = new_offset % 8;
            session->m_receive_bitmap[new_byte_index] |= (1U << new_bit_index);

            session->m_rx_time_us = anos_get_gtime_us();

            // LOCAL_PRINTF("BA_RX: SN %d beyond bitmap capacity. Window slid by %d, new starting_sequence_number is %d.\n\r",
            //              sn, slide_amount, session->m_starting_sequence_number);

            return ANOS_TRUE; // 告知上层继续处理
        }
    }

    /**
     * @brief 接收端(Responder)处理接收到的ADDBA Request帧
     * @param f_pktd_ptr 包含ADDBA Request帧的数据包
     * @note  解析ADDBA请求，决定是否接受该会话（检查资源等）。
     *        如果接受，则创建并初始化一个本地的 ba_rx_session_t，构建并发送一个ADDBA Response帧（成功）。
     *        如果失败，也会构建并发送一个ADDBA Response帧（失败）。
     */
    static anos_err_t ANOS_CAT_Responder_Recv_ADDBA_Req(anos_pktd_t *f_pktd_ptr)
    {
        ieee80211_mac_hdr_t *mac_hdr = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
        ieee80211_addba_req_frmbody_t *req_body = (ieee80211_addba_req_frmbody_t *)f_pktd_ptr->m_payload_start_ptr;

        uint8_t *peer_mac = mac_hdr->m_addr_2; // 请求的发起方
        uint8_t tid = req_body->m_parameter.m_TID;
        ieee80211_status_code_t status_code = e_ieee80211_status_unspecified_failure;

        // 检查是否已存在一个相同的会话
        ba_rx_session_t *existing_session = find_rx_session_itmask(peer_mac, tid);

        if (existing_session != ANOS_NULL)
        {
            // 如果存在则查看对话令牌是否匹配，若匹配则是同一次协商的重传请求，若不匹配则是新的协商请求
            if (existing_session->m_dialog_token == req_body->m_dialog_token)
            {

                LOCAL_PRINTF("WAR: retrans ADDBA Request for peer MAC [" MAC_ADDR_FMT "] TID %d received.updating bitmap and starting_sequence\n\r", MAC_ADDR_ARG(peer_mac), tid);
                status_code = e_ieee80211_status_success;
                memset(existing_session->m_receive_bitmap, 0, BA_MAX_BITMAP_SIZE);
                existing_session->m_starting_sequence_number = req_body->m_start_SN >> 4;
                existing_session->m_rx_time_us = anos_get_gtime_us();
            }
            else
            {
                // 不匹配则是新的协商请求，先拆除旧的会话
                LOCAL_PRINTF("WAR: Existing session for peer MAC [" MAC_ADDR_FMT "] TID %d found. Replacing it.\n\r", MAC_ADDR_ARG(peer_mac), tid);
                _critical_sec_start(del1);
                anos_hash_table_del(g_rxSession_hash_table_ptr, &existing_session->m_session_key);
                _critical_sec_end(del1);
                anos_free(existing_session);

                existing_session = ANOS_NULL; // 清空指针，准备创建新的会话
            }
        }

        if (existing_session == ANOS_NULL)
        {
            // 决定是否接受请求 & 创建本地会话
            //  主要的拒绝理由是资源不足（无法分配会话内存）。
            existing_session = rx_session_malloc(peer_mac, tid);

            if (existing_session == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Failed to allocate memory for new RX session. Refusing ADDBA request.\n\r");
                status_code = e_ieee80211_status_request_refused;
            }
            else
            {
                status_code = e_ieee80211_status_success;
                existing_session->m_dialog_token = req_body->m_dialog_token;
                existing_session->m_starting_sequence_number = req_body->m_start_SN >> 4; // 请求中的SN是16位格式，这里仅存序列号
                existing_session->m_buffer_size = req_body->m_parameter.m_buffer_size;
                existing_session->m_timeout_val = req_body->m_timeout_val;
                existing_session->m_rx_time_us = anos_get_gtime_us();
                existing_session->m_reorder_buffer = (anos_pktd_t **)anos_calloc(req_body->m_parameter.m_buffer_size, sizeof(anos_pktd_t *));
            }
        }

        //  无论接受还是拒绝，都必须回复一个Response。
        //  必须回显请求中相同的Dialog Token。
        anos_pktd_t *resp_pktd = hybrid_access_bss_build_addba_resp(&g_anos_ibss0,
                                                                    peer_mac, // 响应的目标是请求的发起方
                                                                    req_body->m_dialog_token,
                                                                    status_code,
                                                                    tid,
                                                                    req_body->m_parameter.m_buffer_size,
                                                                    req_body->m_timeout_val);

        if (resp_pktd == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Failed to build ADDBA Response packet.\n\r");
            if (existing_session != ANOS_NULL)
            {
                _critical_sec_start(del2);
                anos_hash_table_del(g_rxSession_hash_table_ptr, &existing_session->m_session_key);
                _critical_sec_end(del2);
                anos_free(existing_session);
            }
        }
        else
        {
            anos_pktd_process_trace(resp_pktd, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);
            if (ANOS_EOK != ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, resp_pktd))
            {
                LOCAL_PRINTF("ERR: resp_pktd to wait process list failed!\n\r");
                // ANOS_Pktd_Free_ItMask(resp_pktd);
                if (existing_session != ANOS_NULL)
                {
                    _critical_sec_start(del3);
                    anos_hash_table_del(g_rxSession_hash_table_ptr, &existing_session->m_session_key);
                    _critical_sec_end(del3);
                    anos_free(existing_session);
                }
                return ANOS_ERROR;
            }
            LOCAL_PRINTF("INF: Sent ADDBA Response with status %d for TID %d.\n\r", status_code, tid);
        }

        // 释放接收到的ADDBA Request帧
        ANOS_Pktd_Free_ItMask(f_pktd_ptr);

        return ANOS_EOK;
    }

    /**
     * @brief 处理接收到的BAR (Block Ack Request)帧
     * @param f_pktd_ptr 包含BAR帧的数据包
     * @note 收到BAR后，接收方需要根据自己的接收位图生成一个BA帧并发送回去。
     */
    static anos_err_t ANOS_CAT_Responder_Recv_BAR(anos_pktd_t *f_pktd_ptr)
    {
        // 解析BAR帧
        ieee80211_BAR_frm_t *bar_frame = (ieee80211_BAR_frm_t *)f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
        uint8_t tid = bar_frame->m_BAR_ctrl.m_TID_or_TID_num;
        uint16_t bar_starting_sequence_number = bar_frame->m_start_SN >> 4;
        // 查找对应的接收端BA会话
        ba_rx_session_t *rx_session = find_rx_session_itmask(bar_frame->m_addr_ta, tid);

        if (rx_session == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Received BAR for non-existent BA session.\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        // 更新会话的最后活跃时间戳
        rx_session->m_rx_time_us = anos_get_gtime_us();

        ieee80211_BAR_BA_ctrl_t ba_ctrl;
        ba_ctrl.m_ack_policy = 1; // 不需要ACK
        ba_ctrl.m_multi_TID = 0;
        ba_ctrl.m_bitmap = 0; // 不使用压缩位图
        ba_ctrl.m_TID_or_TID_num = tid;
        ba_ctrl.m_reserved = 0;

        // 构建BA帧
        //    rx_session->m_starting_sequence_number 和 rx_session->m_receive_bitmap 是接收会话中维护的状态
        anos_pktd_t *ba_pktd_ptr = hybrid_access_build_BA_frame(bar_frame->m_addr_ta, // BA的接收方是BAR的发送方
                                                                e_128_byte_ba,        // 非压缩BA
                                                                ba_ctrl,
                                                                rx_session->m_starting_sequence_number,
                                                                rx_session->m_receive_bitmap);

        // 将构建好的BA帧加入发送队列
        anos_pktd_process_trace(ba_pktd_ptr, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);
        if (ANOS_EOK != ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, ba_pktd_ptr))
        {
            LOCAL_PRINTF("ERR: ba_pktd_ptr to wait process list failed!\n\r");
            // ANOS_Pktd_Free_ItMask(ba_pktd_ptr);
            return ANOS_ERROR;
        }
        // 释放接收到的BAR帧
        ANOS_Pktd_Free_ItMask(f_pktd_ptr);
        // LOCAL_PRINTF("INF: Responded with BA frame for TID %d and peer MAC [ " MAC_ADDR_FMT " ].\n\r", tid, MAC_ADDR_ARG(bar_frame->m_addr_ta));
        return ANOS_EOK;
    }

    /**
     * @brief 接收端(Responder)处理接收到的DELBA帧
     * @param f_pktd_ptr 包含DELBA帧的数据包
     * @note  收到DELBA后，接收方需要查找对应的BA会话并将其拆除。
     */
    static anos_err_t ANOS_CAT_Responder_Recv_DELBA(anos_pktd_t *f_pktd_ptr)
    {
        ieee80211_delba_frmbody_t *delba_body = (ieee80211_delba_frmbody_t *)f_pktd_ptr->m_payload_start_ptr;
        uint8_t tid = delba_body->m_parameter.m_TID;
        uint8_t *peer_mac = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_2; // DELBA的发送方

        // 查找对应的接收端BA会话

        ba_rx_session_t *rx_session = find_rx_session_itmask(peer_mac, tid);
        if (rx_session != ANOS_NULL)
        {
            //  找到了会话，将其从管理列表中移除并释放内存
            LOCAL_PRINTF("INF: Received DELBA for TID %d. Tearing down RX session.\n\r", tid);
            rx_session_cleanup(rx_session);
        }
        else
        {
            LOCAL_PRINTF("CWR: Received DELBA for a non-existent RX session (TID %d).\n\r", tid);
        }

        // 释放接收到的DELBA帧数据包
        ANOS_Pktd_Free_ItMask(f_pktd_ptr);

        return ANOS_EOK;
    }

    /**
     * @brief BA会话参数交互处理函数
     * @param f_pktd_ptr anos_pktd_t* 待处理的数据包描述符
     * @return anos_err_t
     *         - ANOS_EOK: 处理成功
     *         - ANOS_ERROR: 其他错误
     * @note 本函数负责根据传入的数据包,根据会话状态更新序列号和发送BAR请求。
     */
    static anos_err_t ANOS_CAT_BA_Handle_Tx_Packet(anos_pktd_t *f_pktd_ptr)
    {

        // uint8_t tid = (f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_qosCtrl & 0x000F);
        uint8_t tid = 0; // TODO: 现在默认tid为0，后续需要根据不同优先级建立不同tid的BA会话
        uint8_t *peer_mac = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1;

        // 根据 对端MAC地址 和 TID 查找是否已存在会话
        ba_tx_session_t *foundSession_ptr = find_tx_session_itmask(peer_mac, tid);

        if (foundSession_ptr && (foundSession_ptr->m_state == STATE_ACTIVE || foundSession_ptr->m_state == STATE_INACTIVE))
        {
            foundSession_ptr->m_state = STATE_ACTIVE;
            foundSession_ptr->m_tx_time_us = anos_get_gtime_us(); // 更新最后发送时间戳
            // 计算自上次发送 BAR 以来发送的数据包数量
            uint16_t pkts_since_last_bar = (MAX_SN + foundSession_ptr->m_sequence_number_pool - foundSession_ptr->m_last_bar_sn) % MAX_SN;
            uint16_t pktd_wait_ack_count = (MAX_SN + foundSession_ptr->m_sequence_number_pool - foundSession_ptr->m_starting_sequence_number) % MAX_SN;
            // 等待ack包数量超过阈值，发送BAR
            if (foundSession_ptr->m_state == STATE_ACTIVE && (pktd_wait_ack_count >= foundSession_ptr->m_negotiated_buffer_size / 2))
            {
                // 如果自上次发送 BAR 以来已经发送了至少 BAR_TRIGGER_INTERVAL_PKTS 个包，或者这是第一次发送 BAR，则发送 BAR
                if (pkts_since_last_bar >= BAR_TRIGGER_INTERVAL_PKTS || pkts_since_last_bar == 0)
                {
                    // LOCAL_PRINTF("CWR: BA session for TID %d buffer will full（%d/%d）. Sending BAR.\n\r", foundSession_ptr->m_session_key.m_tid, pktd_wait_ack_count, BA_BUFFER_SIZE);
                    ANOS_CAT_Initiator_Send_BAR(foundSession_ptr);

                    // 更新上次发送 BAR 的序列号
                    foundSession_ptr->m_last_bar_sn = foundSession_ptr->m_sequence_number_pool;
                }
            }
        }
        else
        {
            LOCAL_PRINTF("WAR: No active BA session for peer MAC [ " MAC_ADDR_FMT " ] TID %d.\n\r", MAC_ADDR_ARG(peer_mac), tid);
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }

        if (ANOS_EOK != pktgen_mac_80211_set_seq_ctrl(f_pktd_ptr, foundSession_ptr->m_sequence_number_pool << 4))
        {
            LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_ERROR;
        }
        foundSession_ptr->m_sequence_number_pool = (foundSession_ptr->m_sequence_number_pool + 1) % MAX_SN; // 更新会话的序列号
        return ANOS_EOK;
    }
    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief ANOS_CAT_LMAC_Init
     * @note Low MAC 初始化
     */
    anos_err_t ANOS_CAT_LMAC_Init()
    {
        g_txSession_hash_table_ptr = anos_hash_table_create(BA_SESSION_HASH_TABLE_SIZE,
                                                            anos_hash_ex_modular_u16,
                                                            anos_hash_ex_session_cmp,
                                                            ANOS_NULL,
                                                            ANOS_NULL);
        if (g_txSession_hash_table_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Create g_txSession_hash_table_ptr failed in ANOS_CAT_LMAC_Init!\n\r");
            return ANOS_ERROR;
        }
        g_rxSession_hash_table_ptr = anos_hash_table_create(BA_SESSION_HASH_TABLE_SIZE,
                                                            anos_hash_ex_modular_u16,
                                                            anos_hash_ex_session_cmp,
                                                            ANOS_NULL,
                                                            ANOS_NULL);
        if (g_rxSession_hash_table_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Create g_rxSession_hash_table_ptr failed in ANOS_CAT_LMAC_Init!\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief ANOS_CAT_Tx_Wait_ACK_Add
     * @param f_enqElem_ptr anos_pktd_t * 待加入节点指针
     * @note 将数据包描述符加入等待ACK的哈希表中
     */
    anos_err_t ANOS_CAT_Tx_Wait_ACK_Add(anos_pktd_t *f_enqElem_ptr) //(Out It) ItMask
    {
        anos_err_t r;
        anos_pktd_t *tempPktd_ptr;
        _critical_sec_start();
        if (f_enqElem_ptr == ANOS_NULL)
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: f_enqElem_ptr is NULL in ANOS_CAT_Tx_Wait_ACK_Add!\n\r");
            return ANOS_ERROR;
        }
        if ((f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK) &&
            (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_DONE_QUEUE_MASK))
        {

            _critical_sec_end();
            LOCAL_PRINTF("ERR: f_enqElem_ptr is at wrong position in  ANOS_CAT_Tx_Wait_ACK_Add!\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_retrans_ctr.m_isRetrans == ANOS_TRUE)
        {
            _critical_sec_end();
            return ANOS_EOK;
        }

        ba_tx_session_t *tx_session_ptr = find_tx_session(f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_qosCtrl & 0x0f);
        if (tx_session_ptr == ANOS_NULL)
        {
            // LOCAL_PRINTF("CWR: No matching BA TX session found for ANOS_CAT_Tx_Wait_ACK_Add.\n\r");
            _critical_sec_end();
            ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
            return ANOS_EOK;
        }
        else
        {
            uint16_t pktd_wait_ack_count = (MAX_SN + tx_session_ptr->m_sequence_number_pool - tx_session_ptr->m_starting_sequence_number) % MAX_SN;
            // 序列号超过窗口大小，丢弃旧包，仅记录最近的 BA_BUFFER_SIZE 个包
            if (pktd_wait_ack_count >= tx_session_ptr->m_negotiated_buffer_size)
            {
                uint16_t sn_to_remove = tx_session_ptr->m_starting_sequence_number << 4;
                anos_pktd_t *free_node = anos_hash_table_find(tx_session_ptr->cat_wait_ack_hash_table_t, &sn_to_remove);
                if (free_node != ANOS_NULL)
                {
                    anos_hash_table_del(tx_session_ptr->cat_wait_ack_hash_table_t, &sn_to_remove);
                    ANOS_Pktd_Free_ItMask(free_node);
                }
                tx_session_ptr->m_starting_sequence_number = (tx_session_ptr->m_starting_sequence_number + 1) % MAX_SN; // 起始序号前移
                // LOCAL_PRINTF("CWR: Session for peer MAC [ " MAC_ADDR_FMT " ] TID %d sequence number wrapped. Resetting starting sequence number to %d.\n\r", MAC_ADDR_ARG(peer_mac), tid, foundSession_ptr->m_starting_sequence_number);
            }

            tempPktd_ptr = anos_hash_table_find(tx_session_ptr->cat_wait_ack_hash_table_t, &(f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl));
            if (ANOS_NULL != tempPktd_ptr)
            {
                r = anos_hash_table_del(tx_session_ptr->cat_wait_ack_hash_table_t, &(f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl));
                if (r != ANOS_EOK)
                {
                    _critical_sec_end();
                    LOCAL_PRINTF("ERR: del pkt to Tx Wait ACK Hash Table failed in ANOS_CAT_Tx_Wait_ACK_Add!\n\r");
                    return ANOS_ERROR;
                }
                ANOS_Pktd_Free_ItMask(tempPktd_ptr);
            }
            r = anos_hash_table_add(tx_session_ptr->cat_wait_ack_hash_table_t, &(f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl), f_enqElem_ptr);
            if (r != ANOS_EOK)
            {
                _critical_sec_end();
                LOCAL_PRINTF("ERR: Add pkt to Tx Wait ACK Hash Table failed in ANOS_CAT_Tx_Wait_ACK_Add!\n\r");
                return ANOS_ERROR;
            }
        }
        _critical_sec_end();
        return ANOS_EOK;
    }

    /**
     * @brief 从重排序缓冲区头部开始，按序向上层交付连续的数据包。
     * @param session 指向当前TID对应的接收端BA会话
     * @param f_pass_up_list_ptr 指向用于存放待交付包的链表
     * @note 本函数会检查重排序缓冲区，从头部开始找到连续的数据包，
     */
    void ANOS_CAT_BA_Reorder_And_Pass_Up(ba_rx_session_t *session, anos_list_t *f_pass_up_list_ptr)
    {
        if (session == ANOS_NULL)
        {
            return;
        }

        uint16_t max_bitmap_capacity = session->m_buffer_size;
        uint16_t current_offset = 0;

        // 等待空洞：
        //  从缓冲区的头部开始检查，看是否有连续的包可以交付
        while (current_offset < max_bitmap_capacity && session->m_reorder_buffer[current_offset] != ANOS_NULL)
        {
            anos_pktd_t *pktd_to_pass = session->m_reorder_buffer[current_offset];

            // 向上层交付数据包
            _critical_sec_start(pass_up);
            anos_list_add_tail(f_pass_up_list_ptr, (anos_list_t *)pktd_to_pass);
            _critical_sec_end(pass_up);
            session->m_reorder_buffer[current_offset] = ANOS_NULL;
            current_offset++;
        }
        // // 检查是否需要递余所有数据包
        // anos_bool_t deliver_all = (session->m_rx_time_us == 0);
        // // 处理缓冲区中的数据包
        // while (current_offset < max_bitmap_capacity)
        // {
        //     if (session->m_reorder_buffer[current_offset] != ANOS_NULL)
        //     {
        //         anos_pktd_t *pktd_to_pass = session->m_reorder_buffer[current_offset];

        //         // 向上层交付数据包
        //         _critical_sec_start(pass_up);
        //         anos_list_add_tail(f_pass_up_list_ptr, (anos_list_t *)pktd_to_pass);
        //         _critical_sec_end(pass_up);
        //         session->m_reorder_buffer[current_offset] = ANOS_NULL;
        //         current_offset++;
        //     }
        //     else
        //     {
        //         // 如果不是递余所有模式，遇到空洞就停止
        //         if (!deliver_all)
        //         {
        //             break;
        //         }
        //         // 如果是递余所有模式，跳过空洞继续处理
        //         current_offset++;
        //     }
        // }

        // 如果至少交付了一个包 (current_offset > 0)，则需要滑动窗口
        if (current_offset > 0)
        {
            uint16_t slide_amount = current_offset;

            // 滑动缓冲区和位图
            memmove(&session->m_reorder_buffer[0], &session->m_reorder_buffer[slide_amount], (max_bitmap_capacity - slide_amount) * sizeof(anos_pktd_t *));
            memset(&session->m_reorder_buffer[max_bitmap_capacity - slide_amount], 0, slide_amount * sizeof(anos_pktd_t *));
            _slide_bitmap(session->m_receive_bitmap, slide_amount, BA_MAX_BITMAP_SIZE);

            // 更新窗口的起始序列号
            session->m_starting_sequence_number = (session->m_starting_sequence_number + slide_amount) % MAX_SN;
        }
    }

    /**
     * @brief 处理接收到的CAT数据帧 (BA机制下)
     * @param f_pktd_ptr 接收到的数据包
     * @param ret_rx_session_ptr 输出参数，返回找到的接收端BA会话指针
     * @return anos_bool_t
     *          - ANOS_TRUE:  该数据包是新的，需递交给上层处理。
     *          - ANOS_FALSE: 该数据包是重复的或无效的，已被丢弃。
     * @note 本函数负责找到对应的RX BA会话，并更新接收位图。它不直接回复ACK。
     */
    anos_bool_t ANOS_CAT_Responder_Recv_CATData(anos_pktd_t *f_pktd_ptr, ba_rx_session_t **ret_rx_session_ptr)
    {

        ieee80211_mac_hdr_t *mac_hdr = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
        uint8_t tid = mac_hdr->m_qosCtrl & 0x000F;
        uint16_t sn = mac_hdr->m_seqCtrl >> 4; // 序列号在高12位

        // 根据源地址(mac_hdr->m_addr_2)和TID查找接收端BA会话(ba_rx_session_t)
        ba_rx_session_t *rx_session = find_rx_session_itmask(mac_hdr->m_addr_2, tid);

        if (rx_session == ANOS_NULL)
        {

            LOCAL_PRINTF("CWR: Received QoS data for non-existent BA session.droping pktd directly sn = %d\n\r", sn);
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);

            return ANOS_FALSE;
        }
        *ret_rx_session_ptr = rx_session;

        // 更新位图，判断包是新的还是重复的
        static uint16_t ba_recv_count = 0;
        if (update_rx_ba_bitmap(rx_session, f_pktd_ptr) == ANOS_TRUE)
        {
            // 包是新的，将其存入重排序缓冲区
            uint16_t offset = (sn - rx_session->m_starting_sequence_number + MAX_SN) % MAX_SN;

            if (offset < rx_session->m_buffer_size)
            {
                rx_session->m_reorder_buffer[offset] = f_pktd_ptr;
            }
            else
            {
                // 这个情况理论上不应发生，因为 update_rx_ba_bitmap 已经滑动了窗口
                LOCAL_PRINTF("ERR: SN %u is out of buffer bounds after window slide!\n\r", sn);
                ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            }
            ba_recv_count++;
            // LOCAL_PRINTF("BA_RECV: Passing new SN %u up to LLC immediately.\n\r", sn);
        }
        else
        {
            // 包是重复的，直接丢弃
            ANOS_Pktd_Free_ItMask(f_pktd_ptr);
            return ANOS_FALSE;
        }

        if (ba_recv_count >= 5000)
        {
            LOCAL_PRINTF("INF: Total new BA packets received so far: %u\n\r", ba_recv_count);
            ba_recv_count = 0;
        }
        return ANOS_TRUE; // 需要递交给上层
    }

    /**
     * @brief BA会话的超时和重传处理
     * @note 1. 检查是否有BA会话超时。如果有，则发送BAR帧请求确认。
     *       2. 检查发送BAR帧是否超过重传上限，如果是，则发送DELBA拆除会话。
     */
    anos_err_t ANOS_CAT_BA_Timeout_Handle(void)
    {

        uint64_t time_now_us = anos_get_gtime_us();
        anos_hash_node_t *it_hash_node = ANOS_NULL;
        anos_hash_node_t *next_hash_node = ANOS_NULL;
        ba_tx_session_t *tx_session_ptr = ANOS_NULL;
        anos_hash_table_foreach_safe(g_txSession_hash_table_ptr, it_hash_node, next_hash_node)
        {
            uint64_t timeout_threshold_us = (uint64_t)INITIATOR_SESSION_TIMEOUT_TU * 1024;
            tx_session_ptr = (ba_tx_session_t *)it_hash_node->m_val_ptr;
            uint8_t *peer_mac = tx_session_ptr->m_session_key.m_peer_mac;

            _critical_sec_start(find1);
            void *node = anos_hash_table_find(g_anos_ibss0.m_ibssStaTable_ptr, peer_mac);
            _critical_sec_end(find1);
            if (ANOS_NULL == node)
            {
                // 对端不在IBSS中，删除会话
                LOCAL_PRINTF("CWR: Peer MAC [ " MAC_ADDR_FMT " ] not in IBSS. Tearing down TX session for TID %d.\n\r", MAC_ADDR_ARG(peer_mac), tx_session_ptr->m_session_key.m_tid);
                ANOS_CAT_Initiator_Send_DELBA(tx_session_ptr, e_ieee80211_reason_sta_leaving);
                continue;
            }
            // 会话超时，发送BAR，并标记状态
            if (tx_session_ptr->m_state == STATE_ACTIVE &&
                (time_now_us - tx_session_ptr->m_tx_time_us) > timeout_threshold_us)
            {
                // 发送BAR，并重新更新时间戳和状态
                tx_session_ptr->m_tx_time_us = time_now_us;
                tx_session_ptr->m_state = STATE_INACTIVE;
                LOCAL_PRINTF("CWR: BA session for TID %d timed out. Sending BAR.\n\r", tx_session_ptr->m_session_key.m_tid);
                ANOS_CAT_Initiator_Send_BAR(tx_session_ptr);
            }

            // 会话再次超时，则重新初始化会话，等待下次数据发送
            static uint8_t tx_i = 0;
            if (tx_session_ptr->m_state == STATE_INACTIVE &&
                (time_now_us - tx_session_ptr->m_tx_time_us) > timeout_threshold_us)
            {
                if (tx_i >= 50)
                {
                    LOCAL_PRINTF("CWR: Session for peer MAC [ " MAC_ADDR_FMT " ] TID %d timed out again. Resetting session. tx_i = %d.\n\r", MAC_ADDR_ARG(peer_mac), tx_session_ptr->m_session_key.m_tid, tx_i);
                    tx_i = 0;
                }
                tx_i++;
                anos_hash_node_t *it_hash_node = ANOS_NULL;
                anos_hash_node_t *next_hash_node = ANOS_NULL;
                anos_pktd_t *temp_pkt;

                _critical_sec_start(inactive_tx);
                anos_hash_table_foreach_safe(tx_session_ptr->cat_wait_ack_hash_table_t, it_hash_node, next_hash_node)
                {
                    temp_pkt = (anos_pktd_t *)(it_hash_node->m_val_ptr);
                    anos_hash_table_del(tx_session_ptr->cat_wait_ack_hash_table_t, it_hash_node->m_key_ptr);
                    ANOS_Pktd_Free_ItMask(temp_pkt);
                }
                tx_session_ptr->m_sequence_number_pool = 0;
                tx_session_ptr->m_starting_sequence_number = 0;
                tx_session_ptr->m_last_bar_sn = 0;
                tx_session_ptr->m_tx_time_us = 0; // 标记当前会话，等待激活
                _critical_sec_end(inactive_tx);
            }
        }

        ba_rx_session_t *rx_session_ptr = ANOS_NULL;
        anos_hash_table_foreach_safe(g_rxSession_hash_table_ptr, it_hash_node, next_hash_node)
        {
            rx_session_ptr = (ba_rx_session_t *)it_hash_node->m_val_ptr;
            uint8_t *peer_mac = rx_session_ptr->m_session_key.m_peer_mac;
            // _critical_sec_start(find1);
            // void *node = anos_hash_table_find(g_anos_ibss0.m_ibssStaTable_ptr, peer_mac);
            // _critical_sec_end(find1);
            // if (ANOS_NULL == node)
            // {
            //     // 对端不在IBSS中，删除会话
            //     LOCAL_PRINTF("CWR: Peer MAC [ " MAC_ADDR_FMT " ] not in IBSS. Tearing down RX session for TID %d.\n\r", MAC_ADDR_ARG(peer_mac), rx_session_ptr->m_session_key.m_tid);
            //     rx_session_cleanup(rx_session_ptr);
            //     continue;
            // }

            if (rx_session_ptr->m_timeout_val == 0)
            {
                continue;
            }
            // 由于第一次发送端会发送BAR帧，第二次超时才清理会话，所以这里设置为两倍超时时间
            uint64_t timeout_threshold_us = (uint64_t)rx_session_ptr->m_timeout_val * 1024 * 2;
            //  会话超时，则重新初始化会话，等待下次数据接收
            static uint8_t rx_i = 0;
            if (time_now_us - rx_session_ptr->m_rx_time_us > timeout_threshold_us)
            {
                if (rx_i >= 50)
                {
                    LOCAL_PRINTF("CWR: Session for peer MAC [ " MAC_ADDR_FMT " ] TID %d timed out due to inactivity. rx_i = %d.\n\r", MAC_ADDR_ARG(peer_mac), rx_session_ptr->m_session_key.m_tid, rx_i);
                    rx_i = 0;
                }
                rx_i++;

                _critical_sec_start(inactive_rx);
                rx_session_ptr->m_starting_sequence_number = 0;
                rx_session_ptr->m_rx_time_us = 0; // 标记当前会话，等待激活
                memset(rx_session_ptr->m_receive_bitmap, 0, BA_MAX_BITMAP_SIZE);
                // 释放缓冲区中的残留数据包
                for (uint16_t i = 0; i < rx_session_ptr->m_buffer_size; ++i)
                {
                    if (rx_session_ptr->m_reorder_buffer[i] != ANOS_NULL)
                    {
                        ANOS_Pktd_Free_ItMask(rx_session_ptr->m_reorder_buffer[i]);
                        rx_session_ptr->m_reorder_buffer[i] = ANOS_NULL;
                    }
                }
                _critical_sec_end(inactive_rx);
            }
        }
        return ANOS_EOK;
    }

    /**
     * @brief 发端 CAT LMAC 处理函数
     * @param f_enqElem_ptr anos_pktd_t*
     * @return ANOS_ERROR 处理出错
     *         ANOS_EOK   处理成功
     * @note 本函数作为发送帧的分发器，根据帧优先级将数据包加入不同的发送队列，
     *       支持CAT数据包的BA会话交互处理。
     */
    anos_err_t ANOS_CAT_LMAC_Trans(anos_pktd_t *f_enqElem_ptr)
    {
        uint32_t queue_used;
        uint8_t cat_queue_ind;
        anos_pktd_t *temp_node;
        anos_err_t r;

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the pkt is going to trans is NULL in ANOS_CAT_LMAC_Trans !\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_priority)

            if (f_enqElem_ptr->m_retrans_ctr.m_isRetrans)
            {
                f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.retry = 1;
            }

        // CAT数据包的非重传帧，才需要检查 BA 会话
        if (f_enqElem_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type == ANOS_CAT_DATA_FRAME_TYPE &&
            f_enqElem_ptr->m_retrans_ctr.m_isRetrans == ANOS_FALSE)
        {

            r = ANOS_CAT_BA_Handle_Tx_Packet(f_enqElem_ptr);
            if (r != ANOS_EOK)
            {
                return ANOS_ERROR;
            }
        }
        if (f_enqElem_ptr->m_priority < 0x08)
        {
            r = ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq((anos_tx_queue_prority_t)f_enqElem_ptr->m_priority, f_enqElem_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: packet enqueue CAT Tx wait Trans Queue failed in ANOS_CAT_LMAC_Trans!\n\r");
                return ANOS_ERROR;
            }
        }
        /*	用户队列
        .
        .
        .
        */

        return ANOS_EOK;
    }

    /**
     * @brief 收端 CAT LMAC 处理函数
     * @param f_pktd_ptr anos_pktd_t*
     *        有效参数:
     *        - \b 非空
     * @return ANOS_ERROR 处理出错
     *         ANOS_EOK   BA相关帧处理成功无需上交
     *         ANOS_TRUE  Qos数据帧，或不属于BA流程的、或未识别的帧，需要上交
     * @note 本函数作为接收帧的分发器，根据帧类型调用不同的处理逻辑，
     *       支持QoS数据帧、BAR帧、BA帧和ADDBA管理帧。
     */
    anos_err_t ANOS_CAT_LMAC_Recv_Proc(anos_pktd_t *f_pktd_ptr)
    {
        anos_err_t r;
        uint32_t queue_used;
        uint32_t i;
        anos_pktd_t *t_node;

        if (f_pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: This pkt is NULL!\n\r");
            return ANOS_ERROR;
        }

        if ((f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype == ANOS_CTRL_FRAME_MAIN_TYPE) || (f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype == ANOS_MANAGE_FRAME_MAIN_TYPE))
        {
            f_pktd_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        }
        else
        {
            if (((f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_qosCtrl) & ANOS_PKT_NEED_ACK_MASK) == 0)
            {
                f_pktd_ptr->m_retrans_ctr.m_needAck = ANOS_TRUE;
            }
            else
            {
                f_pktd_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
            }
        }

        ieee80211_mac_hdr_t *mac_hdr = f_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
        uint8_t main_type = mac_hdr->m_frmCtrl.u.frm_type_field.maintype;
        uint8_t sub_type = mac_hdr->m_frmCtrl.u.frm_type_field.subtype;
        switch (sub_type)
        {
        case ANOS_BLOCK_NOACK_MANAGE_FRAME_SUB_TYPE:
        {
            // ADDBA Request/Response, DELBA
            ieee80211_action_frmbody_t *action_body = (ieee80211_action_frmbody_t *)f_pktd_ptr->m_payload_start_ptr;
            if (action_body->m_category == ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK)
            {
                switch (action_body->m_action)
                {
                case ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_REQUEST:
                    LOCAL_PRINTF("INF: Received ADDBA Request frame.\n\r");
                    return ANOS_CAT_Responder_Recv_ADDBA_Req(f_pktd_ptr);
                case ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_RESPONSE:
                    LOCAL_PRINTF("INF: Received ADDBA Response frame.\n\r");
                    return ANOS_CAT_Initiator_Recv_AddbaResp(f_pktd_ptr);
                case ANOS_HA_MANAGE_FRAME_ACTION_DELBA:
                    LOCAL_PRINTF("INF: Received DELBA frame.\n\r");
                    return ANOS_CAT_Responder_Recv_DELBA(f_pktd_ptr);
                }
            }
            break;
        }
        // BAR 和 BA
        case ANOS_BLOCK_ACK_REQ_CTRL_FRAME_SUB_TYPE:
            // LOCAL_PRINTF("INF: Received BAR frame.\n\r");
            return ANOS_CAT_Responder_Recv_BAR(f_pktd_ptr);
        case ANOS_BLOCK_ACK_CTRL_FRAME_SUB_TYPE:
            return ANOS_CAT_Initiator_Recv_Uncompressed_BA(f_pktd_ptr);
        default:
            if (f_pktd_ptr->m_retrans_ctr.m_needAck)
            {
                return ANOS_TRUE;
            }
        }

        // 非BA相关的、无需重传的帧直接上交
        LOCAL_PRINTF("CWR: Unhandled frame type received. Main: %d, Sub: %d.\n\r", main_type, sub_type);
        return ANOS_TRUE; // 需要上交给上层
    }

    /**
     * @brief 对当前所有入网设备，预建立BA会话
     * @return anos_err_t
     *         - ANOS_EOK: 处理成功
     *         - ANOS_ERROR: 其他错误
     * @note 本函数负责根据传入的数据包，查找或创建对应的BA发送会话，
     *       并根据会话状态更新序列号和发送BAR请求。
     */
    anos_err_t ANOS_CAT_BA_Session_Pre_build(void)
    {
        anos_hash_node_t *it_hash_node = ANOS_NULL;
        anos_hash_node_t *next_hash_node = ANOS_NULL;
        ba_tx_session_t *tx_session_ptr = ANOS_NULL;
        _critical_sec_start();
        if (g_anos_ibss0.m_staRole.mu_ibssState.m_ibssStateAsMbr != e_ibssStateAsMbr_Sloted)
        // if (g_anos_ibss0.m_staRole.mu_ibssState.m_ibssStateAsMbr != e_ibssStateAsMbr_noSlot)
        {
            _critical_sec_end();
            // LOCAL_PRINTF("WAR: Current device is not in IBSS member state. Cannot pre-build BA sessions.\n\r");
            return ANOS_EOK;
        }
        anos_hash_table_foreach_safe(g_anos_ibss0.m_ibssStaTable_ptr, it_hash_node, next_hash_node)
        {
            uint8_t tid = 0; // TODO:现在默认tid为0，后续需要根据不同优先级建立不同tid的BA会话
            uint8_t *peer_mac = ((anos_stad_t *)it_hash_node->m_val_ptr)->m_macAddr;
            // uint8_t peer_mac[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xbb};
            // 根据 对端MAC地址 和 TID 查找是否已存在会话
            ba_tx_session_t *foundSession_ptr = find_tx_session_itmask(peer_mac, tid);

            // 判断会话是否存在，并进行相应处理
            if (ANOS_NULL == foundSession_ptr)
            {
                // 会话不存在，创建一个新的
                foundSession_ptr = tx_session_malloc(peer_mac, tid);
                if (ANOS_NULL == foundSession_ptr)
                {
                    _critical_sec_end();
                    LOCAL_PRINTF("ERR: BA session malloc failed for peer MAC [ " MAC_ADDR_FMT " ] TID %d.\n\r", MAC_ADDR_ARG(peer_mac), tid);
                    return ANOS_ERROR;
                }
            }

            if (ANOS_CAT_Initiator_Send_AddbaReq(&g_anos_ibss0, foundSession_ptr) == ANOS_ERROR)
            {
                _critical_sec_end();
                LOCAL_PRINTF("CWR: Session interaction for TID %d and peer MAC [ " MAC_ADDR_FMT " ] failed.\n\r", foundSession_ptr->m_session_key.m_tid, MAC_ADDR_ARG(foundSession_ptr->m_session_key.m_peer_mac));
                tx_session_cleanup(foundSession_ptr);
                return ANOS_ERROR;
            }
        }
        _critical_sec_end();
        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
