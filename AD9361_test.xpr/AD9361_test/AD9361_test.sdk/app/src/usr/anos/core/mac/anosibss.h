//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-18 20:50:46
 * File Name: anosibss.h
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

#ifndef __ANOSIBSS_H_PROTECT
#define __ANOSIBSS_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
// #include "anosdef.h"
// #include "anos_hmacdef.h"
#include "anos80211def.h"
#include "anosnetdev.h"
#include "anosrand.h"
#include "anossta.h"
#include "anoshash.h"
#include "cryptodef.h"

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
#define IEEE80211_IBSS_SCAN_INTERVAL 100   // unit ms
#define IEEE80211_IBSS_BEACON_INTERVAL 200 // unit ms
#define IEEE80211_IBSS_CHECK_INTERVAL 2000
#define IEEE80211_IBSS_HANDSHAKING_TIMEOUT 5000 // 5S

// #define IEEE80211_IBSS_BASIC_RATE_SET_FLAG (0x80)
#define IEEE80211_IBSS_DEFAULT_SSID "Temp-IBSS"
#define IEEE80211_IBSS_AUTH_DEFAULT_KEY "my-ibss-connect-key"
/**
 * @brief 默认 Beacon 时间(us) 500ms
 */
#define ANOS_IBSS_DEFAULT_BEACON_TIME (500000U)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief IBSS 信息结构体
	 * @param m_beaconIntervalInus 信标间隔(单位:微秒),表示节点发送信标帧的时间间隔
	 * @note
	 */
	typedef struct
	{
		uint32_t m_beaconIntervalInus;

		// ...
	} anos_ibss_info_t;

	/**
	 * @brief IBSS 兼容性结构体
	 * @param m_isHTCapable 是否支持 HT(高吞吐量),表示节点是否具备高吞吐量的能力
	 * @note
	 */
	typedef struct
	{
		anos_bool_t m_isHTCapable; // 是否兼容HT

		// ...
	} anos_ibss_capabilities_t;

	/**
	 * @brief IBSS 加密结构体
	 * @param m_authAlgorithm 认证算法,用于指定使用的认证方式
	 * @param m_key 加密密钥,存储用于加密通信的密钥内容
	 * @param m_keyLen 密钥长度,表示密钥的字节数
	 * @note
	 */
	typedef struct
	{
		uint16_t m_authAlgorithm;
		uint8_t m_key[ANOS_CRYPTO_KEY_MAXLEN];
		uint32_t m_keyLen;

		// ...
	} anos_ibss_encrypt_t;

	/**
	 * @brief 作为头节点的 IBSS 状态
	 * @param e_ibssStateAsHdr_float 浮动状态,表示节点未连接或未初始化
	 * @param e_ibssStateAsHdr_connecting 连接中状态,表示节点正在建立连接
	 * @param e_ibssStateAsHdr_connect_complete 连接完成状态,表示节点已成功建立连接
	 * @note
	 */
	typedef enum
	{
		e_ibssStateAsHdr_float,			  // 浮动状态
		e_ibssStateAsHdr_connecting,	  // 连接中状态
		e_ibssStateAsHdr_connect_complete // 连接完成状态
	} anos_ibss_state_as_hdr_t;

	/**
	 * @brief 作为成员节点的 IBSS 状态
	 * @param e_ibssStateAsMbr_float 浮动状态,表示节点未连接或未初始化
	 * @param e_ibssStateAsMbr_connecting 连接中状态,表示节点正在加入网络
	 * @param e_ibssStateAsMbr_noSlot 连接但无时隙状态,表示节点已连接但未分配通信时隙
	 * @param e_ibssStateAsMbr_Sloted 连接并有时隙状态,表示节点已连接并分配了通信时隙
	 * @note
	 */
	typedef enum
	{
		e_ibssStateAsMbr_float,		 // 浮动状态
		e_ibssStateAsMbr_connecting, // 连接中状态
		e_ibssStateAsMbr_noSlot,	 // 连接但无时隙状态
		e_ibssStateAsMbr_Sloted		 // 连接并有时隙状态
	} anos_ibss_state_as_mbr_t;

	/**
	 * @brief IBSS 角色结构体
	 * @param m_role 站点角色,定义节点在 IBSS 网络中的角色类型,例如头节点或成员节点
	 * @param m_basebandCap 基带能力,描述节点的基带处理能力,影响其通信性能
	 * @param m_loaclMacAddr 本地 MAC 地址,节点的物理地址,用于在网络中唯一标识该节点
	 * @param mu_ibssState IBSS 角色状态
	 * 		@param m_ibssStateAsHdr 作为头节点的 IBSS 状态,描述节点作为网络发起者时的连接状态
	 * 		@param m_ibssStateAsMbr 作为成员节点的 IBSS 状态,描述节点作为网络成员时的连接和时隙分配状态
	 * @note 节点(站点/STA)作为头结点(Hdr)时会创建 IBSS ,而作为成员节点(Mbr)时会主动加入探测到的 IBSS
	 * 		而网络规模由 XBSP 内的 HASCH 模块指定(参数参考用户配置)
	 */
	typedef struct
	{
		anos_sta_role_t m_role;							   // 站点角色
		anos_sta_baseband_cap_t m_basebandCap;			   // 基带能力
		uint8_t m_loaclMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 本地 MAC 地址
		uint8_t sta_level;								   // IBSS 站点等级
		union
		{
			anos_ibss_state_as_hdr_t m_ibssStateAsHdr;
			anos_ibss_state_as_mbr_t m_ibssStateAsMbr;
		} mu_ibssState; // IBSS 角色状态

		// ...
	} anos_ibss_role_t;

	/**
	 * @brief IBSS 结构体,用于定义和管理独立基本服务集(IBSS)网络的配置和状态
	 * @param m_bssid BSSID(基本服务集标识符),标识 IBSS 网络的唯一地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义
	 * @param m_ssid SSID(服务集标识符),表示 IBSS 网络的名称,长度上限为 IEEE80211_SSID_MAXLEN
	 * @param m_ibssStaTable_ptr IBSS 站点哈希表指针,用于存储网络中所有站点的状态信息,类型为 anos_hash_table_t*
	 * 							维护此表时有遍历需求,因此需要支持遍历功能的哈希函数
	 * @param m_ibssInfo IBSS 信息,包含网络的基本配置参数(如信标间隔),类型为 anos_ibss_info_t
	 * @param m_capabilities IBSS 兼容性,描述网络的兼容性能力(如是否支持高吞吐量),类型为 anos_ibss_capabilities_t
	 * @param m_encryption IBSS 加密,包含网络的加密配置(如认证算法和密钥),类型为 anos_ibss_encrypt_t
	 * @param m_staRole IBSS 角色,定义当前节点在网络中的角色和状态(如头节点或成员节点),类型为 anos_ibss_role_t
	 * @note 当第一个节点创建 IBSS 网络时,会生成一个 BSSID,通常基于本地 MAC 地址随机化生成.
	 *       本结构体整合了 IBSS 网络的核心配置和运行时状态.
	 */
	typedef struct
	{
		uint8_t m_bssid[ANOS_HIGH_MAC_ADDR_MAXLEN]; // BSSID,网络唯一标识符
		uint8_t m_ssid[IEEE80211_SSID_MAXLEN];		// SSID,网络名称

		anos_hash_table_t *m_ibssStaTable_ptr;	 // IBSS 站点哈希表指针
		anos_list_t m_ibssStaList;				 // IBSS 站点链表
		anos_ibss_info_t m_ibssInfo;			 // IBSS 信息
		anos_ibss_capabilities_t m_capabilities; // IBSS 兼容性
		anos_ibss_encrypt_t m_encryption;		 // IBSS 加密
		anos_ibss_role_t m_staRole;				 // IBSS 角色
		anos_bool_t enable_beacon;
		anos_bool_t enable_slot;
	} anos_ibss_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/
	extern const uint8_t fg_zeroMacAddr[];
	extern anos_ibss_t g_anos_ibss0;
	extern anos_list_t g_beacon_list;

	extern uint64_t g_beacon_timestamp;
	extern uint32_t g_best_beacon_rank;
	extern uint8_t fg_dest_arr[6];

	extern uint32_t handshaking_cnt;
	extern volatile uint32_t gl_linked_sta_num;
	extern anos_err_t ANOS_IBSS_Config_Init(anos_ibss_t *f_ibss_ptr,
											uint32_t f_hashTableSize,
											anos_sta_baseband_cap_t f_basebandCap,
											uint8_t *f_localMacAddr);

	extern anos_err_t ANOS_IBSS_Add_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_err_t ANOS_IBSS_Del_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_err_t ANOS_IBSS_Find_Sta_Info_Accessing(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_err_t ANOS_IBSS_Add_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_err_t ANOS_IBSS_Del_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_err_t ANOS_IBSS_Find_Sta_Info_Accessed(anos_ibss_t *f_ibss_ptr, anos_stad_t *f_staInfo_ptr);
	extern anos_stad_t *ANOS_IBSS_Find_Sta_By_Mac_Hash(anos_ibss_t *f_ibss_ptr, const uint8_t macAddr[6]);
	extern anos_stad_t *ANOS_IBSS_Find_Sta_By_Mac(anos_ibss_t *f_ibss_ptr, const uint8_t macAddr[6]);

	extern anos_err_t ieee80211_ibss_create_ibss(anos_ibss_t *ibss_ptr);
	extern anos_err_t ieee80211_ibss_active_join_ibss(anos_ibss_t *ibss_ptr);

	extern anos_err_t ieee80211_ibss_start_link(anos_ibss_t *ibss_ptr, const uint8_t *addr_ptr);
	extern anos_err_t ieee80211_ibss_rx_mgmt_deauth(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr);
	extern anos_err_t ieee80211_ibss_rx_mgmt_auth(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr);
	extern anos_err_t ieee80211_ibss_rx_mgmt_probe_resp(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr);
	extern anos_err_t ieee80211_ibss_mgmt_probe_req(anos_ibss_t *f_bss_ptr, const anos_pktd_t *f_pbuf_ptr);
	extern anos_err_t ieee80211_ibss_rx_mgmt_beacon(anos_ibss_t *ibss_ptr, anos_pktd_t *pbuf_ptr);
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSIBSS_H_PROTECT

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
