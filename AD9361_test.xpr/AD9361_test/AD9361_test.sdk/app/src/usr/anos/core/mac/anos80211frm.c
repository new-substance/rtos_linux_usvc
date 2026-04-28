/*---------------------------*\
            Include
\*---------------------------*/
#include "anos80211frm.h"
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
    extern uint8_t g_local_sta_state;
    uint8_t default_sup_rates_arr[8] = {(IEEE80211_IBSS_BASIC_RATE_SET_FLAG | IEEE80211_1_2_BPSK_RATE), IEEE80211_3_4_BPSK_RATE,
                                        (IEEE80211_IBSS_BASIC_RATE_SET_FLAG | IEEE80211_1_2_QPSK_RATE), IEEE80211_3_4_QPSK_RATE,
                                        (IEEE80211_IBSS_BASIC_RATE_SET_FLAG | IEEE80211_1_2_16QAM_RATE), IEEE80211_3_4_16QAM_RATE,
                                        IEEE80211_2_3_64QAM_RATE, IEEE80211_3_4_64QAM_RATE};

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/
    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief hybrid_access_bss_build_probe_req 根据帧结构构建 探测请求 帧 (被动),如果是主动探测dest_addr为广播地址 ssid 待确定
     * @param f_dest_addr mac地址 ap的mac地址
     * @param f_ssid 待加入网络的ssid(网络的名)
     * @param f_ssid_len ssid长度
     * @return anos_pktd_t r_pbuf_ptr 待发送pbuf_ptr指针
     * @note
     */
    anos_pktd_t *hybrid_access_bss_build_probe_req(const uint8_t *f_dest_addr,
                                                   const uint8_t *f_ssid,
                                                   const uint32_t f_ssid_len)
    {
        uint8_t flag;
        uint32_t frm_len_bytes;
        anos_err_t r;
        ieee80211_info_elem_hdr_t *pos_ptr;
        uint8_t zero_bssid[ANOS_HIGH_MAC_ADDR_MAXLEN];
        ieee80211_probe_req_frmbody_t *probe_req_ptr;
        anos_pktd_t *r_pbuf_ptr;

        // 计算IBSS探测请求帧体长度
        frm_len_bytes = sizeof(ieee80211_probe_req_frmbody_t) + sizeof(ieee80211_info_elem_hdr_t) + f_ssid_len;
        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_probe_req: no free space for allocating a pkt buf\n\r");
            return ANOS_NULL;
        }

        anos_mac_set_zero_addr(zero_bssid);
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_probeRequest, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, zero_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err");
            return ANOS_NULL;
        }

        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err");
            return ANOS_NULL;
        }
        /* Build IBSS probe request */

        probe_req_ptr = (ieee80211_probe_req_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);
        pos_ptr = (ieee80211_info_elem_hdr_t *)probe_req_ptr->variable;

        /* SSID Element */
        pos_ptr->elem_id = e_ieee80211_eid_ssid;
        pos_ptr->datalen = f_ssid_len;
        memcpy(pos_ptr->data, f_ssid, f_ssid_len);

        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_bss_build_probe_resp 根据帧结构构建 探测请求回复 帧
     * @param f_bss_ptr 当前网络的描述数据结构指针
     * @param f_dest_addr ap mac地址
     * @param f_tsf (uint64_t)时间戳(us)
     * @return anos_pktd_t r_pbuf_ptr 待发送pbuf_ptr指针
     * @note 未测试
     */
    anos_pktd_t *hybrid_access_bss_build_probe_resp(anos_ibss_t *f_bss_ptr,
                                                    uint8_t *f_dest_addr,
                                                    uint64_t f_tsf)
    {
        uint8_t flag;
        uint32_t frm_len_bytes;
        uint8_t *pos_ptr;
        anos_err_t r;
        ieee80211_probe_resp_frmbody_t *probe_resp_ptr;
        anos_pktd_t *r_pbuf_ptr;
        uint8_t *tmp_ptr;

        /* Build IBSS probe response */
        frm_len_bytes = /* probe response frame body */
            sizeof(ieee80211_probe_resp_frmbody_t) +
            /* SSID */
            // 管理帧中信息元素的通用头部格式,用于描述后续数据的类型和长度,其中的变长数组分配内存时需手动计算该变长数组的空间
            sizeof(ieee80211_info_elem_hdr_t) + sizeof(f_bss_ptr->m_ssid) +
            /* max Supported Rates */
            sizeof(ieee80211_info_elem_hdr_t) + sizeof(ieee80211_sup_rates_elem_t) +
            /* IBSS params */
            sizeof(ieee80211_info_elem_hdr_t) + sizeof(ieee80211_ibss_param_elem_t);
        // /* HT capabilities */
        // sizeof(ieee80211_info_elem_hdr_t) + sizeof(ieee80211_ht_cap_t) +
        // /* HT operation */
        // sizeof(ieee80211_info_elem_hdr_t) + sizeof(ieee80211_ht_oper_t);

        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (__anos_unlikely(r_pbuf_ptr == ANOS_NULL))
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_probe_resp: no free space for allocating a pkt buf\n\r");
            return ANOS_NULL;
        }
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_probeResponse, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err");
            return ANOS_NULL;
        }

        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err");
            return ANOS_NULL;
        }
        probe_resp_ptr = (ieee80211_probe_resp_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);
        probe_resp_ptr->beacon_interval = f_bss_ptr->m_ibssInfo.m_beaconIntervalInus;
        probe_resp_ptr->timestamp = f_tsf;
        if (f_bss_ptr->m_capabilities.m_isHTCapable == ANOS_TRUE)
        {
            probe_resp_ptr->capabilities = 0x0000;
        }
        else
        {
            probe_resp_ptr->capabilities = 0x0000;
        }

        // 定位起始内存位置
        pos_ptr = probe_resp_ptr->variable;

        /* SSID Element */
        // 第一个信息元素头部
        tmp_ptr = pos_ptr;
        // 信息元素的类型ID字段
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->elem_id = e_ieee80211_eid_ssid;
        // 信息元素的长度字段:namelength
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->datalen = (uint8_t)sizeof(f_bss_ptr->m_ssid);
        // 信息元素的数据字段:name
        memcpy(((ieee80211_info_elem_hdr_t *)tmp_ptr)->data, f_bss_ptr->m_ssid, sizeof(f_bss_ptr->m_ssid));

        // 更新pos_ptr的位置
        pos_ptr = ((ieee80211_info_elem_hdr_t *)tmp_ptr)->data + sizeof(f_bss_ptr->m_ssid);
        /* Supported Rates Element */
        // 第二个信息元素头部
        tmp_ptr = pos_ptr;
        // 信息元素的类型ID字段
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->elem_id = e_ieee80211_eid_supp_rates;
        // 信息元素的长度字段:支持速率帧长度
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->datalen = sizeof(ieee80211_sup_rates_elem_t);
        // 信息元素的变长数组字段:存速率帧内容
        memcpy(((ieee80211_info_elem_hdr_t *)tmp_ptr)->data, default_sup_rates_arr, sizeof(ieee80211_sup_rates_elem_t));

        // 更新pos_ptr的位置
        pos_ptr = ((ieee80211_info_elem_hdr_t *)tmp_ptr)->data + sizeof(ieee80211_sup_rates_elem_t);
        // 第三个信息元素头部
        tmp_ptr = pos_ptr;
        // 信息元素的类型ID字段
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->elem_id = e_ieee80211_eid_ibss_params;
        // 信息元素的长度字段:参数集元素
        ((ieee80211_info_elem_hdr_t *)tmp_ptr)->datalen = sizeof(ieee80211_ibss_param_elem_t);
        // 信息元素的变长数组字段:参数集元素帧内容
        memset(((ieee80211_info_elem_hdr_t *)tmp_ptr)->data, 0, sizeof(ieee80211_ibss_param_elem_t));

        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_bss_build_auth 根据帧结构构建 认证请求(现版本(开放认证)为1阶段) 帧
     * @param f_bss_ptr 当前网络的描述数据结构指针
     * @param f_transaction 认证阶段(1,2)
     * @param f_auth_alg 认证策略,与bss能力有关
     *        有效参数:
     *        - \b IEEE80211_AUTH_OPEN  (实现)
     *        - \b IEEE80211_AUTH_SHARED_KEY (实现)
     *        - \b IEEE80211_AUTH_FT
     *        - \b IEEE80211_AUTH_SAE
     *        - \b IEEE80211_AUTH_FILS_SK
     *        - \b IEEE80211_AUTH_FILS_SK_PFS
     *        - \b IEEE80211_AUTH_FILS_PK
     *        - \b IEEE80211_AUTH_LEAP
     * @param f_status_code 认证过程状态 (ieee_80211_status_code)
     *        - \b e_ieee80211_status_success // 成功
     *        - \b e_ieee80211_status_unspecified_failure  // 未指定失败
     *        - \b e_ieee80211_status_caps_unsupported // 不支持的能力
     *        - \b e_ieee80211_status_not_supported_auth_alg // 不支持的认证算法
     *        - \b e_ieee80211_status_unknown_auth_transaction // 未知认证事务
     *        - \b e_ieee80211_status_challenge_fail // 挑战失败
     *        - \b e_ieee80211_status_auth_timeout // 认证超时
     *        - \b e_ieee80211_status_ap_unable_to_handle_new_sta // AP无法处理新站点
     * @param f_dest_addr 目的地址(不区分ap\sta)
     * @return anos_pktd_t  r_pbuf_ptr 待发送pbuf_ptr指针
     * @note 未测试
     */
    anos_pktd_t *hybrid_access_bss_build_auth(anos_ibss_t *f_bss_ptr,
                                              uint16_t f_transaction,
                                              uint16_t f_auth_alg,
                                              ieee80211_status_code_t f_status_code,
                                              const uint8_t *f_dest_addr)
    {
        uint32_t frm_len_bytes;
        uint8_t flag;
        anos_err_t r;
        ieee80211_auth_frmbody_t *auth_ptr;
        anos_pktd_t *r_pbuf_ptr;
        uint32_t key_len;

        if (f_auth_alg == IEEE80211_AUTH_SHARED_KEY)
        {
            key_len = f_bss_ptr->m_encryption.m_keyLen;
        }
        else
        {
            key_len = 0;
        }
        /* Build IBSS authentication */
        frm_len_bytes = sizeof(ieee80211_auth_frmbody_t) + key_len + IEEE80211_FCS_LEN;

        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (__anos_unlikely(r_pbuf_ptr == ANOS_NULL))
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_auth: no free space for allocating a pkt buf\n\r");
            return ANOS_NULL;
        }

        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr,
                                                e_ieee80211_frm_type_authentication,
                                                flag,
                                                ANOS_80211G_BPSK12_MCS,
                                                f_dest_addr,
                                                f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err");
            return ANOS_NULL;
        }

        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err");
            return ANOS_NULL;
        }
        auth_ptr = (ieee80211_auth_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);
        auth_ptr->auth_algthm = f_auth_alg;
        auth_ptr->auth_transaction_seq_num = f_transaction;
        auth_ptr->status_code = f_status_code;
        memcpy(auth_ptr->variable, f_bss_ptr->m_encryption.m_key, key_len);

        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_bss_build_deauth 根据帧结构构建 去认证请求(不分阶段) 帧
     * @param f_bss_ptr ibss指针
     * @param f_dest_addr 目的地址(不区分ap\sta)
     * @param f_reason_code 认证过程状态 (ieee_80211_status_code)
     *        - \b e_ieee80211_reason_unspecified // 未指定原因
     *        - \b e_ieee80211_reason_prev_auth_not_valid // 前次认证无效
     *        - \b e_ieee80211_reason_deauth_leaving // 去认证因离开
     * @return anos_pktd_t r_pbuf_ptr 待发送pbuf_ptr指针
     * @note 未测试
     */
    anos_pktd_t *hybrid_access_bss_build_deauth(anos_ibss_t *f_bss_ptr,
                                                const uint8_t *f_dest_addr,
                                                ieee80211_reason_code_t f_reason_code)
    {
        uint32_t frm_len_bytes;
        uint8_t flag;
        anos_err_t r;
        ieee80211_deauth_frmbody_t *deauth_ptr;
        anos_pktd_t *r_pbuf_ptr;

        frm_len_bytes = sizeof(ieee80211_deauth_frmbody_t);

        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (__anos_unlikely(r_pbuf_ptr == ANOS_NULL))
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_deauth: no free space for allocating a pkt buf\n\r");
            return ANOS_NULL;
        }

        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_deauthentication, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err");
            return ANOS_NULL;
        }

        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err");
            return ANOS_NULL;
        }
        deauth_ptr = (ieee80211_deauth_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);

        deauth_ptr->reason_code = f_reason_code;

        return r_pbuf_ptr;
    }

    /*-------------------------------------------------------*\
                    Block ACK Related Frame
    \*-------------------------------------------------------*/

    /**
     * @brief hybrid_access_bss_build_addba_req 根据帧结构构建 ADDBA 请求帧
     * @param f_bss_ptr 当前BSS的上下文指针
     * @param f_dest_addr 目的设备的MAC地址
     * @param f_tid 要为此TID建立Block Ack会话 (0-7)
     * @param f_start_SN 起始序列号,表示从哪个序列号开始进行块确认
     * @return anos_pktd_t* 待发送的数据包指针
     */
    anos_pktd_t *hybrid_access_bss_build_addba_req(anos_ibss_t *f_bss_ptr,
                                                   const uint8_t *f_dest_addr,
                                                   const uint8_t f_tid,
                                                   const uint16_t f_start_SN,
                                                   const uint16_t f_buffer_size,
                                                   const uint16_t f_timeout_val,
                                                   const uint8_t dialog_token)
    {
        uint8_t flag;
        uint32_t frm_len_bytes;
        anos_err_t r;
        ieee80211_addba_req_frmbody_t *addba_req_ptr;
        anos_pktd_t *r_pbuf_ptr;

        // 检查TID是否有效
        if (f_tid > 15)
        {
            return ANOS_NULL;
        }

        // 计算IBSS探测请求帧体长度
        frm_len_bytes = sizeof(ieee80211_addba_req_frmbody_t);
        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_probe_req: no free space for allocating a pkt buf\n\r");
            return ANOS_NULL;
        }

        // 无需重传
        r_pbuf_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_retransNum = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransNumMax = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransTimeMax = 0;

        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_cat_action, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err");
            return ANOS_NULL;
        }

        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err");
            return ANOS_NULL;
        }
        /* Build IBSS addba request */

        addba_req_ptr = (ieee80211_addba_req_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);
        addba_req_ptr->m_category = ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK;
        addba_req_ptr->m_action = ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_REQUEST;
        addba_req_ptr->m_dialog_token = dialog_token;
        addba_req_ptr->m_parameter.m_AMSDU_support = 0;           // 不支持聚合帧
        addba_req_ptr->m_parameter.m_BA_policy = 1;               // 收到 BAR 后需要立即回复 BA
        addba_req_ptr->m_parameter.m_TID = f_tid;                 // f_TID
        addba_req_ptr->m_parameter.m_buffer_size = f_buffer_size; // 告知接收端需要准备缓存大小
        addba_req_ptr->m_timeout_val = f_timeout_val;             // 会话超时时间
        addba_req_ptr->m_start_SN = f_start_SN;                   // 起始序列号
        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_bss_build_addba_resp 根据帧结构构建 ADDBA 响应帧
     * @param f_bss_ptr       当前BSS的上下文指针
     * @param f_dest_addr     目的设备的MAC地址 (即ADDBA请求的源地址)
     * @param f_dialog_token  从收到的ADDBA请求帧中获取的对话令牌
     * @param f_status_code   响应的状态码 (0表示成功接受)
     * @param f_tid           正响应的TID
     * @return anos_pktd_t*   待发送的数据包指针
     */
    anos_pktd_t *hybrid_access_bss_build_addba_resp(anos_ibss_t *f_bss_ptr,
                                                    const uint8_t *f_dest_addr,
                                                    const uint8_t f_dialog_token,
                                                    const uint16_t f_status_code,
                                                    const uint8_t f_tid,
                                                    const uint16_t f_buffer_size,
                                                    const uint16_t f_timeout_val)
    {
        uint8_t flag;
        uint32_t frm_len_bytes;
        anos_err_t r;
        ieee80211_addba_resp_frmbody_t *addba_resp_ptr;
        anos_pktd_t *r_pbuf_ptr;

        // 计算ADDBA响应帧体长度
        frm_len_bytes = sizeof(ieee80211_addba_resp_frmbody_t);
        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_addba_resp: no free space\n\r");
            return ANOS_NULL;
        }

        // 无需重传
        r_pbuf_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_retransNum = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransNumMax = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransTimeMax = 0;

        // 设置MAC头
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_cat_action, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err\n\r");
            return ANOS_NULL;
        }

        // 设置PHY头
        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err\n\r");
            return ANOS_NULL;
        }

        /* --- 开始填充 ADDBA 响应帧体 --- */

        addba_resp_ptr = (ieee80211_addba_resp_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);

        addba_resp_ptr->m_category = ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK;  // 值为 3
        addba_resp_ptr->m_action = ANOS_HA_MANAGE_FRAME_ACTION_ADDRA_RESPONSE; // 值为 1

        // Dialog Token: 必须原样返回请求中的值
        addba_resp_ptr->m_dialog_token = f_dialog_token;

        // Status Code: 告知请求方结果
        addba_resp_ptr->m_status_code = f_status_code;

        // Block Ack Parameter Set: 设置响应方(即本机)的能力和协商结果
        addba_resp_ptr->m_parameter.m_AMSDU_support = 0;           // 本机不支持聚合帧
        addba_resp_ptr->m_parameter.m_BA_policy = 1;               // 同意立即回复BA
        addba_resp_ptr->m_parameter.m_TID = f_tid;                 // 确认是为这个TID建立
        addba_resp_ptr->m_parameter.m_buffer_size = f_buffer_size; // 告知对方，我(接收端)能缓存多少个MPDU

        addba_resp_ptr->m_timeout_val = f_timeout_val; // 会话超时时间

        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_bss_build_delba 根据帧结构构建 DELBA 帧，用于拆除一个Block Ack会话
     * @param f_bss_ptr       当前BSS的上下文指针
     * @param f_dest_addr     目的设备的MAC地址
     * @param f_tid           要拆除的BA会话关联的TID
     * @param f_is_initiator  指明本机是否是该BA会话的发起方(数据发送方)
     * @param f_reason_code   拆除会话的原因代码
     * @return anos_pktd_t*   待发送的数据包指针
     */
    anos_pktd_t *hybrid_access_bss_build_delba(anos_ibss_t *f_bss_ptr,
                                               const uint8_t *f_dest_addr,
                                               uint8_t f_tid,
                                               uint8_t f_is_initiator,
                                               uint16_t f_reason_code)
    {
        uint8_t flag;
        uint32_t frm_len_bytes;
        anos_err_t r;
        ieee80211_delba_frmbody_t *delba_ptr;
        anos_pktd_t *r_pbuf_ptr;
        uint16_t param_set = 0;

        // 检查TID是否有效
        if (f_tid > 15)
        {
            return ANOS_NULL;
        }

        // 计算DELBA帧体长度
        frm_len_bytes = sizeof(ieee80211_delba_frmbody_t);
        r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len_bytes);
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:hybrid_access_bss_build_delba: no free space\n\r");
            return ANOS_NULL;
        }

        // 无需重传
        r_pbuf_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_retransNum = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransNumMax = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransTimeMax = 0;

        // 设置MAC头
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_manage_pkt_hdr(r_pbuf_ptr, e_ieee80211_frm_type_cat_action, flag, ANOS_80211G_BPSK12_MCS, f_dest_addr, f_bss_ptr->m_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_mac_80211_set_manage_pkt_hdr err\n\r");
            return ANOS_NULL;
        }

        // 设置PHY头
        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err\n\r");
            return ANOS_NULL;
        }

        /* --- 开始填充 DELBA 帧体 --- */

        delba_ptr = (ieee80211_delba_frmbody_t *)(r_pbuf_ptr->m_payload_start_ptr);

        // Category 和 Action 字段
        delba_ptr->m_category = ANOS_HA_MANAGE_FRAME_CATEGORY_BLOCK_ACK; // 值为 3
        delba_ptr->m_action = ANOS_HA_MANAGE_FRAME_ACTION_DELBA;         // 值为 2

        delba_ptr->m_parameter.m_initiator = f_is_initiator; // 指明本机是否是发起方
        delba_ptr->m_parameter.m_TID = f_tid;                // 要拆除的TID

        // Reason Code: 拆除的原因
        delba_ptr->m_reason_code = f_reason_code;

        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_build_BAR_frame
     * @param f_ra_addr uint8_t* BAR 帧的包描述符
     * @param f_ack_policy uint8_t BA 确认策略
     * @param f_multi_TID uint8_t 是否是多 TID
     * @param f_bitmap uint8_t 是否需要压缩点阵图
     * @param f_TID_or_TID_num uint8_t TID 类型或数目
     * @param f_start_sn uint16_t 会话开始的数据包发送序号(包括分片号)
     * @return anos_pktd_t*   待发送的数据包指针
     * @note 该函数用于构建 BAR 帧
     */
    anos_pktd_t *hybrid_access_build_BAR_frame(uint8_t *f_ra_addr,
                                               ieee80211_BAR_BA_ctrl_t f_bar_ctrl,
                                               uint16_t f_start_sn)
    {
        ieee80211_BAR_frm_t *bar_frame_ptr;
        uint8_t frmCtrl_type;
        uint16_t duration;
        uint8_t flag;
        anos_err_t r;
        if (f_ra_addr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the recvive address is NULL in hybrid_access_build_BAR_frame !\n\r");
            return ANOS_NULL;
        }

        anos_pktd_t *r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_ctrl_bar, sizeof(ieee80211_BAR_frm_t));
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: alloc pktd failed in hybrid_access_build_BAR_frame !\n\r");
            return ANOS_NULL;
        }

        // 无需重传
        r_pbuf_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_retransNum = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransNumMax = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransTimeMax = 0;

        // bar_frame_ptr->m_frmCtrl.u.frm_type_field.maintype = ANOS_CAT_FARME_MAIN_TYPE;
        // bar_frame_ptr->m_frmCtrl.u.frm_type_field.subtype = ANOS_BLOCK_ACK_CTRL_FRAME_SUB_TYPE;
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        if (ANOS_EOK != pktgen_mac_80211_set_frm_ctrl(r_pbuf_ptr, e_ieee80211_frm_type_cat_bar, flag))
        {
            LOCAL_PRINTF("ERR: set mac frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(r_pbuf_ptr);
            return ANOS_NULL;
        }

        duration = pktgen_mac_80211_calculate_duration(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(r_pbuf_ptr);
            return ANOS_NULL;
        }

        if (ANOS_EOK != pktgen_mac_80211_set_dura_or_id(r_pbuf_ptr, duration))
        {
            LOCAL_PRINTF("ERR: set pkt frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(r_pbuf_ptr);
            return ANOS_NULL;
        }

        bar_frame_ptr = (ieee80211_BAR_frm_t *)(r_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
        memcpy(bar_frame_ptr->m_addr_ra, f_ra_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
        memcpy(bar_frame_ptr->m_addr_ta, g_anos_ha_macAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
        memcpy(&(bar_frame_ptr->m_BAR_ctrl), &f_bar_ctrl, sizeof(ieee80211_BAR_BA_ctrl_t));
        // bar_frame_ptr->m_BAR_ctrl.m_ack_policy = f_ack_policy & ANOS_HA_BLOCK_ACK_BAR_ACK_POLICY_MASK;
        // bar_frame_ptr->m_BAR_ctrl.m_multi_TID = f_multi_TID & ANOS_HA_BLOCK_ACK_BAR_MULTI_TID_MASK;
        // bar_frame_ptr->m_BAR_ctrl.m_reserved = ANOS_HA_BLOCK_ACK_BAR_RESERVED_MASK;
        // bar_frame_ptr->m_BAR_ctrl.m_TID_or_TID_num = f_TID_or_TID_num & ANOS_HA_BLOCK_ACK_BAR_TID_NUM_MASK;
        bar_frame_ptr->m_start_SN = f_start_sn;

        // 设置PHY头
        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err\n\r");
            return ANOS_NULL;
        }
        return r_pbuf_ptr;
    }

    /**
     * @brief hybrid_access_build_BA_frame 构建一个 Block Ack 控制帧
     * @param f_ra_addr       const uint8_t* 接收方(RA)的MAC地址
     * @param f_ba_ver        BA_version     要构建的BA帧版本 (压缩或非压缩)
     * @param f_ba_ctrl       ieee80211_BAR_BA_ctrl_t BA控制字段
     * @param f_start_sn      uint16_t       起始序列号（不包括分片号）
     * @param f_bitmap_ptr    const uint8_t* 指向要填充的bitmap数据的指针
     * @return anos_pktd_t*   待发送的数据包指针
     */
    anos_pktd_t *hybrid_access_build_BA_frame(const uint8_t *f_ra_addr,
                                              BA_version f_ba_ver,
                                              ieee80211_BAR_BA_ctrl_t f_ba_ctrl,
                                              uint16_t f_start_sn,
                                              const uint8_t *f_bitmap_ptr)
    {
        void *ba_frame_ptr;
        uint32_t frame_size;
        uint32_t bitmap_size;
        uint8_t frmCtrl_type;
        anos_err_t r;
        uint8_t flag;
        if (f_ra_addr == ANOS_NULL || f_bitmap_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: NULL address pointer in hybrid_access_build_BA_frame !\n\r");
            return ANOS_NULL;
        }

        // 根据BA版本确定帧和bitmap大小
        if (f_ba_ver == e_8_byte_ba)
        {
            frame_size = sizeof(ieee80211_COMPRESS_BA_frm_t);
            bitmap_size = IEEE80211_BA_FRAME_COMPRESS_BITMAP_SIZE;
        }
        else if (f_ba_ver == e_128_byte_ba)
        {
            frame_size = sizeof(ieee80211_UNCOMPRESSED_BA_frm_t);
            bitmap_size = IEEE80211_BA_FRAME_UNCOMPRESSED_BITMAP_SIZE;
        }
        else
        {
            LOCAL_PRINTF("ERR: Invalid BA version in hybrid_access_build_BA_frame !\n\r");
            return ANOS_NULL;
        }

        anos_pktd_t *r_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_ctrl_ba, frame_size);
        if (r_pbuf_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: alloc pktd failed in hybrid_access_build_BA_frame !\n\r");
            return ANOS_NULL;
        }

        // 无需重传
        r_pbuf_ptr->m_retrans_ctr.m_isRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needAck = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_needRetrans = ANOS_FALSE;
        r_pbuf_ptr->m_retrans_ctr.m_retransNum = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransNumMax = 0;
        r_pbuf_ptr->m_retrans_ctr.m_retransTimeMax = 0;

        // CAT帧(Type=11), 子类型 BA(Subtype=9)
        flag = IEEE80211_BUILD_FRAME_CTRL_SAFE(IEEE80211_DIR_STA_TO_AP, IEEE80211_MF_NOT_FRAGMENTED,
                                               IEEE80211_RETRY_FIRST_ATTEMPT, IEEE80211_PM_POWER_SAVE,
                                               IEEE80211_MD_NO_MORE_DATA, IEEE80211_PROT_UNENCRYPTED,
                                               IEEE80211_ORDER_NOT_REQUIRED);
        r = pktgen_mac_80211_set_frm_ctrl(r_pbuf_ptr, e_ieee80211_frm_type_cat_ba, flag);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame control failed!\n\r");
            ANOS_Pktd_Free_ItMask(r_pbuf_ptr);
            return ANOS_NULL;
        }

        //  持续时间字段: BA是序列的终点, Duration设置为0
        r = pktgen_mac_80211_set_dura_or_id(r_pbuf_ptr, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(r_pbuf_ptr);
            return ANOS_NULL;
        }

        // 获取指向帧头的指针
        ba_frame_ptr = (void *)(r_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);

        // --- 填充BA帧特定字段 ---
        if (f_ba_ver == e_8_byte_ba)
        {
            ieee80211_COMPRESS_BA_frm_t *frame = (ieee80211_COMPRESS_BA_frm_t *)ba_frame_ptr;

            //  地址字段
            memcpy(frame->m_addr_ra, f_ra_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
            memcpy(frame->m_addr_ta, g_anos_ha_macAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);

            //  BA控制字段
            memcpy(&(frame->m_BA_ctrl), &f_ba_ctrl, sizeof(ieee80211_BAR_BA_ctrl_t));

            // 起始序列号
            frame->m_start_SN = f_start_sn << 4; // 序列号左移4位, 分片号为0

            // 填充Bitmap
            memcpy(frame->m_bitmap_ptr, f_bitmap_ptr, bitmap_size);
        }
        else // E_BA_UNCOMPRESSED
        {
            ieee80211_UNCOMPRESSED_BA_frm_t *frame = (ieee80211_UNCOMPRESSED_BA_frm_t *)ba_frame_ptr;

            // 字段填充与压缩版完全相同, 仅结构体类型和bitmap长度不同
            memcpy(frame->m_addr_ra, f_ra_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
            memcpy(frame->m_addr_ta, g_anos_ha_macAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
            memcpy(&(frame->m_BA_ctrl), &f_ba_ctrl, sizeof(ieee80211_BAR_BA_ctrl_t));
            frame->m_start_SN = f_start_sn << 4;
            memcpy(frame->m_bitmap_ptr, f_bitmap_ptr, bitmap_size);
        }

        // 设置PHY头
        r = pktgen_phy_hdr_gen(r_pbuf_ptr, ANOS_80211G_BPSK12_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: pktgen_phy_hdr_gen err\n\r");
            return ANOS_NULL;
        }
        return r_pbuf_ptr;
    }

    /**
     * @brief 生成基于 802.11 数据帧的 CAT ACK帧
     * @param f_Ra_t 接收地址指针
     * @param f_sn 序列号
     * @return anos_pktd_t* 生成的ACK帧包描述符指针
     */
    anos_pktd_t *hybrid_access_bss_build_cat_dataack(uint8_t *f_Ra_t, uint16_t f_sn)
    {
        anos_err_t r;
        anos_pktd_t *ack_pkt;
        uint16_t duration;

        // t_bug 这里应该alloc物理包,因为非数据帧包头不一样
        ack_pkt = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac, CAT_LMAC_ACK_PKT_PAYLOAD_LENGTH);
        if (ack_pkt == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: allocate an e_pktd_alloc_80211mac type ack frame failed!\n\r");
            return ANOS_ERROR;
        }

        //* CAT f_cfg_data 不起作用 填0
        r = pktgen_phy_hdr_gen(ack_pkt, CAT_LMAC_ACK_PKT_MCS, 0, 0, 0, 0, 0, 0);

        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set ack frame  phy header filed failed!\n\r");
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_frm_ctrl(ack_pkt, CAT_LMAC_ACK_PKT_TYPE, 0x00);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set ack frame header frame control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        duration = pktgen_mac_80211_calculate_duration(ack_pkt, CAT_LMAC_ACK_PKT_MCS);
        if (duration == 0)
        {
            LOCAL_PRINTF("ERR: calculate duration failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_dura_or_id(ack_pkt, duration);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set ack frame header duration or ID filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_dest_addr(ack_pkt, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header destation address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }
        r = pktgen_mac_80211_set_src_addr(ack_pkt, g_anos_ha_macAddr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header source address filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_bssid(ack_pkt, f_Ra_t);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header BSSID(addr3) filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_seq_ctrl(ack_pkt, f_sn);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_addr_4(ack_pkt, "00000");
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header addr4 filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        //* Qos
        if (ack_pkt->m_retrans_ctr.m_needAck)
        {
            r = pktgen_mac_80211_set_qos(ack_pkt, 0x0000);
        }
        else
        {
            r = pktgen_mac_80211_set_qos(ack_pkt, 0x0010);
        }
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header Qos filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_ht(ack_pkt, ack_pkt->mu_macHdr_ptr.ieee80211MacHdr_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set mac frame header HT filed failed!\n\r");
            ANOS_Pktd_Free_ItMask(ack_pkt);
            return ANOS_ERROR;
        }

        return ack_pkt;
    }

    /**
     * @brief 生成基于 802.11 管理帧的 BEACON 帧或 CAT BEACON 帧
     * @param f_pkt_node_p BEACON 帧包描述符指针
     *        有效参数:
     *        - \b 非空
     * @param f_bssid BSSID 指针
     * 		  有效参数:
     *		  - \b 非空
     * @param f_time_stamp 发送时间戳(会在PL端更新为更精确的时间戳，此处准确度不高)
     * 		  有效参数:
     * 		  - \b 有效值一般不超过32位
     * @param f_MCS BEACON 帧调制方式
     * 		  有效参数:
     * 		  - \b 有效的 MCS 索引值,用于计算持续时间
     * @param f_level 本机在网络中的等级
     * 		   有效参数:
     * 		  - \b 0~255
     * @param f_cat_beacon 是否是 CAT BEACON
     *          有效参数：
     *        - \b ANOS_TRUE
     *        - \b ANOS_FASLE
     * @return ANOS_EOK 构建成功
     * 		   ANOS_ERROR 构建失败
     * @note
     */
    anos_err_t hybrid_access_bss_build_beacon(anos_pktd_t *f_pkt_node_p,
                                              const uint8_t *f_bssid,
                                              const uint64_t f_time_stamp,
                                              const uint8_t f_MCS,
                                              const uint8_t f_level,
                                              const anos_bool_t f_cat_beacon)
    {

        ieee80211_ehbeacon_frmbody_t *beacon_body_ptr;
        anos_err_t r;
        uint32_t level_tmp;

        if ((f_pkt_node_p) == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: The pkt is NULL!\n\r");
            return ANOS_ERROR;
        }
        if (f_cat_beacon)
        {
            r = pktgen_mac_80211_set_manage_pkt_hdr((f_pkt_node_p),
                                                    ANOS_HYBRID_ACCESS_CAT_BEACON_PKT_TYPE,
                                                    ANOS_HYBRID_ACCESS_BEACON_PKT_FLAG,
                                                    f_MCS,
                                                    g_anos_broadcast_macAddr,
                                                    f_bssid);
        }
        else
        {
            r = pktgen_mac_80211_set_manage_pkt_hdr((f_pkt_node_p),
                                                    ANOS_HYBRID_ACCESS_BEACON_PKT_TYPE,
                                                    ANOS_HYBRID_ACCESS_BEACON_PKT_FLAG,
                                                    f_MCS,
                                                    g_anos_broadcast_macAddr,
                                                    f_bssid);
        }
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set beacon frame MAC hdr failed!\n\r");
            return ANOS_ERROR;
        }

        r = pktgen_phy_hdr_gen((f_pkt_node_p), f_MCS, 6, ANOS_80211G_BPSK12_MCS, 0, 0, 0, 0); // ANOS_HYBRID_ACCESS_RAT_DEFAULT_CFG_DATA
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set beacon frame phy hdr failed!\n\r");
            return ANOS_ERROR;
        }

        level_tmp = f_level << 24;
        beacon_body_ptr = (ieee80211_ehbeacon_frmbody_t *)((uint8_t *)((f_pkt_node_p->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_4)));

        beacon_body_ptr->reserve = 0x1111111122222222;
        beacon_body_ptr->reserve_HT = 0x55555555;
        beacon_body_ptr->src_level = level_tmp; // ((uint32_t)f_level) & ANOS_HYBRID_ACCESS_BEACON_LEVEL_MASK;
        beacon_body_ptr->timestamp = f_time_stamp;
        beacon_body_ptr->tso_timestamp = 0x3333333344444444; // t_bug 保留
        // beacon_body_ptr->variable[0] = 0;

        return ANOS_EOK;
    }

    /**
     * @brief 生成基于 802.11 数据 帧
     * @param f_pkt_node_p BEACON 帧包描述符指针
     *        有效参数:
     *        - \b 非空
     * @param f_bssid BSSID 指针
     * 		  有效参数:
     *		  - \b 非空
     * @param f_MCS BEACON 帧调制方式
     * 		  有效参数:
     * 		  - \b 有效的 MCS 索引值,用于计算持续时间
     * @param f_dstAddr 目的MAC地址
     * @param f_isNeedAck 是否需要ACK
     * @return ANOS_EOK 构建成功
     * 		   ANOS_ERROR 构建失败
     * @note
     */
    anos_err_t hybrid_access_bss_build_data(anos_pktd_t *f_pkt_node_p,
                                            const uint8_t *f_bssid,
                                            const uint8_t f_MCS,
                                            const uint8_t *f_dstAddr,
                                            anos_bool_t f_isNeedAck,
                                            uint8_t f_rat_queue_idx)
    {

        // ieee80211_data_frm_t *data_body_ptr;
        anos_err_t r;

        if ((f_pkt_node_p) == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Data Pkt Invalid!\n\r");
            return ANOS_ERROR;
        }

        r = pktgen_mac_80211_set_data_pkt_hdr((f_pkt_node_p),
                                              (f_isNeedAck ? ANOS_HYBRID_ACCESS_DTAT_ACK_PKT_TYPE : ANOS_HYBRID_ACCESS_DTAT_NOACK_PKT_TYPE),
                                              ANOS_HYBRID_ACCESS_DTAT_NO_FLAG,
                                              f_MCS,
                                              f_dstAddr,
                                              f_bssid);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set data frame MAC hdr failed!\n\r");
            ANOS_Pktd_Free_ItMask(f_pkt_node_p);
            return ANOS_ERROR;
        }

        // if (f_isNeedAck == ANOS_TRUE)
        // {
        r = pktgen_phy_hdr_gen((f_pkt_node_p), f_MCS, f_rat_queue_idx, 0x0b, 0, 0, 0, 0); // ANOS_HYBRID_ACCESS_RAT_DEFAULT_CFG_DATA | (uint64_t)ANOS_BIT13
        // }
        // else
        // {
        //     r = pktgen_phy_hdr_gen((f_pkt_node_p), f_MCS, ANOS_HYBRID_ACCESS_RAT_DEFAULT_CFG_DATA);
        // }
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: set beacon frame phy hdr failed!\n\r");
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
