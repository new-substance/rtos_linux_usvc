//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-15 12:25:14
 * File Name: usvcdump.c
 * Module Name: 微服务信息输出
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-15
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
#include "anos_usvcdump.h"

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

	/**
	 * @brief 将微服务类型枚举值转换为字符串
	 * @param type 微服务类型枚举值 (anos_usvc_type_t)
	 * @return const char* 对应的类型字符串,若类型无效则返回 "unknown"
	 * @note 该函数用于调试或日志记录,将枚举值转换为人类可读的字符串:
	 *       - 未经过测试,使用前需验证功能
	 *       - 返回的字符串为静态常量,不应修改
	 */
	static const char *GetSvcTypeStr(anos_usvc_type_t type)
	{
		switch (type)
		{
		case e_uSvcType_none:
			return "none";
		case e_uSvcType_nic:
			return "nic";
		case e_uSvcType_ethtrx:
			return "pkttrx";
		case e_uSvcType_nstack:
			return "nstack";
		case e_uSvcType_hamac:
			return "hamac";
		case e_uSvcType_dbg:
			return "dbg";
		default:
			return "unknown";
		}
	}

	static const char *GetSvcStatusStr(anos_usvc_status_t status)
	{
		switch (status)
		{
		case e_uSvcStatus_stopped:
			return "stopped";
		case e_uSvcStatus_starting:
			return "starting";
		case e_uSvcStatus_running:
			return "running";
		case e_uSvcStatus_error:
			return "error";
		case e_uSvcStatus_shutting_down:
			return "shutting_down";
		default:
			return "unknown";
		}
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	// 微服务信息输出函数
	void ANOS_USvc_Dump(const anos_usvcd_t *svc)
	{
		if (svc == ANOS_NULL)
		{
			LOCAL_PRINTF("ERROR: ANOS_USvc_Dump: Null service descriptor\n\r");
			return;
		}

		// 表头
		LOCAL_PRINTF("+----------------------------------+----------------------------+\n\r");
		LOCAL_PRINTF("| Field                            | Value                      |\n\r");
		LOCAL_PRINTF("+----------------------------------+----------------------------+\n\r");

		// m_uSvcName
		char nameStr[ANOS_USVC_NAME_MAXLEN + 1] = {0};
		strncpy(nameStr, (const char *)svc->m_uSvcName, ANOS_USVC_NAME_MAXLEN);
		LOCAL_PRINTF("| m_uSvcName                       | %-26s |\n\r", nameStr);

		// m_uSvcId
		LOCAL_PRINTF("| m_uSvcId                         | %-26u |\n\r", svc->m_uSvcId);

		// m_uSvcVer
		LOCAL_PRINTF("| m_uSvcVer                        | %-26u |\n\r", svc->m_uSvcVer);

		// m_uSvcType
		LOCAL_PRINTF("| m_uSvcType                       | %-26s |\n\r", GetSvcTypeStr(svc->m_uSvcType));

		// m_uSvcInfo.m_uSvcStatus
		LOCAL_PRINTF("| m_uSvcInfo.m_uSvcStatus          | %-26s |\n\r", GetSvcStatusStr(svc->m_uSvcInfo.m_uSvcStatus));

		// m_uSvcInfo.m_isHealthy
		LOCAL_PRINTF("| m_uSvcInfo.m_isHealthy           | %-26s |\n\r", svc->m_uSvcInfo.m_isHealthy ? "true" : "false");

		// m_uSvcInfo.m_errorCode
		LOCAL_PRINTF("| m_uSvcInfo.m_errorCode           | %-26u |\n\r", svc->m_uSvcInfo.m_errorCode);

		// ms_uSvcGroup (以 [GL0, GL1, GL2] 格式输出,并处理广播组)
		uint32_t gl0 = svc->ms_uSvcGroup.m_groupMask0_4b;
		uint32_t gl1 = svc->ms_uSvcGroup.m_groupMask1_12b;
		uint32_t gl2 = svc->ms_uSvcGroup.m_groupMask2_16b;

		if (gl0 == 15 && gl1 == 4095 && gl2 == 65535)
		{
			LOCAL_PRINTF("| ms_uSvcGroup                     | [Broadcast Group]          |\n\r");
			LOCAL_PRINTF("|                                  | (Prohibited for exclusive use) |\n\r");
		}
		else
		{
			LOCAL_PRINTF("| ms_uSvcGroup                     | [GL0:%-2u, GL1:%-4u, GL2:%-5u] |\n\r", gl0, gl1, gl2);
		}

		// m_uSvcMsgList
		LOCAL_PRINTF("| m_uSvcMsgNum                     | %-26d |\n\r", anos_list_count(svc->m_uSvcMsgCtrld.m_localMsgList_ptr));

		// m_uSvcInit_fun_ptr
		LOCAL_PRINTF("| m_uSvcInit_fun_ptr               | %-26p |\n\r", (void *)svc->m_uSvcInit_fun_ptr);

		// m_uSvcInitPara_ptr
		LOCAL_PRINTF("| m_uSvcInitPara_ptr               | %-26p |\n\r", svc->m_uSvcInitPara_ptr);

		// m_uSvcDeinit_fun_ptr
		LOCAL_PRINTF("| m_uSvcDeinit_fun_ptr             | %-26p |\n\r", (void *)svc->m_uSvcDeinit_fun_ptr);

		// m_uSvcDeinitPara_ptr
		LOCAL_PRINTF("| m_uSvcDeinitPara_ptr             | %-26p |\n\r", svc->m_uSvcDeinitPara_ptr);

		// m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr
		LOCAL_PRINTF("| Daemon.m_uSvcDaemonTaskmd_ptr    | %-26p |\n\r", (void *)svc->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr);

		// m_uSvcDaemon.m_uSvcTminfoList
		LOCAL_PRINTF("| Daemon.m_uSvcTminfoList            | %-26d |\n\r", anos_list_count(&svc->m_uSvcDaemon.m_uSvcTminfoList));

		// m_uSvcDaemon.m_uSvcTwTminfoList
		LOCAL_PRINTF("| Daemon.m_uSvcTwTminfoList          | %-26d |\n\r", anos_list_count(&svc->m_uSvcDaemon.m_uSvcTwTminfoList));

		// 表尾
		LOCAL_PRINTF("+----------------------------------+----------------------------+\n\r");
	}

#ifdef __cplusplus
}
#endif // Compatible C++
