//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-18 20:50:46
 * File Name: anosibss.c
 * Module Name: anos ibss api
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-18
 * ------------------
 * Description:
 * ibss相关定义和API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosibss.h"
#include "anoshash_ex.h"
#include "ha_mac_twtimer.h"
// #include "anossta.h"
// #include "anosrand.h"
// #include "anospktd.h"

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

	anos_ibss_t g_anos_ibss0;

	// 创建临时链表存储所有 beacon 帧
	anos_list_t g_beacon_list;
	anos_list_t *g_beacon_list_ptr;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/
	uint32_t handshaking_cnt;
	uint8_t beacon_cnt = 0;
	uint64_t g_beacon_timestamp = 0;
	uint32_t g_best_beacon_rank = -1;
	uint8_t fg_dest_arr[6] = {0, 0, 0, 0, 0, 0};

	volatile uint32_t gl_linked_sta_num = 0;
	/**
	 * @brief 全 0 MAC地址
	 */
	const uint8_t const fg_zeroMacAddr[6] = {0, 0, 0, 0, 0, 0};
	/**
	 * @brief 广播 MAC地址
	 */
	const uint8_t const fg_broadcastMacAddr[6] = {255, 255, 255, 255, 255, 255};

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
	 * @brief 初始化 IBSS 配置结构体
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针,用于存储初始化后的配置
	 * @param f_hashTableSize 站点哈希表的大小,用于存储网络中的站点信息 //!必须为 2 的次幂
	 * @param f_basebandCap 基带能力,描述节点的基带处理能力,影响通信性能
	 * @param f_localMacAddr 本地 MAC 地址,节点的唯一标识符,长度为 ANOS_HIGH_MAC_ADDR_MAXLEN
	 * @return anos_err_t 返回操作结果:
	 *         - ANOS_EOK:初始化成功
	 *         - ANOS_ERROR:初始化失败(如指针为空)
	 * @note 函数将 IBSS 结构体的字段初始化为默认值,并根据输入参数配置本地 MAC 地址和基带能力.
	 *       - BSSID 初始化为全 0,可后续通过其他函数配置.
	 *       - SSID 初始化为空,后续可通过配置函数设置.
	 *       - 站点哈希表通过 anos_hash_table_create 创建,使用 MAC 地址作为键.
	 *       - 默认角色为成员节点(e_staRole_member),状态为浮动(e_ibssStateAsHdr_float).
	 */
	anos_err_t ANOS_IBSS_Config_Init(anos_ibss_t *f_ibss_ptr,
									 uint32_t f_hashTableSize,
									 anos_sta_baseband_cap_t f_basebandCap,
									 uint8_t *f_localMacAddr)
	{
		uint32_t ix = 0;

		// 检查输入指针是否为空
		if (f_ibss_ptr == ANOS_NULL ||
			f_localMacAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("IBSS Config Init Invalid!\n\r");
			return ANOS_ERROR;
		}

		// 初始化 BSSID (上电默认全0)
		memcpy(f_ibss_ptr->m_bssid, fg_zeroMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);

		// 初始化 SSID (默认无名称)
		memset(f_ibss_ptr->m_ssid, 0, IEEE80211_SSID_MAXLEN);

		// 初始化站点链表
		anos_list_init(&f_ibss_ptr->m_ibssStaList);

		// 站点哈希表创建
		f_ibss_ptr->m_ibssStaTable_ptr = anos_hash_table_create(f_hashTableSize,
																anos_hash_ex_mac_addr,
																anos_hash_ex_mac_addr_cmp,
																ANOS_NULL,
																ANOS_NULL);

		if (f_ibss_ptr->m_ibssStaTable_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Create hash table failed in ANOS_IBSS_Config_Init!\n\r");
			return ANOS_ERROR;
		}

		// 配置 m_ibssInfo
		f_ibss_ptr->m_ibssInfo.m_beaconIntervalInus = ANOS_IBSS_DEFAULT_BEACON_TIME; // 默认信标间隔 500ms

		// 配置 m_capabilities
		f_ibss_ptr->m_capabilities.m_isHTCapable = ANOS_FALSE; // 默认不支持 HT

		// 配置 m_encryption
		f_ibss_ptr->m_encryption.m_authAlgorithm = 0;					   // 默认无认证算法
		memset(f_ibss_ptr->m_encryption.m_key, 0, ANOS_CRYPTO_KEY_MAXLEN); // 默认无密钥
		f_ibss_ptr->m_encryption.m_keyLen = 0;							   // 默认无密钥

		// 配置 m_staRole
		f_ibss_ptr->m_staRole.m_role = e_staRole_member;										 // 默认角色为成员
		f_ibss_ptr->m_staRole.m_basebandCap.me_bandCapRAT = e_bandCapRAT_ofdm40M;				 // 默认为混合模式 双40M OFDM
		f_ibss_ptr->m_staRole.m_basebandCap.me_bandCapCAT = e_bandCapCAT_ofdm40M;				 // 默认为混合模式 双40M OFDM
		f_ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsHdr = e_ibssStateAsHdr_float;			 // 默认浮动状态
		memcpy(f_ibss_ptr->m_staRole.m_loaclMacAddr, f_localMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN); // 初始化本地MAC地址
		f_ibss_ptr->m_staRole.sta_level = 255;
		ANOS_HA_Rx_Beacon_Cfg_Data(f_ibss_ptr->m_bssid, f_ibss_ptr->m_staRole.sta_level);
		f_ibss_ptr->enable_beacon = ANOS_FALSE;
		f_ibss_ptr->enable_slot = ANOS_FALSE;
		HASCH_Beacon_Update_Disable();

		// g_beacon_list_ptr = &g_beacon_list;
		// anos_list_init(g_beacon_list_ptr);

		//		anos_stad_t *sta_ptr1, *sta_ptr2;
		//		uint8_t addr[6] = {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x14};
		//		uint8_t localMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xbb};
		//		// sta_ptr1 = ANOS_STAD_Alloc();
		//		sta_ptr2 = ANOS_STAD_Alloc();
		//		// if (sta_ptr1 == ANOS_NULL)
		//		// {
		//		// 	LOCAL_PRINTF("ERR: Failed to alloc stad for new peer.\n\r");
		//		// 	return ANOS_ERROR;
		//		// }
		//
		//		// memcpy(sta_ptr1->m_macAddr, addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		//		// sta_ptr1->m_accessState = e_ieee80211_accessState_authenticated; // 直接设为已连接
		//
		//		memcpy(sta_ptr2->m_macAddr, localMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		//		sta_ptr2->m_accessState = e_ieee80211_accessState_authenticated; // 直接设为已连接
		//		// 直接添加到“已连接”哈希表
		//		// ANOS_IBSS_Add_Sta_Info_Accessed(f_ibss_ptr, sta_ptr1);
		//		ANOS_IBSS_Add_Sta_Info_Accessed(f_ibss_ptr, sta_ptr2);

		return ANOS_EOK;
	}

	/**
	 * @brief 将sta添加到正在连接队列（双链表）
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Add_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start(add);
		anos_stad_list_add_tail(&f_ibss_ptr->m_ibssStaList, &f_staInfo_ptr->m_stadNode);
		_critical_sec_end(add);

		return ANOS_EOK;
	}

	/**
	 * @brief 将sta从正在队列（双链表）中删除
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Del_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start(del);
		anos_list_del(&f_ibss_ptr->m_ibssStaList, &f_staInfo_ptr->m_stadNode);
		_critical_sec_end(del);
		// ANOS_STAD_Free(f_staInfo_ptr);

		return ANOS_EOK;
	}

	/**
	 * @brief 在正在连接队列（双链表）中查找sta
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Find_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		anos_list_t *thisList_ptr = &(f_ibss_ptr->m_ibssStaList);
		anos_stad_t *curSta_ptr = ANOS_NULL;
		anos_stad_t *tmpSta_ptr = ANOS_NULL;
		anos_bool_t found = ANOS_FALSE;
		_critical_sec_start(find);

		anos_stad_list_foreach_entry_safe(thisList_ptr, curSta_ptr, tmpSta_ptr)
		// anos_list_foreach_entry_safe(thisList_ptr,
		// 							 anos_stad_t,
		// 							 m_stadNode,
		// 							 curSta_ptr,
		// 							 tmpSta_ptr)
		{
			// 比较MAC地址
			if (memcmp(curSta_ptr->m_macAddr, f_staInfo_ptr->m_macAddr, sizeof(f_staInfo_ptr->m_macAddr)) == 0)
			{
				found = ANOS_TRUE;
				break;
			}
		}
		_critical_sec_end(find);

		return ANOS_EOK;
	}
	anos_stad_t *ANOS_IBSS_Find_Sta_By_Mac(anos_ibss_t *f_ibss_ptr, const uint8_t macAddr[6])
	{
		if (f_ibss_ptr == ANOS_NULL || macAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_NULL;
		}

		anos_list_t *thisList_ptr = &(f_ibss_ptr->m_ibssStaList);
		anos_stad_t *curSta_ptr = ANOS_NULL;
		anos_stad_t *tmpSta_ptr = ANOS_NULL;
		anos_stad_t *foundSta_ptr = ANOS_NULL;

		_critical_sec_start(find);

		anos_stad_list_foreach_entry_safe(thisList_ptr, curSta_ptr, tmpSta_ptr)
		{
			// if (memcmp(curSta_ptr->m_macAddr, macAddr, 6) == 0)
			// {
			// 	foundSta_ptr = curSta_ptr;
			// 	break;
			// }
			if (anos_mac_addr_is_equal(curSta_ptr->m_macAddr, macAddr))
			{
				foundSta_ptr = curSta_ptr;
				break;
			}
		}

		_critical_sec_end(find);

		return foundSta_ptr;
	}
	/**
	 * @brief 将sta添加到已连接队列（哈希表）
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Add_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		// 使用STA的MAC地址作为键
		const void *key_ptr = f_staInfo_ptr->m_macAddr;

		_critical_sec_start(Add);
		// 添加键值对:键为MAC地址,值为站点信息
		anos_err_t ret = anos_hash_table_add(f_ibss_ptr->m_ibssStaTable_ptr,
											 key_ptr,
											 f_staInfo_ptr);
		_critical_sec_end(Add);

		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Failed to add STA to accessed list!\n\r");
			return ANOS_ERROR;
		}
		gl_linked_sta_num++;
		return ANOS_EOK;
	}

	/**
	 * @brief 将sta从已连接队列（哈希表）删除
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Del_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		// 使用STA的MAC地址作为键
		const void *key_ptr = f_staInfo_ptr->m_macAddr;

		_critical_sec_start(key_del);
		// 删除键值对
		anos_err_t ret = anos_hash_table_del(f_ibss_ptr->m_ibssStaTable_ptr,
											 key_ptr);
		_critical_sec_end(key_del);
		// ANOS_STAD_Free(f_staInfo_ptr);

		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("WAR: STA  not found in accessed list\n\r");
			return ANOS_ERROR;
		}
		gl_linked_sta_num--;
		return ANOS_EOK;
	}

	/**
	 * @brief 在已连接队列（哈希表）中查找sta
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @param f_staInfo_ptr 指向sta信息的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ANOS_IBSS_Find_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr)
	{
		if (f_ibss_ptr == ANOS_NULL || f_staInfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_ERROR;
		}

		// 使用STA的MAC地址作为键
		const void *key_ptr = f_staInfo_ptr->m_macAddr;
		_critical_sec_start(find);
		// 查找键值对
		anos_stad_t *foundSta = (anos_stad_t *)anos_hash_table_find(f_ibss_ptr->m_ibssStaTable_ptr, key_ptr);
		_critical_sec_end(find);

		if (foundSta == ANOS_NULL)
		{
			LOCAL_PRINTF("WAR: STA NOT found in accessed list\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}
	anos_stad_t *ANOS_IBSS_Find_Sta_By_Mac_Hash(anos_ibss_t *f_ibss_ptr, const uint8_t macAddr[6])
	{
		if (f_ibss_ptr == ANOS_NULL || macAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Invalid parameters!\n\r");
			return ANOS_NULL;
		}

		// 直接使用 MAC 地址作为键
		const void *key_ptr = macAddr;
		anos_stad_t *foundSta = ANOS_NULL;

		_critical_sec_start(key_find);
		foundSta = (anos_stad_t *)anos_hash_table_find(f_ibss_ptr->m_ibssStaTable_ptr, key_ptr);
		_critical_sec_end(key_find);

		if (foundSta == ANOS_NULL)
		{
			LOCAL_PRINTF("WAR: STA NOT found in hash table\n\r");
		}

		return foundSta;
	}

	// 向指定地址发送一个 Probe Request 帧
	anos_err_t ieee80211_ibss_start_link(anos_ibss_t *ibss_ptr, const uint8_t *addr_ptr)
	{
		anos_pktd_t *tx_pbuf_ptr;
		anos_netdevd_t *netdev_ptr;

		if (__anos_unlikely(ibss_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_start_link: ibss_ptr is null\n\r");
			return ANOS_ERROR;
		}

		if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr == e_ibssStateAsMbr_noSlot)
			return ANOS_EOK;

		tx_pbuf_ptr = hybrid_access_bss_build_probe_req(addr_ptr,
														ibss_ptr->m_ssid,
														sizeof(IEEE80211_IBSS_DEFAULT_SSID));

		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
		}
		return ANOS_EOK;
	}
	/** @brief 负责新建一个IBSS,配置BSSID SSID 加密等参数
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ieee80211_ibss_create_ibss(anos_ibss_t *ibss_ptr)
	{
		uint32_t i;

		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_create_ibss: ibss_ptr is null\n\r");
			return;
		}

		//* 配置相关信息,并将自己提升为头节点
		memcpy(ibss_ptr->m_bssid, ibss_ptr->m_staRole.m_loaclMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		LOCAL_PRINTF("DBG: ieee80211_ibss_sta_create_ibss: creating new IBSS network, BSSID %02x %02x %02x %02x %02x %02x \n\r",
					 ibss_ptr->m_bssid[0], ibss_ptr->m_bssid[1],
					 ibss_ptr->m_bssid[2], ibss_ptr->m_bssid[3],
					 ibss_ptr->m_bssid[4], ibss_ptr->m_bssid[5]);

		ibss_ptr->m_staRole.m_role = e_staRole_header;
		ibss_ptr->m_staRole.sta_level = 0;
		ANOS_HA_Rx_Beacon_Cfg_Data(ibss_ptr->m_bssid, ibss_ptr->m_staRole.sta_level);
		ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsHdr = e_ibssStateAsHdr_connect_complete;
		//* 加密相关
		// ibss_ptr->m_capabilities.m_isHTCapable = MIX_ACCESS_BSS;
		// if (!bss_is_privacy(ibss_ptr->m_capabilities.m_isHTCapable))
		// {
		// ibss_ptr->m_capabilities.m_isHTCapable |= WLAN_CAPABILITY_PRIVACY;
		ibss_ptr->m_encryption.m_authAlgorithm = IEEE80211_AUTH_SHARED_KEY;
		ibss_ptr->m_encryption.m_keyLen = sizeof(IEEE80211_IBSS_AUTH_DEFAULT_KEY);
		memcpy(ibss_ptr->m_encryption.m_key, IEEE80211_IBSS_AUTH_DEFAULT_KEY, ibss_ptr->m_encryption.m_keyLen);
		// }
		memcpy(ibss_ptr->m_ssid, IEEE80211_IBSS_DEFAULT_SSID, sizeof(IEEE80211_IBSS_DEFAULT_SSID));
		// anos_rand_bytes(ibss_ptr->auth_challenge, IEEE80211_AUTH_CHALLENGE_LEN);
		ibss_ptr->m_ibssInfo.m_beaconIntervalInus = IEEE80211_IBSS_BEACON_INTERVAL;
		/* Reset own TSF to allow time synchronization work. */
		// xpu_set_tsf_us(0);
		ibss_ptr->enable_beacon = ANOS_TRUE;
		HASCH_Beacon_Update_Enable();
		//		Slot_Scheduler_Init();
		//* 开启beacon发送和链接检测计时器
		anos_twtim_start(g_ha_mac_tx_beacon_ptr);
		anos_twtim_start(g_ha_mac_linkcheckTimer_ptr);
		return ANOS_EOK;
	}

	/** @brief 主动发 Probe Request
	 * @param f_ibss_ptr 指向 IBSS 结构体的指针
	 * @return anos_err_t 返回操作结果:
	 */
	anos_err_t ieee80211_ibss_active_join_ibss(anos_ibss_t *ibss_ptr)
	{
		anos_pktd_t *tx_pbuf_ptr;
		anos_netdevd_t *netdev_ptr;

		if (ibss_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_active_join_ibss ibss_ptr is null\n\r");
			return ANOS_ERROR;
		}
		if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr == e_ibssStateAsMbr_noSlot)
		{
			// LOCAL_PRINTF("CWR: m_ibssStateAsHdr is e_ibssStateAsHdr_connect_complete\n\r");
			return ANOS_ERROR;
		}

		memcpy(ibss_ptr->m_ssid, IEEE80211_IBSS_DEFAULT_SSID, sizeof(IEEE80211_IBSS_DEFAULT_SSID));
		tx_pbuf_ptr = hybrid_access_bss_build_probe_req(fg_broadcastMacAddr,
														ibss_ptr->m_ssid,
														sizeof(IEEE80211_IBSS_DEFAULT_SSID));

		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
			handshaking_cnt++;
		}
		return ANOS_EOK;
	}
	/**
	 * @brief ieee80211_ibss_get_or_alloc_sta 在list和hash table中获取或申请一个sta
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param mac_addr mac地址
	 * @return None
	 * @note 未测试
	 */
	static anos_stad_t *ieee80211_ibss_get_or_alloc_sta(anos_ibss_t *f_bss_ptr, const uint8_t *mac_addr)
	{
		anos_stad_t *sta_ptr;

		// check if the sta is in the accseeing list
		sta_ptr = ANOS_IBSS_Find_Sta_By_Mac(f_bss_ptr, mac_addr);
		if (sta_ptr == ANOS_NULL)
		{
			// check if the sta is in the accessed hash table
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac_Hash(f_bss_ptr, mac_addr);
			if (sta_ptr == ANOS_NULL)
			{
				sta_ptr = ANOS_STAD_Alloc();
				memcpy(sta_ptr->m_macAddr, mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
				sta_ptr->m_accessState = e_ieee80211_accessState_notExist;
				return sta_ptr;
			}
			return sta_ptr;
		}
		return sta_ptr;
	}
	/**
	 * @brief ieee80211_ibss_exit_ibss 退出当前ibss
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @return None
	 * @note 未测试
	 */
	static void ieee80211_ibss_exit_ibss(anos_ibss_t *ibss_ptr)
	{
		anos_pktd_t *tx_pbuf_ptr;
		anos_netdevd_t *netdev_ptr;

		if (__anos_unlikely(!ibss_ptr))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_exit_ibss ibss_ptr is null\n\r");
			return ANOS_ERROR;
		}
		if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr != e_ibssStateAsMbr_noSlot)
		{
			return ANOS_EOK;
		}

		tx_pbuf_ptr = hybrid_access_bss_build_deauth(ibss_ptr,
													 fg_broadcastMacAddr,
													 e_ieee80211_reason_deauth_leaving);

		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
		}
		anos_twtim_stop(g_ha_mac_tx_beacon_ptr);
		anos_twtim_stop(g_ha_mac_linkcheckTimer_ptr);
		ibss_ptr->enable_beacon = ANOS_FALSE;
		ibss_ptr->enable_slot = ANOS_FALSE;

		HASCH_Beacon_Update_Disable();

		ibss_ptr->m_staRole.m_role = e_staRole_member; // 恢复为成员角色
		ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_float;
		ibss_ptr->m_staRole.sta_level = 255; // 无效等级
		memcpy(ibss_ptr->m_bssid, fg_zeroMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		ANOS_HA_Rx_Beacon_Cfg_Data(ibss_ptr->m_bssid, ibss_ptr->m_staRole.sta_level);

		memset(ibss_ptr->m_ssid, 0, IEEE80211_SSID_MAXLEN);
		g_best_beacon_rank = -1; // 恢复到初始无效值
		g_beacon_timestamp = 0;
		memset(fg_dest_arr, 0, 6);

		anos_twtim_start(g_ha_mac_scanTimer_ptr);

		return ANOS_EOK;
	}

	/**
	 * @brief ieee80211_ibss_rx_mgmt_beacon 当处于搜索或已加入状态时处理Beacon帧,用于更新TSF时间或启动认证流程
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param pbuf_ptr 包描述符指针
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ieee80211_ibss_rx_mgmt_beacon(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr)
	{
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		anos_err_t r;
		uint64_t beacon_timestamp_us;
		// uint16_t capability;
		uint8_t ssid_len;
		anos_stad_t *sta_ptr;
		uint64_t localtime;

		if (__anos_unlikely((ibss_ptr == ANOS_NULL || pbuf_ptr == ANOS_NULL)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon ibss_ptr or pbuf_ptr is null\n\r");
			return ANOS_ERROR;
		}
		if (pbuf_ptr->m_payloadLen < (sizeof(ieee80211_ehbeacon_frmbody_t)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: pbuf len err\n\r");
			return ANOS_ERROR;
		}

		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
		switch (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr)
		{
		case e_ibssStateAsMbr_float:

			if (g_best_beacon_rank > mgmt_frm_ptr->frm_body.ehbeacon.src_level)
			{
				g_best_beacon_rank = mgmt_frm_ptr->frm_body.ehbeacon.src_level;
				g_beacon_timestamp = mgmt_frm_ptr->frm_body.ehbeacon.timestamp;
				memcpy(fg_dest_arr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			}
			else if (g_best_beacon_rank == mgmt_frm_ptr->frm_body.ehbeacon.src_level)
			{
				if (g_beacon_timestamp > mgmt_frm_ptr->frm_body.ehbeacon.timestamp)
				{
					g_best_beacon_rank = mgmt_frm_ptr->frm_body.ehbeacon.src_level;
					g_beacon_timestamp = mgmt_frm_ptr->frm_body.ehbeacon.timestamp;
					memcpy(fg_dest_arr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
				}
			}
			break;

			// 方案1:存储到临时链表
			// anos_pkt_list_add_tail(&g_beacon_list, pbuf_ptr); // 添加到 beacon_list
			// beacon_cnt++;

			// if (beacon_cnt >= 10)
			// {
			// 	beacon_cnt = 0;
			// 	anos_pktd_t *curPkt_ptr = ANOS_NULL;
			// 	anos_pktd_t *tmpPkt_ptr = ANOS_NULL;

			// 	anos_twtim_stop(g_ha_mac_scanTimer_ptr);
			// 	anos_twtim_set_cur(g_ha_mac_scanTimer_ptr, 0);
			// 	// stop scanning
			// 	handshaking_cnt = 0;
			// 	ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;

			// 	// 查找等级最高的beacon
			// 	anos_pktd_t *best_beacon = NULL;
			// 	int best_rank = 256;
			// 	anos_pkt_list_foreach_entry_safe(&g_beacon_list, curPkt_ptr, tmpPkt_ptr)
			// 	{
			// 		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)curPkt_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;
			// 		int current_rank = mgmt_frm_ptr->frm_body.ehbeacon.src_level;
			// 		if (best_beacon == NULL || current_rank < best_rank)
			// 		{
			// 			best_rank = current_rank;
			// 			best_beacon = curPkt_ptr;
			// 		}
			// 	}
			// 	if (best_beacon)
			// 	{
			// 		// 提取最佳 beacon 的 BSSID（MAC 头 addr3 字段）
			// 		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)best_beacon->mu_macHdr_ptr.ieee80211MacHdr_ptr;
			// 		// 发送入网请求到目标 AP
			// 		ieee80211_ibss_start_link(ibss_ptr, mgmt_frm_ptr->src_addr);
			// 	}
			// }
			// break;

			// // 旧
			// anos_twtim_stop(g_ha_mac_scanTimer_ptr);
			// // stop scanning
			// handshaking_cnt = 0;
			// ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;
			// anos_twtim_start(g_ha_mac_TimerOut_ptr);

			// // update found ibss
			// memcpy(ibss_ptr->m_bssid, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			// // ibss_ptr->capability = mgmt_frm_ptr->frm_body.beacon.capabilities;
			// // if (ieee80211_ibss_is_privacy(capability))
			// // {
			// ibss_ptr->m_encryption.m_keyLen = sizeof(IEEE80211_IBSS_AUTH_DEFAULT_KEY);
			// memcpy(ibss_ptr->m_encryption.m_key, IEEE80211_IBSS_AUTH_DEFAULT_KEY, ibss_ptr->m_encryption.m_keyLen);
			// //}
			// ieee80211_ibss_active_join_ibss(ibss_ptr);
			// break;

		case e_ibssStateAsMbr_noSlot:
			localtime = anos_get_stime_us();
			// 如果收到不同 BSSID 的 Beacon 且对方 TSF 时间更新  表示当前网络落后 主动退出
			if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
			{
				if (localtime <= mgmt_frm_ptr->frm_body.ehbeacon.timestamp)
				{
					ieee80211_ibss_exit_ibss(ibss_ptr);
					break;
				}
				// else
				// {
				// 	return ANOS_EOK;
				// }
			}

			if (localtime <= mgmt_frm_ptr->frm_body.ehbeacon.timestamp)
			{
				// 同步tsf,设置寄存器？
				//  xpu_set_tsf_us(mgmt_frm_ptr->frm_body.ehbeacon.timestamp);
			}
			// 检查是否为已知“已连接”成员
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac_Hash(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr != ANOS_NULL)
			{
				// 是已知成员，更新活跃时间戳
				sta_ptr->m_lastActiveTick = anos_get_stime_us();
				sta_ptr->ms_rxStats.m_pkts++;
				sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
				break;
			}
			// 检查是否在“正在连接”队列中
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr != ANOS_NULL)
			{
				// 正在和它握手，现在它已入网，将其“转正”
				ANOS_IBSS_Del_Sta_Info_Accessing(ibss_ptr, sta_ptr);			// 从accessing list移除
				sta_ptr->m_accessState = e_ieee80211_accessState_authenticated; // 更新状态
				sta_ptr->m_lastActiveTick = anos_get_stime_us();
				sta_ptr->ms_rxStats.m_pkts++;
				sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
				ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr); // 添加到accessed hash table
				break;
			}
			// 处理一个新sta
			sta_ptr = ANOS_STAD_Alloc();
			if (sta_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Failed to alloc stad for new peer.\n\r");
				return ANOS_ERROR;
			}

			memcpy(sta_ptr->m_macAddr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			sta_ptr->m_accessState = e_ieee80211_accessState_authenticated; // 直接设为已连接
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			sta_ptr->ms_rxStats.m_pkts++;
			sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
			// 直接添加到“已连接”哈希表
			ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr);
			break;

			// // 注册发送 Beacon 的 STA
			// sta_ptr = ieee80211_ibss_get_or_alloc_sta(ibss_ptr, mgmt_frm_ptr->src_addr);
			// if (sta_ptr == ANOS_NULL)
			// 	return ANOS_ERROR;
			// sta_ptr->ms_rxStats.m_pkts++;
			// sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;

			// if (sta_ptr->m_accessState == e_ieee80211_accessState_notExist)
			// {
			// 	sta_ptr->m_lastActiveTick = anos_get_stime_us();
			// 	sta_ptr->m_accessState = e_ieee80211_accessState_detecting;
			// 	ANOS_IBSS_Add_Sta_Info_Accessing(ibss_ptr, sta_ptr);
			// 	ieee80211_ibss_start_link(ibss_ptr, mgmt_frm_ptr->src_addr); // start assosiating to an unlinked station
			// }
			// else
			// {
			// 	sta_ptr->m_lastActiveTick = anos_get_stime_us();
			// }
			// break;
		case e_ibssStateAsMbr_Sloted:
			localtime = anos_get_stime_us();
			// 如果收到不同 BSSID 的 Beacon 且对方 TSF 时间更新  表示当前网络落后 主动退出
			if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
			{
				if (localtime <= mgmt_frm_ptr->frm_body.ehbeacon.timestamp)
				{
					ieee80211_ibss_exit_ibss(ibss_ptr);
					break;
				}
				// else
				// {
				// 	return ANOS_EOK;
				// }
			}

			if (localtime <= mgmt_frm_ptr->frm_body.ehbeacon.timestamp)
			{
				// 同步tsf,设置寄存器？
				//  xpu_set_tsf_us(mgmt_frm_ptr->frm_body.ehbeacon.timestamp);
			}
			// 检查是否为已知“已连接”成员
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac_Hash(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr != ANOS_NULL)
			{
				// 是已知成员，更新活跃时间戳
				sta_ptr->m_lastActiveTick = anos_get_stime_us();
				sta_ptr->ms_rxStats.m_pkts++;
				sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
				break;
			}
			// 检查是否在“正在连接”队列中
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr != ANOS_NULL)
			{
				// 正在和它握手，现在它已入网，将其“转正”
				ANOS_IBSS_Del_Sta_Info_Accessing(ibss_ptr, sta_ptr);			// 从accessing list移除
				sta_ptr->m_accessState = e_ieee80211_accessState_authenticated; // 更新状态
				sta_ptr->m_lastActiveTick = anos_get_stime_us();
				sta_ptr->ms_rxStats.m_pkts++;
				sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
				ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr); // 添加到accessed hash table
				break;
			}
			// 处理一个新sta
			sta_ptr = ANOS_STAD_Alloc();
			if (sta_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Failed to alloc stad for new peer.\n\r");
				return ANOS_ERROR;
			}

			memcpy(sta_ptr->m_macAddr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			sta_ptr->m_accessState = e_ieee80211_accessState_authenticated; // 直接设为已连接
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			sta_ptr->ms_rxStats.m_pkts++;
			sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
			// 直接添加到“已连接”哈希表
			ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr);
			break;

		default:
			break;
		}
		// static uint64_t ix = 0;
		// ix++;
		// if (ix >= 100)
		// {

		LOCAL_PRINTF("ieee80211_ibss_rx_mgmt_beacon: recv Beacon from %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
		// 	ix = 0;
		// }

		return ANOS_EOK;
	}

	/**
	 * @brief ieee80211_ibss_mgmt_probe_req 接收到 探测请求 帧后的处理函数
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param f_pbuf_ptr anos_pktd_t f_pbuf_ptr 接收到的pbuf_ptr指针
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ieee80211_ibss_mgmt_probe_req(anos_ibss_t *f_bss_ptr, const anos_pktd_t *f_pbuf_ptr)
	{
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		anos_netdevd_t *netdev_ptr;
		anos_pktd_t *tx_pbuf_ptr;
		anos_stad_t *sta_ptr = ANOS_NULL;
		uint64_t tsf;
		anos_err_t ret = ANOS_ERROR;

		if (__anos_unlikely(f_bss_ptr == ANOS_NULL || f_pbuf_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_mgmt_probe_req: ibss_ptror pbuf_ptr is null\n\r");
			return ANOS_ERROR;
		}
		if (f_pbuf_ptr->m_payloadLen < (sizeof(ieee80211_probe_req_frmbody_t)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_mgmt_probe_req:pbuf len err\n\r");
			return ANOS_ERROR;
		}

		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr;

		// // 	判断是否是定向请求
		// if (!anos_mac_addr_is_zero(mgmt_frm_ptr->bssid))
		// {
		// 	// 若是定向请求但不是这个ibss 拒绝处理
		// 	if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, f_bss_ptr->m_bssid))
		// 	{
		// 		LOCAL_PRINTF("CWR: ieee80211_ibss_mgmt_probe_req: this request is valid\n\r");
		// 		return ANOS_EOK;
		// 	}
		// }

		sta_ptr = ieee80211_ibss_get_or_alloc_sta(f_bss_ptr, mgmt_frm_ptr->src_addr);
		if (sta_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_mgmt_probe_req: sta_ptr  is invalid\n\r");
			return ANOS_ERROR;
		}
		sta_ptr->ms_rxStats.m_pkts++;
		sta_ptr->ms_rxStats.m_bytes += f_pbuf_ptr->m_payloadLen;
		LOCAL_PRINTF("ieee80211_ibss_mgmt_probe_req: recv Req from %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);

		if (sta_ptr->m_accessState == e_ieee80211_accessState_notExist)
		{
			// 更改该sta描述符中的状态信息
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			sta_ptr->m_accessState = e_ieee80211_accessState_detecting;
			// 新的sta, alloc出来的sta描述符,加入到list中
			ANOS_IBSS_Add_Sta_Info_Accessing(f_bss_ptr, sta_ptr); // todo
			LOCAL_PRINTF("DBG: Probe Request Add STA: %02x %02x %02x %02x %02x %02x\n\r",
						 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
						 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
						 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
		}
		// sta在hash中
		else if (sta_ptr->m_accessState == e_ieee80211_accessState_authenticated)
		{
			sta_ptr->ms_rxStats.m_dropPkts++;

			ANOS_IBSS_Del_Sta_Info_Accessed(f_bss_ptr, sta_ptr);
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			sta_ptr->m_accessState = e_ieee80211_accessState_detecting;
			ANOS_IBSS_Add_Sta_Info_Accessing(f_bss_ptr, sta_ptr);

			LOCAL_PRINTF("DBG: Multi probe_req from mac: %02x %02x %02x %02x %02x %02x \n\r",
						 sta_ptr->m_macAddr[0], sta_ptr->m_macAddr[1],
						 sta_ptr->m_macAddr[2], sta_ptr->m_macAddr[3],
						 sta_ptr->m_macAddr[4], sta_ptr->m_macAddr[5]);
			return ANOS_EOK;
		}
		// sta在list中,不做任何处理
		else
		{
			return ANOS_EOK;
		}

		sta_ptr->ms_rxStats.m_pkts++;
		sta_ptr->ms_rxStats.m_bytes += f_pbuf_ptr->m_payloadLen;
		sta_ptr->m_lastActiveTick = anos_get_stime_us();

		/* Reply with ProbeResp */
		tsf = anos_get_stime_us();

		tx_pbuf_ptr = hybrid_access_bss_build_probe_resp(f_bss_ptr, mgmt_frm_ptr->src_addr, tsf);

		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
			sta_ptr->ms_txStats.m_pkts++;
			sta_ptr->ms_txStats.m_bytes += tx_pbuf_ptr->m_payloadLen;
		}
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_probe_req: Send ProbeResp to %02x %02x %02x %02x %02x %02x \n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
		return ANOS_EOK;
	}
	/**
	 * @brief ieee80211_ibss_rx_mgmt_probe_resp 接收到 探测请求回复 帧后的处理函数
	 * 	      // 对主动探测结果进行解析并准备发起认证
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param f_pbuf_ptr anos_pktd_t f_pbuf_ptr 接收到的pbuf_ptr指针
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ieee80211_ibss_rx_mgmt_probe_resp(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr)
	{
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		// const ieee80211_info_elem_hdr_t *info_elem_hdr_ptr;

		anos_netdevd_t *netdev_ptr;
		anos_pktd_t *tx_pbuf_ptr;
		anos_stad_t *sta_ptr;

		if (__anos_unlikely(ibss_ptr == ANOS_NULL || pbuf_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_probe_resp: ibss_ptr or pbuf_ptr is null\n\r");
			return ANOS_ERROR;
		}

		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)(pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
		if (pbuf_ptr->m_payloadLen < (sizeof(ieee80211_probe_resp_frmbody_t) + sizeof(ieee80211_info_elem_hdr_t)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_probe_resp: pbuf len err\n\r");
			return ANOS_ERROR;
		}

		if (!anos_mac_addr_is_equal(mgmt_frm_ptr->src_addr, ibss_ptr->m_bssid))
			return ANOS_EOK;

		switch (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr)
		{
		// active scanning	当前 STA 正在“找网” 可能是主动发送 Probe Request,或被动监听 Beacon
		case e_ibssStateAsMbr_float:
			ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;
			// anos_twtim_start(g_ha_mac_TimerOut_ptr);
			memcpy(ibss_ptr->m_bssid, mgmt_frm_ptr->bssid, ANOS_HIGH_MAC_ADDR_MAXLEN);
			ibss_ptr->m_encryption.m_keyLen = sizeof(IEEE80211_IBSS_AUTH_DEFAULT_KEY);
			memcpy(ibss_ptr->m_encryption.m_key, IEEE80211_IBSS_AUTH_DEFAULT_KEY, ibss_ptr->m_encryption.m_keyLen);

			tx_pbuf_ptr = hybrid_access_bss_build_auth(ibss_ptr,
													   1,
													   IEEE80211_AUTH_OPEN,
													   e_ieee80211_status_success,
													   mgmt_frm_ptr->src_addr);
			break;

		// passive scanning 设备已经锁定目标 BSSID/SSID,进入认证阶段
		case e_ibssStateAsMbr_connecting:
			tx_pbuf_ptr = hybrid_access_bss_build_auth(ibss_ptr,
													   1,
													   IEEE80211_AUTH_OPEN,
													   e_ieee80211_status_success,
													   mgmt_frm_ptr->src_addr);

			break;
			// start to auth with an unlinked station
		case e_ibssStateAsMbr_noSlot:
			sta_ptr = ieee80211_ibss_get_or_alloc_sta(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr == ANOS_NULL)
				return;
			sta_ptr->ms_rxStats.m_pkts++;
			sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;

			tx_pbuf_ptr = hybrid_access_bss_build_auth(ibss_ptr,
													   1,
													   IEEE80211_AUTH_OPEN,
													   e_ieee80211_status_success,
													   mgmt_frm_ptr->src_addr);
			sta_ptr->ms_txStats.m_pkts++;
			sta_ptr->ms_txStats.m_bytes += tx_pbuf_ptr->m_payloadLen;

			break;
		default:
			break;
		}
		// tx auth
		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
		}
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_probe_resp: recv Resp from %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_probe_resp: Send Auth to %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);

		return ANOS_EOK;
	}
	/**
	 * @brief ieee80211_ibss_rx_mgmt_probe_resp 接收到 认证 帧后的处理函数
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param f_pbuf_ptr anos_pktd_t f_pbuf_ptr 接收到的pbuf_ptr指针
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ieee80211_ibss_rx_mgmt_auth(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr)
	{
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		anos_netdevd_t *netdev_ptr;
		anos_pktd_t *tx_pbuf_ptr;
		uint16_t auth_alg;
		uint16_t auth_transaction;
		uint16_t auth_status;
		anos_stad_t *sta_ptr;

		if (__anos_unlikely(ibss_ptr == ANOS_NULL || pbuf_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_auth: ibss_ptror pbuf_ptr is null\n\r");
			return ANOS_ERROR;
		}
		if (pbuf_ptr->m_payloadLen < (sizeof(ieee80211_auth_frmbody_t)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_auth: pbuf len err\n\r");
			return ANOS_ERROR;
		}

		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)(pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);

		if (!anos_mac_addr_is_equal(mgmt_frm_ptr->dest_addr, g_anos_ha_macAddr) ||
			!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
		{
			return ANOS_EOK;
		}
		if (mgmt_frm_ptr->frmCtrl.protected_frame)
		{
			// 检查接收到的管理帧是否加密,如果是,则尝试解密
			// if (ieee80211_wep_decrypt(ibss_ptr, pbuf_ptr))
			// {
			// 	return;
			// }
			mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)(pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
		}
		auth_alg = mgmt_frm_ptr->frm_body.auth.auth_algthm;
		auth_transaction = mgmt_frm_ptr->frm_body.auth.auth_transaction_seq_num;
		auth_status = mgmt_frm_ptr->frm_body.auth.status_code;

		// === Step 1: Received Auth Request, send Auth Response ===
		if (auth_transaction == 1)
		{
			sta_ptr = ANOS_IBSS_Find_Sta_By_Mac(ibss_ptr, mgmt_frm_ptr->src_addr);
			if (sta_ptr == ANOS_NULL)
				return ANOS_ERROR;
			// if (sta_ptr->m_accessState != e_ieee80211_accessState_authenticated)
			// 	return;
			sta_ptr->ms_rxStats.m_pkts++;
			sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;

			ANOS_IBSS_Del_Sta_Info_Accessing(ibss_ptr, sta_ptr);
			sta_ptr->m_accessState = e_ieee80211_accessState_authenticated;
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr);
			ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsHdr = e_ibssStateAsHdr_connect_complete;
			ibss_ptr->enable_beacon = ANOS_TRUE;
			ibss_ptr->enable_slot = ANOS_TRUE;

			// 构造并发送认证响应帧
			tx_pbuf_ptr = hybrid_access_bss_build_auth(ibss_ptr,
													   2, // 响应
													   IEEE80211_AUTH_OPEN,
													   e_ieee80211_status_success,
													   mgmt_frm_ptr->src_addr);

			netdev_ptr = g_hybrid_nic_ptr;
			if (netdev_ptr && netdev_ptr->m_doTx_ptr)
			{
				netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
			}

			LOCAL_PRINTF("DBG: Auth Req from %02x:%02x:%02x:%02x:%02x:%02x,\n\r",
						 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1], mgmt_frm_ptr->src_addr[2],
						 mgmt_frm_ptr->src_addr[3], mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
			LOCAL_PRINTF("DBG: Send Auth Resp to %02x:%02x:%02x:%02x:%02x:%02x,\n\r",
						 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1], mgmt_frm_ptr->src_addr[2],
						 mgmt_frm_ptr->src_addr[3], mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
			return ANOS_EOK;
		}

		// === Step 2: Received Auth Response ===
		if (auth_transaction == 2 && auth_status == e_ieee80211_status_success)
		{
			// 设置状态为已连接,加入 IBSS
			ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_noSlot;
			ibss_ptr->enable_beacon = ANOS_TRUE;
			ibss_ptr->enable_slot = ANOS_TRUE;

			HASCH_Beacon_Update_Enable();

			// 分配 STA 信息结构并保存
			sta_ptr = ANOS_STAD_Alloc();
			if (sta_ptr == ANOS_NULL)
				return ANOS_ERROR;

			memcpy(sta_ptr->m_macAddr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			sta_ptr->ms_rxStats.m_pkts++;
			sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
			sta_ptr->m_lastActiveTick = anos_get_stime_us();
			ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr, sta_ptr);

			// 启动 Beacon 和活动检查定时器
			anos_twtim_start(g_ha_mac_tx_beacon_ptr);
			anos_twtim_start(g_ha_mac_linkcheckTimer_ptr);

			LOCAL_PRINTF("DBG: receive Auth Resp from %02x:%02x:%02x:%02x:%02x:%02x \n\r",
						 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1], mgmt_frm_ptr->src_addr[2],
						 mgmt_frm_ptr->src_addr[3], mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
			return ANOS_EOK;
		}
		/*
				switch (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsHdr)
				{
				// the sta is single
				case e_ibssStateAsHdr_connecting:
					// receive auth response
					if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
						return;
					if (auth_transaction == 2)
					{
						switch (auth_status)
						{
						// 收到 Auth Response 且成功后,加入 IBSS,启动 Beacon 和检查定时器
						case e_ieee80211_status_success:
							// succeed in joining the IBSS
							anos_twtim_stop(g_ha_mac_scanTimer_ptr);
							handshaking_cnt = 0;
							ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsHdr_connect_complete;
							memcpy(ibss_ptr->m_bssid, mgmt_frm_ptr->bssid, ANOS_HIGH_MAC_ADDR_MAXLEN);
							sta_ptr = ANOS_STAD_Alloc();
							memcpy(sta_ptr->m_macAddr, mgmt_frm_ptr->src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
							sta_ptr->ms_rxStats.m_pkts++;
							sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
							sta_ptr->m_lastActiveTick = anos_get_stime_us();
							ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr->m_ibssStaTable_ptr, sta_ptr);

							ibss_ptr->enable_beacon = ANOS_TRUE;

							anos_twtim_start(g_ha_mac_tx_beacon_ptr);
							anos_twtim_start(g_ha_mac_linkcheckTimer_ptr);
							break;

						case e_ieee80211_status_challenge_fail:
						case e_ieee80211_status_not_supported_auth_alg:
							ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_float;
							LOCAL_PRINTF("%s: authtication failed!", __func__);
							break;
						default:
							break;
						}
						return;
					}
					else
					{
						return;
					}
				// the sta is in ibss
				case e_ibssStateAsHdr_connect_complete:
					// receive auth request
					if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
						return;
					if (auth_alg == ibss_ptr->m_encryption.m_authAlgorithm)
					{
						if (auth_transaction == 1)
						{
							// auth_alg is right
							switch (auth_status)
							{
							case e_ieee80211_status_success:
								sta_ptr = ANOS_IBSS_Find_Sta_By_Mac(ibss_ptr, mgmt_frm_ptr->src_addr);
								if (!sta_ptr)
									return;
								if (sta_ptr->m_accessState != e_ieee80211_accessState_authenticated)
									return;

								sta_ptr->ms_rxStats.m_pkts++;
								sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;

								tx_pbuf_ptr = hybrid_access_bss_build_auth(ibss_ptr,
																		   2,
																		   IEEE80211_AUTH_OPEN,
																		   e_ieee80211_status_success,
																		   mgmt_frm_ptr->src_addr);

								ANOS_IBSS_Del_Sta_Info_Accessing(&ibss_ptr->m_ibssStaList, sta_ptr);
								sta_ptr->m_accessState = e_ieee80211_accessState_authenticated;
								sta_ptr->m_lastActiveTick = anos_get_stime_us();
								ANOS_IBSS_Add_Sta_Info_Accessed(ibss_ptr->m_ibssStaTable_ptr, sta_ptr);
								break;
							case e_ieee80211_status_challenge_fail:
							case e_ieee80211_status_not_supported_auth_alg:
								ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsHdr = e_ibssStateAsHdr_float;
								LOCAL_PRINTF("%s: authtication failed!", __func__);
								break;
							default:
								break;
							}
							break;
						}
						else
						{
							return;
						}
					}
				default:
					break;
				}

		sta_ptr->ms_txStats.m_pkts++;
		sta_ptr->ms_txStats.m_bytes += tx_pbuf_ptr->m_payloadLen;

		// tx auth response
		netdev_ptr = g_hybrid_nic_ptr;
		if (netdev_ptr && netdev_ptr->m_doTx_ptr)
		{
			netdev_ptr->m_doTx_ptr(netdev_ptr, tx_pbuf_ptr, e_qos_flash);
		}
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_auth: recv Auth from %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_auth: Send Authr to %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);
					 */
		return ANOS_EOK;
	}
	/**
	 * @brief ieee80211_ibss_rx_mgmt_probe_resp 接收到 去认证 帧后的处理函数
	 * @param f_bss_ptr 当前网络的描述数据结构指针
	 * @param f_pbuf_ptr anos_pktd_t f_pbuf_ptr 接收到的pbuf_ptr指针
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ieee80211_ibss_rx_mgmt_deauth(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr)
	{
		ieee80211_mgmt_frm_t *mgmt_frm_ptr;
		uint16_t reason_code;
		anos_stad_t *sta_ptr;

		if (__anos_unlikely(ibss_ptr == ANOS_NULL || pbuf_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_deauth: ibss_ptror pbuf_ptr is null\n\r");
			return ANOS_ERROR;
		}

		mgmt_frm_ptr = (ieee80211_mgmt_frm_t *)(pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr);
		if (pbuf_ptr->m_payloadLen < (sizeof(ieee80211_deauth_frmbody_t)))
		{
			LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_deauth: pbuf len err\n\r");
			return ANOS_ERROR;
		}

		if (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr != e_ibssStateAsMbr_noSlot)
			return ANOS_EOK;

		if (!anos_mac_addr_is_equal(mgmt_frm_ptr->bssid, ibss_ptr->m_bssid))
			return ANOS_EOK;

		sta_ptr = ANOS_IBSS_Find_Sta_By_Mac_Hash(ibss_ptr, mgmt_frm_ptr->src_addr);
		if (sta_ptr == ANOS_NULL)
			return ANOS_ERROR;

		ANOS_IBSS_Del_Sta_Info_Accessed(ibss_ptr, sta_ptr);
		sta_ptr->m_lastActiveTick = anos_get_stime_us();
		sta_ptr->m_accessState = e_ieee80211_accessState_detecting;
		ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_connecting;
		ANOS_IBSS_Add_Sta_Info_Accessing(ibss_ptr, sta_ptr);

		sta_ptr->ms_rxStats.m_pkts++;
		sta_ptr->ms_rxStats.m_bytes += pbuf_ptr->m_payloadLen;
		LOCAL_PRINTF("DBG: ieee80211_ibss_rx_mgmt_deauth: recv Deauth from %02x %02x %02x %02x %02x %02x\n\r",
					 mgmt_frm_ptr->src_addr[0], mgmt_frm_ptr->src_addr[1],
					 mgmt_frm_ptr->src_addr[2], mgmt_frm_ptr->src_addr[3],
					 mgmt_frm_ptr->src_addr[4], mgmt_frm_ptr->src_addr[5]);

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
