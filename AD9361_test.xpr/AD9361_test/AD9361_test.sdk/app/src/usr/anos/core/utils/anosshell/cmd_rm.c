//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-04 19:46:39
 * File Name: cmd_rm.c
 * Module Name: ANOS Resource Monitor
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-04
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
#include "cmd_rm.h"
#include "anosmp.h"
#include "elcmd.h"
#include "elio.h"
#include "anosnetdev.h"
#include "anos_dump.h"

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

	static el_cmdd_1p_t fg_anos_cmd_rm;
	static el_para_type_t fg_anos_cmd_rm_pType[] = {e_elParaType_string, e_elParaType_string, 0, 0, 0, 0, 0, 0};
	const char fg_anos_cmd_rm_help[] = "Watch ANOS Sys Resource";

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void anos_cmd_rm_call(void *f_type_ptr, void *f_para_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static void anos_cmd_rm_call(void *f_type_ptr, void *f_para_ptr)
	{
		char *type = (uint8_t *)f_type_ptr;
		char *para = (uint8_t *)f_para_ptr;
		uint32_t typeLen = strlen(f_type_ptr);
		uint32_t paraLen = strlen(f_para_ptr);

		if (strncmp(f_type_ptr, "pktd", typeLen) == 0)
		{
			if (strncmp(f_para_ptr, "remain", paraLen) == 0)
			{
				LOCAL_PRINTF("pktd remain [%d]\n\r", g_anosPktd_mpd.m_blockFreeNum);
				return;
			}
			if (strncmp(f_para_ptr, "src", paraLen) == 0)
			{
				ANOS_Pktd_Resource();
				return;
			}
		}

		if (strncmp(f_type_ptr, "ndev", typeLen) == 0)
		{
			if (strncmp(f_para_ptr, "e0", paraLen) == 0)
			{
				ANOS_Netdev_Dump(g_eth0_nic_ptr);
				return;
			}
			if (strncmp(f_para_ptr, "e1", paraLen) == 0)
			{
				ANOS_Netdev_Dump(g_eth1_nic_ptr);
				return;
			}
			if (strncmp(f_para_ptr, "ha", paraLen) == 0)
			{
				ANOS_Netdev_Dump(g_hybrid_nic_ptr);
				return;
			}
		}

		if (strncmp(f_type_ptr, "time", typeLen) == 0)
		{
			if (strncmp(f_para_ptr, "now", paraLen) == 0)
			{
				ANOS_Time_Dump();
				return;
			}
		}

		if (strncmp(f_type_ptr, "sgdma", typeLen) == 0)
		{
			if (strncmp(f_para_ptr, "itinfo", paraLen) == 0)
			{
				ANOS_SGDMA_It_Info_Dump();
				return;
			}
		}

		if (strncmp(f_type_ptr, "stad", typeLen) == 0)
		{
			if (strncmp(f_para_ptr, "hash", paraLen) == 0)
			{
				ANOS_STAD_Accessed_Dump(ANOS_FALSE);
				return;
			}
			if (strncmp(f_para_ptr, "hashv", paraLen) == 0)
			{
				ANOS_STAD_Accessed_Dump(ANOS_TRUE);
				return;
			}
		}
		
		return;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	anos_err_t anos_cmd_rm_init(void)
	{
		el_err_t r_el = e_el_eok;
		r_el |= el_cmd_reg(&fg_anos_cmd_rm,
						   "rm",
						   e_elCmdType_call,
						   anos_cmd_rm_call,
						   fg_anos_cmd_rm_help,
						   2,
						   fg_anos_cmd_rm_pType);
		if (r_el != e_el_eok)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++