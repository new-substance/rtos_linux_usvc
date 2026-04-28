//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-21 20:42:47
 * File Name: anossta_test.c
 * Module Name: ANSO STA 测试
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-21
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
#include "anosdef.h"
#include "anosmp.h"
#include "anossta.h"
#include "anoslist.h"
#include "anostime.h"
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

	void ANOS_STAD_Test(void)
	{
		anos_stad_t *stad1, *stad2;
		anos_err_t err;

		// 测试普通分配
		stad1 = ANOS_STAD_Alloc();
		if (stad1 == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_STAD_Alloc failed\n\r");
			return;
		}
		if (stad1->m_isUsed != 1)
		{
			LOCAL_PRINTF("ERR: Allocated station should be marked as used\n\r");
			return;
		}

		// 测试临界区分配
		stad2 = ANOS_STAD_Alloc_ItMask();
		if (stad2 == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_STAD_Alloc_ItMask failed\n\r");
			return;
		}
		if (stad2->m_isUsed != 1)
		{
			LOCAL_PRINTF("ERR: Allocated station should be marked as used\n\r");
			return;
		}

		// 测试普通释放
		err = ANOS_STAD_Free(stad1);
		if (err != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_STAD_Free failed\n\r");
			return;
		}
		if (stad1->m_isUsed != 0)
		{
			LOCAL_PRINTF("ERR: Freed station should be marked as unused\n\r");
			return;
		}

		// 测试临界区释放
		err = ANOS_STAD_Free_ItMask(stad2);
		if (err != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_STAD_Free_ItMask failed\n\r");
			return;
		}
		if (stad2->m_isUsed != 0)
		{
			LOCAL_PRINTF("ERR: Freed station should be marked as unused\n\r");
			return;
		}

		// 测试分配所有站点信息块
		anos_stad_t *stations[ANOS_STATION_MAXNUM];
		int i;
		for (i = 0; i < ANOS_STATION_MAXNUM; i++)
		{
			stations[i] = ANOS_STAD_Alloc();
			if (stations[i] == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Failed to allocate all stations\n\r");
				return;
			}
		}

		// 测试超出分配
		anos_stad_t *extra_stad = ANOS_STAD_Alloc();
		if (extra_stad != ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Should not allocate more than max stations\n\r");
			return;
		}

		// 释放所有站点信息块
		for (i = 0; i < ANOS_STATION_MAXNUM; i++)
		{
			if (i == ANOS_STATION_MAXNUM)
			{
				int a = 4654;
				a++;
				;
			}
			err = ANOS_STAD_Free(stations[i]);
			if (err != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: Failed to free station\n\r");
				return;
			}
		}

		// 测试重复释放
		err = ANOS_STAD_Free(stad1);
		if (err != ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: Should not free an already freed station\n\r");
			return;
		}

		// 测试释放空指针
		err = ANOS_STAD_Free(ANOS_NULL);
		if (err != ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: Should not free a NULL pointer\n\r");
			return;
		}

		// 测试站点信息块初始化和设置
		stad1 = ANOS_STAD_Alloc();
		if (stad1->m_staId < 0 || stad1->m_staId >= ANOS_STATION_MAXNUM)
		{
			LOCAL_PRINTF("ERR: Invalid station ID\n\r");
			return;
		}
		if (stad1->m_accessState != e_ieee80211_accessState_notExist)
		{
			LOCAL_PRINTF("ERR: Incorrect initial access state\n\r");
			return;
		}
		if (stad1->m_isLinkup != ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: Incorrect initial link state\n\r");
			return;
		}
		if (stad1->ms_txStats.m_pkts != 0)
		{
			LOCAL_PRINTF("ERR: TX packets should be 0\n\r");
			return;
		}
		if (stad1->ms_rxStats.m_pkts != 0)
		{
			LOCAL_PRINTF("ERR: RX packets should be 0\n\r");
			return;
		}

		// 测试设置 MAC 地址
		uint8_t mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
		anos_stad_set_mac_addr(stad1, mac_addr);
		if (memcmp(stad1->m_macAddr, mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN) != 0)
		{
			LOCAL_PRINTF("ERR: MAC address set failed\n\r");
			return;
		}

		// 测试设置最后活跃时间戳
		anos_tick_t tick = anos_get_gtime_ms();
		anos_stad_set_last_active_tick(stad1, tick);
		if (stad1->m_lastActiveTick != tick)
		{
			LOCAL_PRINTF("ERR: Last active tick set failed\n\r");
			return;
		}

		// 测试设置连接时间戳
		anos_stad_set_connected_tick(stad1, tick);
		if (stad1->m_connectedTick != tick)
		{
			LOCAL_PRINTF("ERR: Connected tick set failed\n\r");
			return;
		}

		// 测试设置接入状态
		anos_stad_set_access_state(stad1, e_ieee80211_accessState_authenticated);
		if (stad1->m_accessState != e_ieee80211_accessState_authenticated)
		{
			LOCAL_PRINTF("ERR: Access state set failed\n\r");
			return;
		}

		// 测试基带兼容性初始化
		if (stad1->m_bbCap.me_bandCapRAT != e_bandCapRAT_ofdm40M)
		{
			LOCAL_PRINTF("ERR: Incorrect RAT band capability\n\r");
			return;
		}
		if (stad1->m_bbCap.me_bandCapCAT != e_bandCapCAT_ofdm40M)
		{
			LOCAL_PRINTF("ERR: Incorrect CAT band capability\n\r");
			return;
		}

		// 释放站点信息块
		err = ANOS_STAD_Free(stad1);
		if (err != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Failed to free station after tests\n\r");
			return;
		}

		LOCAL_PRINTF("DBG: ANOS_STAD_Test tests passed successfully\n\r");
	}

#ifdef __cplusplus
}
#endif // Compatible C++