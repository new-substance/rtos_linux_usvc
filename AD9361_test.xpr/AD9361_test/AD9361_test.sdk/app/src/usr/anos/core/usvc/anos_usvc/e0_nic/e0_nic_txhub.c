/*---------------------------*\
			Include
\*---------------------------*/
#include "e0_nic_txhub.h" //"this_task.h"
#include "e0_nic_svc.h"	  //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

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

#define E0_NIC_TXHUB_TASK_NAME "svct#-e0_nic_txhub"
#define E0_NIC_TXHUB_TASK_TYPE e_tType_resident
#define E0_NIC_TXHUB_TASK_PRIORITY e_tPriority_1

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

	static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
	static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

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
		fatherSvc_ptr = E0_NIC_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nic)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		anos_list_t *tmpFatherSvcTxList_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList;
		if (tmpFatherSvcTxList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc tx list is null\n\r", __FILE__, __LINE__);
			return;
		}

		anos_usvcd_t *srcSvc_ptr;
		anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
		anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
		anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr);

		// 收集->出队->入队
		anos_fhub_list_foreach_entry_safe(fhEntryListFromUsr_ptr, fhub_it_ptr, fhub_tmp_ptr)
		{
			srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, fhub_it_ptr->m_srcSvcId); // 包源服务指针
			if (srcSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(srcSvc_ptr->m_uSvcId) == ANOS_FALSE))
			{
				// 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
				LOCAL_PRINTF("CWR: _task[%s:%d] Lost Src Svc\n\r", __FILE__, __LINE__);
				continue;
			}

			// 根据服务出入队 //!(特别注意源服务发送队列到底是Q还是List,一般来说都是List)
			switch (srcSvc_ptr->m_uSvcType)
			{
			case e_uSvcType_nstack:
			{
				anos_list_t *tmpNStackTxList_ptr = &(srcSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_E0_INDEX]);
				if (tmpNStackTxList_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] NStackSvc tx list is null\n\r", __FILE__, __LINE__);
					break;
				}

				anos_bool_t isListEmpty = ANOS_TRUE;
				anos_list_node_t *tmpNode_ptr = ANOS_NULL;
				anos_pktd_t *pktdTmp_ptr = ANOS_NULL;
				uint8_t *tmpE0MacAddr = ANOS_NULL;

				_critical_sec_start(if_empty);
				isListEmpty = anos_list_is_empty(tmpNStackTxList_ptr);
				_critical_sec_end(if_empty);

				tmpE0MacAddr = fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_macAddr;

				if (isListEmpty == ANOS_FALSE)
				{
					while (1)
					{
						_critical_sec_start(nic_hub_get);
						tmpNode_ptr = anos_pkt_list_pop_head(tmpNStackTxList_ptr);
						pktdTmp_ptr = anos_pkt_list_entry(tmpNode_ptr);
						_critical_sec_end(nic_hub_get);
						if (tmpNode_ptr == ANOS_NULL)
						{
							break;
						}
						if (pktdTmp_ptr == ANOS_NULL)
						{
							LOCAL_PRINTF("ERR: _task[%s:%d] NStackSvc tx pkt invalid\n\r", __FILE__, __LINE__);
							break;
						}

						r = pktgen_mac_8023_set_src_addr(pktdTmp_ptr, tmpE0MacAddr);
						if (r != ANOS_EOK)
						{
							LOCAL_PRINTF("ERR:  _task[%s:%d] Eth 0 nic pkt set source address failed!\n\r", __FILE__, __LINE__);
							ANOS_Pktd_Free_ItMask(pktdTmp_ptr);
							break;
						}

						_critical_sec_start(nic_hub_send);
						anos_pkt_list_add_tail(tmpFatherSvcTxList_ptr, &(pktdTmp_ptr->m_pktdNode));
						fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_txPackets++; // 发送集线 ++
						_critical_sec_end(nic_hub_send);
					}
				}

				break;
			}

				// case e_uSvcType_hamac:
				// 	// 混合接入发送不走 ETH0
				// break;

			default:
				fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_txHubDropPackets++; // 发送集线 ++
				LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Nic Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				break;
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

		// Usr Assert Logic
		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		fatherSvc_ptr = E0_NIC_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nic)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		anos_usvcd_t *srcSvc_ptr;
		anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
		anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
		anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr);

		_critical_sec_start(hub);
		// 收集->出队->入队
		anos_fhub_list_foreach_entry_safe(fhEntryListFromUsr_ptr, fhub_it_ptr, fhub_tmp_ptr)
		{
			srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, fhub_it_ptr->m_srcSvcId); // 包源服务指针
			if (srcSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(srcSvc_ptr->m_uSvcId) == ANOS_FALSE))
			{
				// 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
				LOCAL_PRINTF("CWR: _task[%s:%d] Lost Src Svc\n\r", __FILE__, __LINE__);
				continue;
			}

			// 根据服务出入队 //!(特别注意源服务发送队列到底是Q还是List,一般来说都是List)
			switch (srcSvc_ptr->m_uSvcType)
			{
			case e_uSvcType_nstack:
			{
				anos_list_t *tmpNStackTxList_ptr = &(srcSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_E0_INDEX]);
				if (tmpNStackTxList_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] NStackSvc tx list is null\n\r", __FILE__, __LINE__);
					break;
				}

				if (anos_list_is_empty(tmpNStackTxList_ptr) == ANOS_FALSE)
				{
					_critical_sec_end(hub);
					return e_tAssert_run;
				}
				break;
			}

			default:
				LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Nic Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				_critical_sec_end(hub);
				return e_tAssert_err;
				break;
			}
		}

		_critical_sec_end(hub);
		// 不运行
		return e_tAssert_wait;
		// // e0 nic hub 断言函数不对注册集线器的发送链表是否为空做判断,直接返回执行,让集线器的执行函数来判断要拿包的发送链表是否为空
		// return e_tAssert_run;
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
	anos_taskmd_t *E0_NIC_TxHub_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 在服务中注册并添加此任务
	 * @note
	 */
	anos_err_t E0_NIC_TxHub_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   E0_NIC_TXHUB_TASK_NAME,
										   E0_NIC_TXHUB_TASK_TYPE,
										   E0_NIC_TXHUB_TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", E0_NIC_TXHUB_TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", E0_NIC_TXHUB_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除此任务
	 * @note
	 */
	anos_err_t E0_NIC_TxHub_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t E0_NIC_TxHub_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复此任务
	 * @note
	 */
	anos_err_t E0_NIC_TxHub_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++