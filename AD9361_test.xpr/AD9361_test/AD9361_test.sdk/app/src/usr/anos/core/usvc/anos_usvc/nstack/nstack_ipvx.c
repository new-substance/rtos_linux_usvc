/*---------------------------*\
			Include
\*---------------------------*/
#include "nstack_ipvx.h" //"this_task.h"
#include "nstack_svc.h"	 //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"
#include "ipv6_transceiver.h"
#include "ipv4_transceiver.h"

//* support svc ...
#include "e0_nic_svc.h"
#include "ha_nic_svc.h"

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

#define NSTACK_IPVX_TASK_NAME "svct#-nstack_ipvx"
#define NSTACK_IPVX_TASK_TYPE e_tType_resident
#define NSTACK_IPVX_TASK_PRIORITY e_tPriority_1

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 本主线程任务管理描述符
	 */
	static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	static anos_nstack_8023_recv(const anos_list_t *tmpNStackRxList_ptr);
	static anos_nstack_80211_recv(const anos_list_t *tmpNStackRxList_ptr);

	static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
	static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static anos_nstack_8023_recv(const anos_list_t *tmpNStackRxList_ptr)
	{
		// t_bug 临界区过大
		anos_pktd_t *pktd_it_ptr = ANOS_NULL;
		anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
		_critical_sec_start();
		anos_pkt_list_foreach_entry_safe(tmpNStackRxList_ptr, pktd_it_ptr, pktd_tmp_ptr)
		{
			anos_pkt_list_del(tmpNStackRxList_ptr, &(pktd_it_ptr->m_pktdNode));

			uint16_t ip_type;
			ip_type = anos_ntohs(pktd_it_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type);

			switch (ip_type)
			{
			case ETHTYPE_IP:
			{
				pktd_it_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr = pktd_it_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV4_HDR_OFFSET;
				// ipv4接收函数
				Ipv4_Receive(pktd_it_ptr);
				break;
			}
			case ETHTYPE_IPV6:
			{
				pktd_it_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = pktd_it_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
				// ipv6接收函数
				Ipv6_Receive(pktd_it_ptr);
				break;
			}
			default:
			{
				// 测试用
				// LOCAL_PRINTF("ERR:NetWork_Receive:ip type is wrong.\n\r");
				// 未知类型,错误
				ANOS_Pktd_Free_ItMask(pktd_it_ptr);
				break;
			}
			}
		}
		_critical_sec_end();
	}

	static anos_nstack_80211_recv(const anos_list_t *tmpNStackRxList_ptr)
	{
		// t_bug 临界区过大
		anos_pktd_t *pktd_it_ptr = ANOS_NULL;
		anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
		_critical_sec_start();
		anos_pkt_list_foreach_entry_safe(tmpNStackRxList_ptr, pktd_it_ptr, pktd_tmp_ptr)
		{
			anos_pkt_list_del(tmpNStackRxList_ptr, &(pktd_it_ptr->m_pktdNode));

			pktd_it_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = pktd_it_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
			Ipv6_Receive(pktd_it_ptr);
		}
		_critical_sec_end();
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		if (f_thisTaskmd_ptr == ANOS_NULL || thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] Invalid\n\r", __FILE__, __LINE__);
			return;
		}

		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		fatherSvc_ptr = NStack_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nstack)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		uint32_t ix;
		anos_list_t *tmpNStackRxList_ptr;
		for (ix = 0; ix < NSTACK_RX_LIST_NUM; ix++)
		{
			tmpNStackRxList_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[ix];
			if (tmpNStackRxList_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR:_task_ast[%s:%d] nstack svc's rx list[%d] is wrong.\n\r", __FILE__, __LINE__, ix);
				continue;
			}

			// 目前只看e0和ha的
			if (ix == NSTACK_RX_LIST_E0_INDEX)
			{
				anos_nstack_8023_recv(tmpNStackRxList_ptr);
			}
			else if (ix == NSTACK_RX_LIST_HA_INDEX)
			{
				anos_nstack_80211_recv(tmpNStackRxList_ptr);
			}
		}

		return;
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;
		if (thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] Invalid\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		fatherSvc_ptr = NStack_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nstack)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_list_t *tmpNStackRxE0List_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[NSTACK_RX_LIST_E0_INDEX]);
		if (tmpNStackRxE0List_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] tmpNStackRxE0List_ptr is null\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}
		anos_list_t *tmpNStackRxHaList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[NSTACK_RX_LIST_HA_INDEX]);
		if (tmpNStackRxHaList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] tmpNStackRxHaList_ptr is null\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		_critical_sec_start(is_empty);
		if (anos_list_is_empty(tmpNStackRxE0List_ptr) == ANOS_FALSE || anos_list_is_empty(tmpNStackRxHaList_ptr) == ANOS_FALSE)
		{
			return e_tAssert_run;
		}
		_critical_sec_end(is_empty);

		// Usr Assert Logic

		// 不运行
		return e_tAssert_wait;
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTaskmd_ptr == ANOS_NULL ||
			f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_init[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
			return;
		}
		anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

		/* Usr Init */
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTaskmd_ptr == ANOS_NULL ||
			f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_deinit[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
			return;
		}
		anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

		/* Usr Deinit */
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 获取任务描述符
	 * @note
	 */
	anos_taskmd_t *NStack_IPVX_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 在服务中注册并添加此任务
	 * @note
	 */
	anos_err_t NStack_IPVX_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   NSTACK_IPVX_TASK_NAME,
										   NSTACK_IPVX_TASK_TYPE,
										   NSTACK_IPVX_TASK_PRIORITY,
										   _task,
										   thisSvc_ptr,
										   _task_ast,
										   thisSvc_ptr,
										   _task_init,
										   thisSvc_ptr,
										   _task_deinit,
										   thisSvc_ptr);
		if (fg_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", NSTACK_IPVX_TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", NSTACK_IPVX_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除此任务
	 * @note
	 */
	anos_err_t NStack_IPVX_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
		fg_taskmd_ptr = ANOS_NULL;

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 在服务中挂起此任务
	 * @note
	 */
	anos_err_t NStack_IPVX_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复此任务
	 * @note
	 */
	anos_err_t NStack_IPVX_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++