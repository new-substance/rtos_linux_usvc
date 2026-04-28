//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-27 19:56:51
 * File Name: ha_mac_twtimer.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-27
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
/*---------------------------*\
			Include
\*---------------------------*/
#include "ha_mac_twtimer.h"
#include "anoslist.h"
#include "ha_lmac_rx_reg.h"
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

	/**
	 * @brief xxx
	 * @note 未测试
	 */
	anos_twtim_t *g_ha_mac_TimerOut_ptr = ANOS_NULL;
	anos_twtim_t *g_ha_mac_linkcheckTimer_ptr = ANOS_NULL;
	anos_twtim_t *g_ha_mac_scanTimer_ptr = ANOS_NULL;
	anos_twtim_t *g_ha_mac_tx_beacon_ptr = ANOS_NULL;

	anos_twtim_t *test_g_ha_mac_tx_beacon_ptr = ANOS_NULL;
	/*-------------------------------------------------------*\
						 Static fun declaration
	\*-------------------------------------------------------*/
	/**
	 * @brief 如果连接长时间未完成则自动恢复搜索状态
	 *
	 * @param f_thisTimer_ptr
	 * @param f_usrPara_ptr
	 */
	static void ha_mac_TimerOut_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	/**
	 * @brief 链接状态检测计时器
	 *
	 * @param f_thisTimer_ptr
	 * @param f_usrPara_ptr
	 */
	static void ha_mac_linkcheckTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	/**
	 * @brief Beacon检测时期,创建IBSS或发送入网请求
	 *
	 * @param f_thisTimer_ptr
	 * @param f_usrPara_ptr
	 */
	static void ha_mac_ibss_work_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	/**
	 * @brief
	 *
	 * @param f_thisTimer_ptr
	 * @param f_usrPara_ptr
	 */
	static void ha_mac_tx_beacon_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	/*-------------------------------------------------------*\
						 Static function body
	\*-------------------------------------------------------*/
	static void ha_mac_TimerOut_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: ha_mac_TimerOut_callback!\n\r");
		anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;
		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ibss_ptr Invalid\n\r");
			return;
		}
		if (ibss_ptr->m_staRole.m_role != e_staRole_member)
			return;

		if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr == e_ibssStateAsMbr_connecting)
		{
			LOCAL_PRINTF("DBG: connected failed,resume to search!\n\r");
			ibss_ptr->m_staRole.m_role = e_staRole_member;
			ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_float;
			ibss_ptr->m_staRole.sta_level = 255;
			memcpy(ibss_ptr->m_bssid, fg_zeroMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			ANOS_HA_Rx_Beacon_Cfg_Data(ibss_ptr->m_bssid, ibss_ptr->m_staRole.sta_level);
			g_best_beacon_rank = -1;

			ibss_ptr->enable_beacon = ANOS_FALSE;
			HASCH_Beacon_Update_Disable();

			anos_twtim_start(g_ha_mac_scanTimer_ptr);

			LOCAL_PRINTF("DBG: Join timeout,BSSID %02x %02x %02x %02x %02x %02x \n\r",
						 ibss_ptr->m_bssid[0], ibss_ptr->m_bssid[1],
						 ibss_ptr->m_bssid[2], ibss_ptr->m_bssid[3],
						 ibss_ptr->m_bssid[4], ibss_ptr->m_bssid[5]);
			return;
		}
		else if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr == e_ibssStateAsMbr_noSlot)
		{
			LOCAL_PRINTF("DBG: joined successful,BSSID %02x %02x %02x %02x %02x %02x \n\r",
						 ibss_ptr->m_bssid[0], ibss_ptr->m_bssid[1],
						 ibss_ptr->m_bssid[2], ibss_ptr->m_bssid[3],
						 ibss_ptr->m_bssid[4], ibss_ptr->m_bssid[5]);
			return;
		}
		else
		{
			LOCAL_PRINTF("DBG: current state is %d \n\r", ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr);

			return;
		}

		return;
	}
	static void ha_mac_linkcheckTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: ha_mac_linkcheckTimer_callback!\n\r");
		anos_stad_t *curr_sta_ptr = ANOS_NULL;
		anos_stad_t *temp_sta_ptr = ANOS_NULL;
		anos_hash_node_t *curr_hash_node = ANOS_NULL;
		anos_hash_node_t *temp_hash_node = ANOS_NULL;
		uint64_t local_timestamp_us;
		uint64_t delte_time_us;
		anos_pktd_t *tx_pbuf_ptr;
		anos_netdevd_t *netdev_ptr;

		anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;
		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ibss_ptr Invalid\n\r");
			return;
		}

		local_timestamp_us = anos_get_stime_us();

		_critical_sec_start(forhash);
		// 遍历已连接队列,删除超时STA
		anos_hash_table_foreach_safe(ibss_ptr->m_ibssStaTable_ptr, curr_hash_node, temp_hash_node)
		{
			delte_time_us = local_timestamp_us - ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_lastActiveTick;
			if (delte_time_us >= 20000000) // 10s
			{
				ANOS_IBSS_Add_Sta_Info_Accessing(ibss_ptr, (anos_stad_t *)curr_hash_node->m_val_ptr);
				((anos_stad_t *)curr_hash_node->m_val_ptr)->m_accessState = e_ieee80211_accessState_detecting;

				// 构建去认证,告诉对方已被移除
				tx_pbuf_ptr = hybrid_access_bss_build_deauth(ibss_ptr,
															 ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr,
															 e_ieee80211_reason_deauth_leaving);
				netdev_ptr = g_hybrid_nic_ptr;
				if (netdev_ptr && netdev_ptr->m_doTx_ptr)
				{
					netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
					((anos_stad_t *)curr_hash_node->m_val_ptr)->ms_txStats.m_pkts++;
					((anos_stad_t *)curr_hash_node->m_val_ptr)->ms_txStats.m_bytes += tx_pbuf_ptr->m_payloadLen;
				}
				LOCAL_PRINTF("DBG: this accessed station lost link %02x %02x %02x %02x %02x %02x \n\r",
							 ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[0], ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[1],
							 ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[2], ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[3],
							 ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[4], ((anos_stad_t *)curr_hash_node->m_val_ptr)->m_macAddr[5]);
				ANOS_IBSS_Del_Sta_Info_Accessed(ibss_ptr, (anos_stad_t *)curr_hash_node->m_val_ptr);
			}
			if (gl_linked_sta_num == 0 && ibss_ptr->m_staRole.m_role != e_staRole_header)
			{
				ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsHdr_float;
				ibss_ptr->enable_beacon = ANOS_FALSE;
				HASCH_Beacon_Update_Disable();
				anos_twtim_stop(g_ha_mac_tx_beacon_ptr);
				anos_twtim_start(g_ha_mac_scanTimer_ptr);
			}
		}
		_critical_sec_end(forhash);

		// 遍历正在连接队列,删除超时STA
		_critical_sec_start(forlist);
		anos_stad_list_foreach_entry_safe(&(ibss_ptr->m_ibssStaList), curr_sta_ptr, temp_sta_ptr)
		{
			delte_time_us = local_timestamp_us - curr_sta_ptr->m_lastActiveTick;
			// printf("local_us is%lld...last_connect_us is %lld...this delte_time_us is %lld\n",local_timestamp_us,curr_sta_ptr->last_connected_us,delte_time_us);
			if (delte_time_us >= 20000000) // 10s
			{
				LOCAL_PRINTF("DBG: this accessing station lost link %02x %02x %02x %02x %02x %02x \n\r",
							 curr_sta_ptr->m_macAddr[0], curr_sta_ptr->m_macAddr[1],
							 curr_sta_ptr->m_macAddr[2], curr_sta_ptr->m_macAddr[3],
							 curr_sta_ptr->m_macAddr[4], curr_sta_ptr->m_macAddr[5]);
				ANOS_IBSS_Del_Sta_Info_Accessing(ibss_ptr, curr_sta_ptr);
				ANOS_STAD_Free(curr_sta_ptr);
			}
		}
		_critical_sec_end(forlist);
		return;
	}

	static void ha_mac_ibss_work_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: ha_mac_ibss_work_callback!\n\r");
		anos_err_t r = ANOS_EOK;
		anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		anos_pktd_t *curPkt_ptr = ANOS_NULL;
		anos_pktd_t *tmpPkt_ptr = ANOS_NULL;

		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ibss_ptr Invalid\n\r");
			return;
		}
		// 初始状态为Mbr
		switch (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr)
		{
		case e_ibssStateAsMbr_float:
			if (g_best_beacon_rank == -1)
			{
				ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;
				anos_twtim_stop(g_ha_mac_scanTimer_ptr);
				anos_twtim_start(g_ha_mac_TimerOut_ptr);

				r = ieee80211_ibss_create_ibss(ibss_ptr);
				if (r != ANOS_EOK)
				{
					LOCAL_PRINTF("ERR: ieee80211_ibss_create_ibss err\n\r");
				}
			}
			else
			{
				ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;
				anos_twtim_stop(g_ha_mac_scanTimer_ptr);
				anos_twtim_start(g_ha_mac_TimerOut_ptr);
				ibss_ptr->m_staRole.sta_level = g_best_beacon_rank + 1;
				memcpy(ibss_ptr->m_bssid, fg_dest_arr, ANOS_HIGH_MAC_ADDR_MAXLEN);
				ANOS_HA_Rx_Beacon_Cfg_Data(ibss_ptr->m_bssid, ibss_ptr->m_staRole.sta_level);
				ieee80211_ibss_start_link(ibss_ptr, fg_dest_arr);
			}
			break;

			// // 方案1
			// if (anos_list_is_empty(&g_beacon_list))
			// {
			//     anos_twtim_stop(g_ha_mac_scanTimer_ptr);
			//     r = ieee80211_ibss_create_ibss(ibss_ptr);
			//     if (r != ANOS_EOK)
			//     {
			//         LOCAL_PRINTF("ERR: ieee80211_ibss_create_ibss err\n\r");
			//     }
			// }
			// else
			// {
			//     // 查找等级最高的beacon
			//     anos_pktd_t *best_beacon = NULL;
			//     uint32_t best_rank = 255;
			//     anos_pkt_list_foreach_entry_safe(&g_beacon_list, curPkt_ptr, tmpPkt_ptr)
			//     {
			//         mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)curPkt_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
			//         int current_rank = mgmt_frm_ptr->frm_body.ehbeacon.src_level;
			//         if (best_beacon == NULL || current_rank < best_rank)
			//         {
			//             best_rank = current_rank;
			//             best_beacon = curPkt_ptr;
			//         }
			//     }
			//     if (best_beacon)
			//     {
			//         // 提取最佳 beacon 的 BSSID（MAC 头 addr3 字段）
			//         mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)best_beacon->mu_macHdr_ptr.ieee80211MacHdr_ptr;
			//         // 发送入网请求到目标 AP
			//         ieee80211_ibss_start_link(ibss_ptr, mgmt_frm_ptr->src_addr);
			//     }
			// }
			// break;

			// // scan timeout
			// if (handshaking_cnt > 10)
			// {
			//     anos_twtim_stop(g_ha_mac_scanTimer_ptr);
			//     r = ieee80211_ibss_create_ibss(ibss_ptr);
			//     if (r != ANOS_EOK)
			//     {
			//         LOCAL_PRINTF("ERR: ieee80211_ibss_create_ibss err\n\r");
			//     }
			//     handshaking_cnt = 0;
			// }
			// else // scanning
			// {
			//     r = ieee80211_ibss_active_join_ibss(ibss_ptr);
			//     if (r != ANOS_EOK)
			//     {
			//         LOCAL_PRINTF("ERR: ieee80211_ibss_active_join_ibss err\n\r");
			//     }
			//     LOCAL_PRINTF("DBG: ieee80211_ibss_work: scanning...\n\r");
			// }
			// break;

		case e_ibssStateAsMbr_connecting:
			break;
		case e_ibssStateAsMbr_noSlot:
			break;
		case e_ibssStateAsMbr_Sloted:
			break;
		default:
			break;
		}
		return;
	}
	static void ha_mac_tx_beacon_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		// LOCAL_PRINTF("DBG: ha_mac_tx_beacon_callback!\n\r");
		anos_err_t r = ANOS_EOK;
		anos_pktd_t *tx_pbuf_ptr;
		anos_netdevd_t *netdev_ptr;
		anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;
		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ibss_ptr Invalid\n\r");
			return;
		}
		uint32_t frm_len;
		uint64_t local_timestamp_us;
		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ha_mac_tx_beacon_callback err\n\r");
			return;
		}

		if (ibss_ptr->enable_beacon == ANOS_FALSE)
		{
			anos_twtim_stop(g_ha_mac_tx_beacon_ptr);
			return;
		}
		local_timestamp_us = anos_get_stime_us();

		frm_len = sizeof(ieee80211_ehbeacon_frmbody_t);
		tx_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac_manage, frm_len + 4);
		r = hybrid_access_bss_build_beacon(tx_pbuf_ptr,
										   ibss_ptr->m_bssid,
										   local_timestamp_us,
										   ANOS_80211G_BPSK12_MCS,
										   //										   ibss_ptr->m_staRole.sta_level,
										   6,
										   ANOS_FALSE);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: bulid beacon failed in tx_beacon !");
			ANOS_Pktd_Free_ItMask(tx_pbuf_ptr);
			return;
		}
		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
		}
		// LOCAL_PRINTF("DBG: tx_beacon is running !\n\r");
		return;
	}

	// static void test_ha_mac_tx_beacon_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF("DBG: ha_mac_tx_beacon_callback!\n\r");
	// 	anos_err_t r = ANOS_EOK;
	// 	anos_pktd_t *tx_pbuf_ptr;
	// 	anos_netdevd_t *netdev_ptr;
	// 	anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;
	// 	if (ibss_ptr == ANOS_NULL)
	// 	{
	// 		LOCAL_PRINTF("ERR: ibss_ptr Invalid\n\r");
	// 		return;
	// 	}
	// 	// 获取父服务
	// 	anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
	// 	fatherSvc_ptr = HA_Mac_Svc_Get_Usvcd();
	// 	if (fatherSvc_ptr == ANOS_NULL)
	// 	{
	// 		LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
	// 		return;
	// 	}
	// 	uint32_t frm_len;
	// 	uint64_t local_timestamp_us;
	// 	if (ibss_ptr == ANOS_NULL)
	// 	{
	// 		LOCAL_PRINTF("ERR: ha_mac_tx_beacon_callback err\n\r");
	// 		return;
	// 	}
	// 	local_timestamp_us = anos_get_stime_us();
	// 	// if (ibss_ptr->enable_beacon == ANOS_FALSE)
	// 	// {
	// 	//     anos_twtim_stop(g_ha_mac_tx_beacon_ptr);
	// 	//     return;
	// 	// }
	// 	frm_len = sizeof(ieee80211_ehbeacon_frmbody_t);
	// 	tx_pbuf_ptr = ANOS_Pktd_Alloc(e_pktd_alloc_80211mac_manage, frm_len);
	// 	r = hybrid_access_bss_build_beacon(tx_pbuf_ptr,
	// 									   ibss_ptr->m_bssid,
	// 									   local_timestamp_us,
	// 									   ANOS_80211G_BPSK12_MCS,
	// 									   ibss_ptr->m_staRole.sta_level,
	// 									   ANOS_FALSE);
	// 	if (r != ANOS_EOK)
	// 	{
	// 		LOCAL_PRINTF("ERR: bulid beacon failed in tx_beacon !");
	// 		ANOS_Pktd_Free(tx_pbuf_ptr);
	// 		return;
	// 	}
	// 	anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacRxList), tx_pbuf_ptr);

	// 	LOCAL_PRINTF("DBG: test_tx_beacon is running !\n\r");
	// 	return;
	// }

	// static void ha_mac_listTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	// {
	//     LOCAL_PRINTF("DBG: ha_macTimer_callback!\n\r");

	//     anos_err_t r = ANOS_EOK;
	//     // 获取父服务
	//     anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
	//     fatherSvc_ptr = HA_Mac_Svc_Get_Usvcd();
	//     if (fatherSvc_ptr == ANOS_NULL)
	//     {
	//         LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
	//         return;
	//     }
	//     if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hamac)
	//     {
	//         LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
	//         return;
	//     }

	//     anos_list_t *thisHaMacRxList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacRxList);
	//     anos_list_t *curPktNode_ptr = ANOS_NULL;
	//     anos_pktd_t *curPkt_ptr = ANOS_NULL;
	//     anos_pktd_t *tmpPkt_ptr = ANOS_NULL;
	//     anos_pktd_t *itPkt_ptr = ANOS_NULL;

	//     // 创建临时链表存储所有 beacon 帧
	//     anos_list_t beacon_list;
	//     anos_list_t *beacon_list_ptr;
	//     beacon_list_ptr = &beacon_list;
	//     anos_list_init(beacon_list_ptr);

	//     _critical_sec_start(pop);
	//     anos_pkt_list_foreach_entry_safe(thisHaMacRxList_ptr, curPkt_ptr, tmpPkt_ptr)
	//     {
	//         anos_pkt_list_del(thisHaMacRxList_ptr, curPkt_ptr);
	//         uint8_t cur_type = curPkt_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type;
	//         if (cur_type == e_ieee80211_frm_type_beacon)
	//         {
	//             // Beacon 帧:添加到临时链表,暂不释放
	//             anos_pkt_list_add_tail(&beacon_list, curPkt_ptr); // 添加到 beacon_list
	//         }
	//         else
	//         {
	//             // 非 beacon 帧:直接释放
	//             ANOS_Pktd_Free_ItMask(curPkt_ptr);
	//         }
	//     }
	//     _critical_sec_end(pop);

	//     // 处理收集到的 beacon 帧
	//     if (anos_list_is_empty(&beacon_list))
	//     {
	//         // 没有 beacon 帧:设置 sta 到 header 状态
	//         // sta->state = STA_STATE_HEADER;
	//     }
	//     else
	//     {
	//         // 有 beacon 帧:查找等级最高的
	//         anos_pktd_t *best_beacon = NULL;
	//         int best_rank = -1;

	//         anos_pktd_t *beacon, *tmp;
	//         anos_pkt_list_foreach_entry_safe(&beacon_list, beacon, tmp)
	//         {
	//             // 获取beacon等级
	//             int current_rank;

	//             // 更新最佳 beacon（等级最高）
	//             if (best_beacon == NULL || current_rank > best_rank)
	//             {
	//                 best_rank = current_rank;
	//                 best_beacon = beacon;
	//             }
	//         }

	//         if (best_beacon)
	//         {
	//             // 提取最佳 beacon 的 BSSID（MAC 头 addr3 字段）
	//             uint8_t *bssid = best_beacon->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_3;
	//             // 发送入网请求到目标 AP
	//             // itPkt_ptr =
	//             anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
	//         }
	//     }
	//     // 释放所有 beacon
	//     anos_pktd_t *beacon, *tmp;
	//     anos_pkt_list_foreach_entry_safe(&beacon_list, beacon, tmp)
	//     {
	//         anos_pkt_list_del(&beacon_list, beacon); // 从临时链表删除
	//         ANOS_Pktd_Free_ItMask(beacon);           // 释放内存
	//     }
	// }
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	anos_err_t HA_MAC_Timer_Init(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		uint8_t localMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = ANOS_DEVICE_802_11_MAC_ADDR2;
		g_ha_mac_TimerOut_ptr = anos_twtim_alloc();
		if (g_ha_mac_TimerOut_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(g_ha_mac_TimerOut_ptr,
							anos_time_twtim_set_abs_ms(20000),
							e_twtimCountMode_up,
							e_twtim_ctype_float,
							ANOS_NULL,
							ha_mac_TimerOut_callback,
							&g_anos_ibss0);
		r |= anos_twtim_add(g_ha_mac_TimerOut_ptr);
		r |= anos_twtim_it_enable(g_ha_mac_TimerOut_ptr);
		r |= anos_twtim_autoreload_enable(g_ha_mac_TimerOut_ptr);
		// r |= anos_twtim_start(g_ha_mac_TimerOut_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		g_ha_mac_linkcheckTimer_ptr = anos_twtim_alloc();
		if (g_ha_mac_linkcheckTimer_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(g_ha_mac_linkcheckTimer_ptr,
							anos_time_twtim_set_abs_ms(10000),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							ha_mac_linkcheckTimer_callback,
							&g_anos_ibss0);
		r |= anos_twtim_add(g_ha_mac_linkcheckTimer_ptr);
		r |= anos_twtim_it_enable(g_ha_mac_linkcheckTimer_ptr);
		r |= anos_twtim_autoreload_enable(g_ha_mac_linkcheckTimer_ptr);
		// r |= anos_twtim_start(g_ha_mac_linkcheckTimer_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		g_ha_mac_scanTimer_ptr = anos_twtim_alloc();
		if (g_ha_mac_scanTimer_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(g_ha_mac_scanTimer_ptr,
							anos_time_twtim_set_abs_ms(10000 + anos_rand_seed_macaddr(localMacAddr, 1000)),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							ha_mac_ibss_work_callback,
							&g_anos_ibss0);
		r |= anos_twtim_add(g_ha_mac_scanTimer_ptr);
		r |= anos_twtim_it_enable(g_ha_mac_scanTimer_ptr);
		r |= anos_twtim_autoreload_enable(g_ha_mac_scanTimer_ptr);
		r |= anos_twtim_start(g_ha_mac_scanTimer_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		g_ha_mac_tx_beacon_ptr = anos_twtim_alloc();
		if (g_ha_mac_tx_beacon_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(g_ha_mac_tx_beacon_ptr,
							anos_time_twtim_set_abs_ms(1000),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							ha_mac_tx_beacon_callback,
							&g_anos_ibss0);
		r |= anos_twtim_add(g_ha_mac_tx_beacon_ptr);
		r |= anos_twtim_it_enable(g_ha_mac_tx_beacon_ptr);
		r |= anos_twtim_autoreload_enable(g_ha_mac_tx_beacon_ptr);
		// r |= anos_twtim_start(g_ha_mac_tx_beacon_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		// test_g_ha_mac_tx_beacon_ptr = anos_twtim_alloc();
		// if (g_ha_mac_tx_beacon_ptr == ANOS_NULL)
		// {
		// 	return ANOS_ERROR;
		// }
		// r |= anos_twtim_reg(test_g_ha_mac_tx_beacon_ptr,
		// 					anos_time_twtim_set_abs_ms(1000),
		// 					e_twtimCountMode_down,
		// 					e_twtim_ctype_float,
		// 					ANOS_NULL,
		// 					test_ha_mac_tx_beacon_callback,
		// 					&g_anos_ibss0);
		// r |= anos_twtim_add(test_g_ha_mac_tx_beacon_ptr);
		// r |= anos_twtim_it_enable(test_g_ha_mac_tx_beacon_ptr);
		// r |= anos_twtim_autoreload_enable(test_g_ha_mac_tx_beacon_ptr);
		// // r |= anos_twtim_start(test_g_ha_mac_tx_beacon_ptr);
		// if (r != ANOS_EOK)
		// {
		// 	return ANOS_ERROR;
		// }

		return ANOS_EOK;
	}

	anos_err_t HA_MAC_Timer_Deinit(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		r |= anos_twtim_del(g_ha_mac_TimerOut_ptr);
		r |= anos_twtim_del(g_ha_mac_linkcheckTimer_ptr);
		r |= anos_twtim_del(g_ha_mac_scanTimer_ptr);
		r |= anos_twtim_del(g_ha_mac_tx_beacon_ptr);
		// r |= anos_twtim_del(test_g_ha_mac_tx_beacon_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
