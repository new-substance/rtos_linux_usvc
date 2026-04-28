//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-19 10:25:14
 * File Name: anossta_dump.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-19
 * ------------------
 * Description:
 * 格式化打印STA信息
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anos_stadump.h"
#include "anossta.h"
#include "anosibss.h"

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

	// RAT 和 CAT 模式字符串映射
	const char *rat_mode_str[] = {
		"None", "OFDM-20M", "OFDM-40M", "OFDM-80M", "OFDM-160M",
		"Chirp-20M", "Chirp-25M", "DSSS-20M", "FDSSS-81.88M", "SC-2M"};
	const char *cat_mode_str[] = {
		"None", "OFDM-20M", "OFDM-40M", "OFDM-80M", "OFDM-160M",
		"Chirp-20M", "Chirp-25M", "DSSS-20M", "FDSSS-81.88M", "SC-2M"};

	/**
	 * @brief 打印单个站点信息
	 * @param f_staInfo_ptr 指向站点信息结构体的指针
	 * @param verbose 是否启用详细模式 (true 为详细模式, false 为简略模式)
	 */
	void ANOS_STAD_Info_Dump(anos_stad_t *f_staInfo_ptr, anos_bool_t verbose)
	{
		if (f_staInfo_ptr == NULL)
		{
			LOCAL_PRINTF("Error: Null pointer provided to ANOS_STAD_Info_Dump\n\r");
			return;
		}

		// MAC 地址和站点 ID
		LOCAL_PRINTF("MAC Address  : %02X:%02X:%02X:%02X:%02X:%02X\n\r",
					 f_staInfo_ptr->m_macAddr[0], f_staInfo_ptr->m_macAddr[1],
					 f_staInfo_ptr->m_macAddr[2], f_staInfo_ptr->m_macAddr[3],
					 f_staInfo_ptr->m_macAddr[4], f_staInfo_ptr->m_macAddr[5]);
		LOCAL_PRINTF("Station ID   : %-10d\n\r", (uint32_t)f_staInfo_ptr->m_staId);

		// 简略模式只显示基本信息
		if (!verbose)
		{
			LOCAL_PRINTF("Link Status  : %-10s\n\r",
						 f_staInfo_ptr->m_isLinkup ? "Connected" : "Disconnected");
			LOCAL_PRINTF("RAT Mode     : %-20s\n\r", rat_mode_str[f_staInfo_ptr->m_bbCap.me_bandCapRAT]);
			LOCAL_PRINTF("CAT Mode     : %-20s\n\r", cat_mode_str[f_staInfo_ptr->m_bbCap.me_bandCapCAT]);
			return;
		}

		// 详细模式显示所有信息
		LOCAL_PRINTF("Link Status  : %-10s\n\r",
					 f_staInfo_ptr->m_isLinkup ? "Connected" : "Disconnected");
		LOCAL_PRINTF("RAT Mode     : %-20s\n\r", rat_mode_str[f_staInfo_ptr->m_bbCap.me_bandCapRAT]);
		LOCAL_PRINTF("CAT Mode     : %-20s\n\r", cat_mode_str[f_staInfo_ptr->m_bbCap.me_bandCapCAT]);
		LOCAL_PRINTF("Last Active  : %-10d\n\r", (uint32_t)f_staInfo_ptr->m_lastActiveTick);
		LOCAL_PRINTF("Connected At : %-10d\n\r", (uint32_t)f_staInfo_ptr->m_connectedTick);
		LOCAL_PRINTF("Access State : %-10d\n\r", f_staInfo_ptr->m_accessState);

		// 发送统计
		LOCAL_PRINTF("TX Stats     : Packets: %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_txStats.m_pkts);
		LOCAL_PRINTF("             : Bytes:   %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_txStats.m_bytes);
		LOCAL_PRINTF("             : Retrans: %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_txStats.m_retransPkts);

		// 接收统计
		LOCAL_PRINTF("RX Stats     : Packets: %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_rxStats.m_pkts);
		LOCAL_PRINTF("             : Bytes:   %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_rxStats.m_bytes);
		LOCAL_PRINTF("             : Drops:   %-15d\n\r", (uint32_t)f_staInfo_ptr->ms_rxStats.m_dropPkts);
	}

	/**
	 * @brief 查看站点哈希表(已接入表)
	 * @param verbose 是否启用详细模式 (true 为详细模式, false 为简略模式)
	 * @return None
	 * @note 详细模式: 输出较为详细的站点信息
	 *       简略模式: 仅输出站点ID和MAC地址以及连接状态
	 */
	void ANOS_STAD_Accessed_Dump(anos_bool_t verbose)
	{
		anos_err_t r;
		anos_hash_node_t *it_hashNode_ptr = ANOS_NULL;
		anos_hash_node_t *tmp_hashNode_ptr = ANOS_NULL;
		anos_stad_t *thisStad_ptr = ANOS_NULL;

		_critical_sec_start();
		anos_hash_table_foreach_safe(g_anos_ibss0.m_ibssStaTable_ptr, it_hashNode_ptr, tmp_hashNode_ptr)
		{
			thisStad_ptr = (anos_stad_t *)it_hashNode_ptr->m_val_ptr;
			if (thisStad_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: STAD_List_Dump: STAD Invalid\n\r");
				continue;
			}

			if (verbose == ANOS_TRUE)
			{
				// 详细模式:输出所有字段
				LOCAL_PRINTF("STA [ID: %u]\n\r", thisStad_ptr->m_staId);
				LOCAL_PRINTF("    Used: %s\n\r", thisStad_ptr->m_isUsed ? "Y" : "N");
				LOCAL_PRINTF("    MAC: %02x:%02x:%02x:%02x:%02x:%02x\n\r",
							 thisStad_ptr->m_macAddr[0], thisStad_ptr->m_macAddr[1],
							 thisStad_ptr->m_macAddr[2], thisStad_ptr->m_macAddr[3],
							 thisStad_ptr->m_macAddr[4], thisStad_ptr->m_macAddr[5]);

				// 基带兼容性
				const char *rat, *cat;
				switch (thisStad_ptr->m_bbCap.me_bandCapRAT)
				{
				case e_bandCapRAT_none:
					rat = "none";
					break;
				case e_bandCapRAT_ofdm20M:
					rat = "ofdm20M";
					break;
				case e_bandCapRAT_ofdm40M:
					rat = "ofdm40M";
					break;
				case e_bandCapRAT_ofdm80M:
					rat = "ofdm80M";
					break;
				case e_bandCapRAT_ofdm160M:
					rat = "ofdm160M";
					break;
				case e_bandCapRAT_chirp20M:
					rat = "chirp20M";
					break;
				case e_bandCapRAT_chirp25M:
					rat = "chirp25M";
					break;
				case e_bandCapRAT_dsss20M:
					rat = "dsss20M";
					break;
				case e_bandCapRAT_fdsss81M88:
					rat = "fdsss81M88";
					break;
				case e_bandCapRAT_sc2M:
					rat = "sc2M";
					break;
				default:
					rat = "unk";
					break;
				}
				switch (thisStad_ptr->m_bbCap.me_bandCapCAT)
				{
				case e_bandCapCAT_none:
					cat = "none";
					break;
				case e_bandCapCAT_ofdm20M:
					cat = "ofdm20M";
					break;
				case e_bandCapCAT_ofdm40M:
					cat = "ofdm40M";
					break;
				case e_bandCapCAT_ofdm80M:
					cat = "ofdm80M";
					break;
				case e_bandCapCAT_ofdm160M:
					cat = "ofdm160M";
					break;
				case e_bandCapCAT_chirp20M:
					cat = "chirp20M";
					break;
				case e_bandCapCAT_chirp25M:
					cat = "chirp25M";
					break;
				case e_bandCapCAT_dsss20M:
					cat = "dsss20M";
					break;
				case e_bandCapCAT_fdsss81M88:
					cat = "fdsss81M88";
					break;
				case e_bandCapCAT_sc2M:
					cat = "sc2M";
					break;
				default:
					cat = "unk";
					break;
				}
				LOCAL_PRINTF("    BB: RAT=%s,CAT=%s\n\r", rat, cat);

				// 时间戳
				LOCAL_PRINTF("    LastAct: %u:%u Tick\n\r",
							 (uint32_t)(thisStad_ptr->m_lastActiveTick >> 32),
							 (uint32_t)thisStad_ptr->m_lastActiveTick);
				LOCAL_PRINTF("    Conn: %u:%u Tick\n\r",
							 (uint32_t)(thisStad_ptr->m_connectedTick >> 32),
							 (uint32_t)thisStad_ptr->m_connectedTick);

				// 接入状态
				const char *acc;
				switch (thisStad_ptr->m_accessState)
				{
				case e_ieee80211_accessState_notExist:
					acc = "not_exist";
					break;
				case e_ieee80211_accessState_detecting:
					acc = "detecting";
					break;
				case e_ieee80211_accessState_detected:
					acc = "detected";
					break;
				case e_ieee80211_accessState_synchronizing:
					acc = "syncing";
					break;
				case e_ieee80211_accessState_synchronized:
					acc = "synced";
					break;
				case e_ieee80211_accessState_authenticating:
					acc = "authing";
					break;
				case e_ieee80211_accessState_authenticated:
					acc = "auth";
					break;
				default:
					acc = "unk";
					break;
				}
				LOCAL_PRINTF("    Acc: %s\n\r", acc);

				// 链路状态
				LOCAL_PRINTF("    Link: %s\n\r", thisStad_ptr->m_isLinkup ? "Up" : "Down");
			}
			else
			{
				// 简略模式:仅输出 ID MAC 和连接状态
				LOCAL_PRINTF("STA [ID: %u] MAC: %02x:%02x:%02x:%02x:%02x:%02x Link: %s\n\r",
							 thisStad_ptr->m_staId,
							 thisStad_ptr->m_macAddr[0], thisStad_ptr->m_macAddr[1],
							 thisStad_ptr->m_macAddr[2], thisStad_ptr->m_macAddr[3],
							 thisStad_ptr->m_macAddr[4], thisStad_ptr->m_macAddr[5],
							 thisStad_ptr->m_isLinkup ? "Up" : "Down");
			}
		}
		_critical_sec_end();

		return;
	}

	/**
	 * @brief 查看站点链表(正在接入中表)
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	void ANOS_STAD_Accessing_Dump(anos_bool_t verbose)
	{
	}

#ifdef __cplusplus
}
#endif // Compatible C++