//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-17 17:58:54
 * File Name: anossta.h
 * Module Name: ANOS Station
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-17
 * ------------------
 * Description:
 * ANOS 站点API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSSTA_H_PROTECT
#define __ANOSSTA_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anos80211def.h"
#include "anos_hmacdef.h"
#include "anoslist.h"
#include "anostime.h"
#include "anosmutex.h"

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

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 站点基带兼容性
	 * @param e_bandCapRAT/CAT_none 无 RAT/CAT 模式
	 * @param e_bandCapRAT/CAT_ofdm20M OFDM-20M
	 * @param e_bandCapRAT/CAT_ofdm40M OFDM-40M
	 * @param e_bandCapRAT/CAT_ofdm80M OFDM-80M
	 * @param e_bandCapRAT/CAT_ofdm160M OFDM-160M
	 * @param e_bandCapRAT/CAT_chirp20M 啁啾-20M
	 * @param e_bandCapRAT/CAT_chirp25M 啁啾-25M
	 * @param e_bandCapRAT/CAT_dsss20M 直扩-20M
	 * @param e_bandCapRAT/CAT_fdsss81M88 小数倍直扩-81.88M
	 * @param e_bandCapRAT/CAT_sc2M 单载波-2M
	 * @note 该结构体定义了站点基带支持的调制方式和带宽能力
	 * 		me_bandCapRAT 表示站点 RAT时隙 支持的基带类型
	 * 		me_bandCapCAT 表示站点 CAT时隙 支持的基带类型
	 */
	typedef struct
	{
		enum
		{
			e_bandCapRAT_none = 0,	 // 无 RAT 模式
			e_bandCapRAT_ofdm20M,	 // OFDM,20MHz带宽
			e_bandCapRAT_ofdm40M,	 // OFDM,40MHz带宽
			e_bandCapRAT_ofdm80M,	 // OFDM,80MHz带宽
			e_bandCapRAT_ofdm160M,	 // OFDM,160MHz带宽
			e_bandCapRAT_chirp20M,	 // 啁啾调制,20MHz带宽
			e_bandCapRAT_chirp25M,	 // 啁啾调制,25MHz带宽
			e_bandCapRAT_dsss20M,	 // 直接序列扩频,20MHz带宽
			e_bandCapRAT_fdsss81M88, // 小数倍直接序列扩频,81.88MHz带宽
			e_bandCapRAT_sc2M		 // 单载波调制,2MHz带宽
		} me_bandCapRAT;
		enum
		{
			e_bandCapCAT_none = 0,	 // 无 CAT 模式
			e_bandCapCAT_ofdm20M,	 // 支持 OFDM,20MHz带宽
			e_bandCapCAT_ofdm40M,	 // 支持 OFDM,40MHz带宽
			e_bandCapCAT_ofdm80M,	 // 支持 OFDM,80MHz带宽
			e_bandCapCAT_ofdm160M,	 // 支持 OFDM,160MHz带宽
			e_bandCapCAT_chirp20M,	 // 支持啁啾调制,20MHz带宽
			e_bandCapCAT_chirp25M,	 // 支持啁啾调制,25MHz带宽
			e_bandCapCAT_dsss20M,	 // 支持直接序列扩频,20MHz带宽
			e_bandCapCAT_fdsss81M88, // 支持小数倍直接序列扩频,81.88MHz带宽
			e_bandCapCAT_sc2M		 // 支持单载波调制,2MHz带宽
		} me_bandCapCAT;

	} anos_sta_baseband_cap_t;

	/**
	 * @brief 站点角色
	 * @param e_staRole_none 无角色(未初始化时)
	 * @param e_staRole_header 头节点
	 * @param e_staRole_member 成员节点
	 * @note 节点之间是对等的 相似的,头与成员的区分只是为了更好地规定
	 * 		包的流向,方便管理
	 */
	typedef enum
	{
		e_staRole_none = 0,
		e_staRole_header,
		e_staRole_member
	} anos_sta_role_t;

	/**
	 * @brief ANOS 站点信息结构体
	 * @param m_stadNode 站点链表节点,用于将站点加入链表管理
	 * @param m_staId 站点ID,本地唯一标识站点
	 * @param m_macAddr 站点的 MAC 地址,长度由 ANOS_HIGH_MAC_ADDR_MAXLEN 定义
	 * @param m_bbCap 站点基带兼容性,描述站点支持的调制方式和带宽
	 * @param m_lastActiveTick 站点最后活跃时间戳,用于检测站点存活状态
	 * @param m_connectedTick 站点连接时间戳,记录站点首次连接的时间
	 * @param m_accessState 站点接入状态,基于 IEEE 802.11 协议的状态机
	 * @param m_isLinkup 站点链路状态,指示当前是否与网络连接
	 * @param ms_txStats 发送统计信息,包含发送包数 字节数和重传包数
	 * @param ms_rxStats 接收统计信息,包含接收包数 字节数和丢弃包数
	 */
	typedef struct
	{
		anos_list_t m_stadNode; // 站点链表节点,用于链表管理

		anos_bool_t m_isUsed;						  // 是否已使用
		const uint32_t m_staId;						  // 站点ID,本地唯一标识站点
		uint8_t m_macAddr[ANOS_HIGH_MAC_ADDR_MAXLEN]; // MAC 地址,唯一标识站点
		uint8_t sta_level;							  // 站点等级

		// 站点状态
		anos_sta_baseband_cap_t m_bbCap;		// 基带兼容性
		anos_tick_t m_lastActiveTick;			// 最后活跃时间戳
		anos_tick_t m_connectedTick;			// 连接时间戳
		ieee80211_access_state_t m_accessState; // 接入状态
		anos_bool_t m_isLinkup;					// 链路状态(true 表示连接,false 表示断开)

		// 加密相关(略)
		// -加密相关结构体(未定义,待补充)

		/**
		 * @brief 发送统计
		 * @param m_pkts 发送包数,记录站点发送的总数据包数量
		 * @param m_bytes 发送字节数,记录站点发送的总字节数
		 * @param m_retransPkts 重传包数,记录因丢包或错误而重传的包数
		 */
		struct
		{
			uint64_t m_pkts;		// 发送包数
			uint64_t m_bytes;		// 发送字节数
			uint64_t m_retransPkts; // 重传包数
		} ms_txStats;				// 发送统计结构体

		/**
		 * @brief 接收统计
		 * @param m_pkts 接收包数,记录站点接收的总数据包数量
		 * @param m_bytes 接收字节数,记录站点接收的总字节数
		 * @param m_dropPkts 丢弃包数,记录因错误或缓冲溢出而丢弃的包数
		 */
		struct
		{
			uint64_t m_pkts;	 // 接收包数
			uint64_t m_bytes;	 // 接收字节数
			uint64_t m_dropPkts; // 丢弃包数
		} ms_rxStats;			 // 接收统计结构体

	} anos_stad_t;

/**
 * @brief anos_stad_set_access_state
 * @param f_stad_ptr 站点信息描述符
 * @param f_access_state 接入状态
 *        有效参数:
 * 			- \b e_ieee80211_accessState_notexist 站点不存在,通常作为初始或移除时的状态 (必要)
 *			- \b e_ieee80211_accessState_detecting 站点正在检测网络,扫描阶段 (必要)
 *			- \b e_ieee80211_accessState_detected 站点已检测到网络,确认存在可用网络 (必要)
 *			- \b e_ieee80211_accessState_synchronizing 站点正在与网络同步时间 (必要)
 *			- \b e_ieee80211_accessState_synchronized 站点已完成时间同步 (必要)
 *			- \b e_ieee80211_accessState_authenticating 站点正在与网络认证 (必要)
 *			- \b e_ieee80211_accessState_authenticated 站点已完成认证 (必要)
 * @note 设置接入状态
 */
#define anos_stad_set_access_state(f_stad_ptr, f_access_state) ((f_stad_ptr)->m_accessState = (f_access_state))

	/**
	 * @brief 设置MAC地址
	 * @param f_stad_ptr 站点信息描述符
	 * @param f_mac_addr MAC地址值
	 * @note 将指定的MAC地址赋值给站点信息结构体中的m_macAddr字段
	 */

	ANOS_INLINE void anos_stad_set_mac_addr(anos_stad_t *f_stad_ptr, uint8_t *f_mac_addr)
	{
		uint8_t ix;
		for (ix = 0; ix < ANOS_HIGH_MAC_ADDR_MAXLEN; ix++)
		{
			f_stad_ptr->m_macAddr[ix] = f_mac_addr[ix];
		}
		return;
	}

/**
 * @brief 设置最后活跃时间戳
 * @param f_stad_ptr 站点信息描述符
 * @param f_lastActiveTick 最后活跃时间戳值
 * @note 将指定的时间戳赋值给站点信息结构体中的m_lastActiveTick字段,用于记录站点的最近活动时间
 */
#define anos_stad_set_last_active_tick(f_stad_ptr, f_lastActiveTick) ((f_stad_ptr)->m_lastActiveTick = (f_lastActiveTick))

/**
 * @brief 设置连接时间戳
 * @param f_stad_ptr 站点信息描述符
 * @param f_connectedTick 连接时间戳值
 * @note 将指定的时间戳赋值给站点信息结构体中的m_connectedTick字段,用于记录站点建立连接的时间
 */
#define anos_stad_set_connected_tick(f_stad_ptr, f_connectedTick) ((f_stad_ptr)->m_connectedTick = (f_connectedTick))

	/**
	 * @brief 站点信息 链表操作
	 */

#define anos_stad_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_stad_t, m_stadNode)
#define anos_stad_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_stad_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_stad_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_stad_t, m_stadNode, (c_iterator_ptr), (tmpC_ptr))
	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_list_t g_anos_stadPoolList;
	extern anos_list_t *g_anos_stadPoolList_ptr;

	extern anos_err_t ANOS_STAD_Init(void);
	extern anos_stad_t *ANOS_STAD_Alloc(void);							 //(In It) ItEn
	extern anos_err_t ANOS_STAD_Free(anos_stad_t *f_staInfo_ptr);		 //(In It) ItEn
	extern anos_stad_t *ANOS_STAD_Alloc_ItMask(void);					 //(Out It) ItMask
	extern anos_err_t ANOS_STAD_Free_ItMask(anos_stad_t *f_staInfo_ptr); //(Out It) ItMask

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSSTA_H_PROTECT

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