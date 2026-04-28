//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-19 10:25:14
 * File Name: anossta.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-19
 * ------------------
 * Description:
 * 站点信息API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anossta.h"
#include "anoslist.h"
#include "anosmp.h"
#include "anoscore.h"
#include "anos_hmacdef.h"
#include "anossmm.h"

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

	// 全局STA信息在IBSS内定义

	// STA信息池子
	anos_list_t g_anos_stadPoolList;
	anos_list_t *g_anos_stadPoolList_ptr;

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
	 * @brief 初始化站点信息管理系统
	 * @return ANOS_EOK 初始化成功,ANOS_ERROR 初始化失败
	 * @note 此函数初始化全局站点信息池链表 `g_anos_stadPoolList`,并将所有站点信息块添加到链表中.
	 *       需要在系统启动时调用一次,且确保 `g_anosStad_mpd` 已正确配置.
	 */
	anos_err_t ANOS_STAD_Init(void)
	{
		ANOS_DASSERT(sizeof(anos_stad_t) < ANOS_STATION_INFO_SIZE,
					 "ERR: STATION_INFO Size is too Large !\n\r",
					 ANOS_EASSERT);

		anos_stad_t *stad_tmp_ptr;
		uint8_t *u8_stad_tmp_ptr;
		uint32_t ix = 0;

		u8_stad_tmp_ptr = g_anosStad_mpd.m_baseAddr;

		//* 初始化STAD池子链表头
		g_anos_stadPoolList_ptr = &g_anos_stadPoolList;
		anos_list_init(g_anos_stadPoolList_ptr);

		//* 清零STAD内存
		memset(u8_stad_tmp_ptr, 0, g_anosStad_mpd.m_totalSize);

		//* STAD初始化
		for (ix = 0; ix < g_anosStad_mpd.m_blockTotalNum; ix++)
		{
			stad_tmp_ptr = (anos_stad_t *)u8_stad_tmp_ptr;

			ANOS_LIST_INIT_NODE(&(stad_tmp_ptr->m_stadNode));
			stad_tmp_ptr->m_isUsed = 0;
			(*((uint32_t *)(&(stad_tmp_ptr->m_staId)))) = ix;
			memset(stad_tmp_ptr->m_macAddr, 0, ANOS_HIGH_MAC_ADDR_MAXLEN);
			stad_tmp_ptr->m_bbCap.me_bandCapCAT = e_bandCapRAT_ofdm40M;
			stad_tmp_ptr->m_bbCap.me_bandCapRAT = e_bandCapCAT_ofdm40M;
			stad_tmp_ptr->m_lastActiveTick = 0;
			stad_tmp_ptr->m_connectedTick = 0;
			stad_tmp_ptr->m_accessState = e_ieee80211_accessState_notExist;
			stad_tmp_ptr->m_isLinkup = ANOS_FALSE;
			stad_tmp_ptr->ms_txStats.m_bytes = 0;
			stad_tmp_ptr->ms_txStats.m_pkts = 0;
			stad_tmp_ptr->ms_txStats.m_retransPkts = 0;
			stad_tmp_ptr->ms_rxStats.m_bytes = 0;
			stad_tmp_ptr->ms_rxStats.m_pkts = 0;
			stad_tmp_ptr->ms_rxStats.m_dropPkts = 0;
			stad_tmp_ptr->sta_level = 255;
			anos_stad_list_add_tail(g_anos_stadPoolList_ptr, &(stad_tmp_ptr->m_stadNode));

			u8_stad_tmp_ptr += ANOS_STAD_PER_SIZE;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 分配一个站点信息块
	 * @return 成功时返回站点信息块指针,失败时返回 ANOS_NULL
	 * @note 从站点信息池链表中取出一个未使用的站点信息块,并将其标记为已使用.
	 *       如果池中无可用块,则返回 ANOS_NULL.
	 */
	anos_stad_t *ANOS_STAD_Alloc(void)
	{
		anos_stad_t *r_stad_ptr;
		anos_list_t *tmpNode_ptr;

		tmpNode_ptr = anos_stad_list_pop_head(g_anos_stadPoolList_ptr);
		if (tmpNode_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Alloc stad list_pop_head Error, stad Pool used out!\n\r");
			return ANOS_NULL;
		}

		r_stad_ptr = anos_stad_list_entry(tmpNode_ptr);
		if (r_stad_ptr->m_isUsed == 1)
		{
			LOCAL_PRINTF("ERR: Alloc an Used Stad Error!\n\r");
			return ANOS_NULL;
		}
		r_stad_ptr->m_isUsed = 1;

		return r_stad_ptr;
	}

	/**
	 * @brief 释放一个站点信息块
	 * @param f_staInfo_ptr 要释放的站点信息块指针
	 * @return ANOS_EOK 释放成功,ANOS_ERROR 释放失败(例如传入空指针或块未被使用)
	 * @note 将站点信息块标记为未使用,重置其字段,并将其放回站点信息池链表.
	 *       如果传入指针无效或块状态异常,则返回错误.
	 */
	anos_err_t ANOS_STAD_Free(anos_stad_t *f_stad_ptr) //(In It) ItEn
	{
		if (f_stad_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Free An Empty stad Error!\n\r");
			return ANOS_ERROR;
		}
		if (f_stad_ptr->m_isUsed != 1)
		{
			LOCAL_PRINTF("ERR: Free An Used stad Error!\n\r");
			return ANOS_ERROR;
		}
		if (!(f_stad_ptr->m_staId >= 0 && f_stad_ptr->m_staId < ANOS_STATION_MAXNUM))
		{
			LOCAL_PRINTF("ERR: Free An Unknow stad Error!\n\r");
			return ANOS_ERROR;
		}

		// ANOS_LIST_INIT_NODE(&(f_stad_ptr->m_stadNode));
		f_stad_ptr->m_isUsed = 0;
		// (*((uint32_t *)(&(f_stad_ptr->m_staId)))) = ix;
		memset(f_stad_ptr->m_macAddr, 0, ANOS_HIGH_MAC_ADDR_MAXLEN);
		f_stad_ptr->m_bbCap.me_bandCapCAT = e_bandCapRAT_ofdm40M;
		f_stad_ptr->m_bbCap.me_bandCapRAT = e_bandCapCAT_ofdm40M;
		f_stad_ptr->m_lastActiveTick = 0;
		f_stad_ptr->m_connectedTick = 0;
		f_stad_ptr->m_accessState = e_ieee80211_accessState_notExist;
		f_stad_ptr->m_isLinkup = ANOS_FALSE;
		f_stad_ptr->ms_txStats.m_bytes = 0;
		f_stad_ptr->ms_txStats.m_pkts = 0;
		f_stad_ptr->ms_txStats.m_retransPkts = 0;
		f_stad_ptr->ms_rxStats.m_bytes = 0;
		f_stad_ptr->ms_rxStats.m_pkts = 0;
		f_stad_ptr->ms_rxStats.m_dropPkts = 0;
		anos_stad_list_add_tail(g_anos_stadPoolList_ptr, &(f_stad_ptr->m_stadNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 在临界区内分配一个站点信息块
	 * @return 成功时返回站点信息块指针,失败时返回 ANOS_NULL
	 * @note 此函数通过调用 `ANOS_STAD_Alloc` 并在临界区内执行,确保线程安全.
	 *       适用于多线程环境.
	 */
	anos_stad_t *ANOS_STAD_Alloc_ItMask(void) //(Out It) ItMask
	{
		anos_stad_t *r_stad_ptr;
		_critical_sec_start();
		r_stad_ptr = ANOS_STAD_Alloc();
		_critical_sec_end();

		return r_stad_ptr;
	}

	/**
	 * @brief 在临界区内释放一个站点信息块
	 * @param f_staInfo_ptr 要释放的站点信息块指针
	 * @return ANOS_EOK 释放成功,ANOS_ERROR 释放失败
	 * @note 此函数通过调用 `ANOS_STAD_Free` 并在临界区内执行,确保线程安全.
	 *       适用于多线程环境.
	 */
	anos_err_t ANOS_STAD_Free_ItMask(anos_stad_t *f_stad_ptr) //(Out It) ItMask
	{
		anos_err_t r;
		_critical_sec_start();
		r = ANOS_STAD_Free(f_stad_ptr);
		_critical_sec_end();
		return r;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
