/*---------------------------*\
			Include
\*---------------------------*/
#include "e0_nic_rxfilter.h" //"this_task.h"
#include "e0_nic_svc.h"		 //"father_svc.h"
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

#define E0_NIC_RXFILTER_TASK_NAME "svct#-e0_nic_rxfilter"
#define E0_NIC_RXFILTER_TASK_TYPE e_tType_resident
#define E0_NIC_RXFILTER_TASK_PRIORITY e_tPriority_1

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 本主线程任务管理描述符
	 */
	static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

	/**
	 * @brief ETH0 NIC 接收过滤器未知包计数
	 */
	static uint32_t fg_eth0NicRxfilterUnknowPktCnt = 0;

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
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nic)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		anos_list_t *thisNICRxList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList);
		anos_list_t *curPktNode_ptr = ANOS_NULL;
		anos_pktd_t *curPkt_ptr = ANOS_NULL;
		anos_list_t *ffEntryWaitMatchListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryWaitMatchListFromUsr;
		anos_list_t *ffEntryMatchedListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryMatchedListFromUsr;
		anos_ffilter_entry_t *ffilter_it_ptr;
		anos_ffilter_entry_t *ffilter_tmp_ptr;
		anos_bool_t isPktdDispatched = ANOS_FALSE; // 如果只有一个过滤器条目匹配上则直接派送包描述符,否则第一次直接派送,之后复制派送
		anos_usvcd_t *dstSvc_ptr = ANOS_NULL;	   // 目的服务指针
		anos_pktd_t *curPktdCopy_ptr = ANOS_NULL;  // 复制目的包描述符指针

		// 临界区间断处理
		while (1)
		{
			_critical_sec_start(pop);
			curPktNode_ptr = anos_pkt_list_pop_head(thisNICRxList_ptr);

			if (curPktNode_ptr == ANOS_NULL)
			{
				// 仅测试用,当返回的node为空,表示当前链表为空,并无错误的意思
				//  LOCAL_PRINTF("------\n\r");
				_critical_sec_end(pop);
				break;
			}
			curPkt_ptr = anos_pkt_list_entry(curPktNode_ptr);
			curPkt_ptr->m_i_netdev_ptr = fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr;	// 设置包的接收设备为此网卡
			fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_rxPackets++; // 服务接收 ++
			_critical_sec_end(pop);

			// 将已向e0 nic服务注册过滤器的服务且满足过滤要求的,暂时加入到匹配链表中 //t_bug 改成 while 1 形式
			anos_ffilter_list_foreach_entry_safe(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				if (ffilter_it_ptr->m_filter_fun_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc ETH0 filter fun Invalid\n\r", __FILE__, __LINE__);
					return;
				}

				if (ffilter_it_ptr->m_filter_fun_ptr(curPkt_ptr) == e_ffilterReturn_true)
				{
					// 如果匹配则送入匹配表
					_critical_sec_start();
					anos_ffilter_list_del(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr);
					anos_ffilter_list_add_tail(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr);
					_critical_sec_end();
				}
			}

			// 根据匹配到的数目执行直接派送或复制派送 //t_bug 改成 while 1 形式
			ffilter_it_ptr = ANOS_NULL;
			ffilter_tmp_ptr = ANOS_NULL;
			anos_ffilter_list_foreach_entry_safe(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				dstSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, ffilter_it_ptr->m_dstSvcId); // 包库服务指针
				if (dstSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(dstSvc_ptr->m_uSvcId) == ANOS_FALSE))
				{
					// 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc ETH0 Nic Lost Dst Svc\n\r", __FILE__, __LINE__);
					continue;
				}

				// 第一次直接派发包描述符
				if (isPktdDispatched == ANOS_FALSE)
				{
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nstack:
					{
						_critical_sec_start();
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[NSTACK_RX_LIST_E0_INDEX]), &(curPkt_ptr->m_pktdNode));
						_critical_sec_end();
						break;
					}
						// case e_uSvcType_hamac:
						// 	// ETH0 不走混合接入
						// 	break;

					default:
						ANOS_Pktd_Free_ItMask(curPkt_ptr);
						fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_rxFilterDropPackets++; // 接收过滤丢弃 ++
						LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 nic Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}
					isPktdDispatched = ANOS_TRUE;
				}
				else
				{
					// 包复制
					curPktdCopy_ptr = pktgen_pkt_copy(curPkt_ptr);
					if (curPktdCopy_ptr == ANOS_NULL)
					{
						LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch Copy Error\n\r", __FILE__, __LINE__);
						return;
					}
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nstack:
					{
						_critical_sec_start();
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[NSTACK_RX_LIST_E0_INDEX]), &(curPktdCopy_ptr->m_pktdNode));
						_critical_sec_end();
						break;
					}
						// case e_uSvcType_hamac:
						// 	// ETH0 不走混合接入
						// 	break;

					default:
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_rxFilterDropPackets++; // 接收过滤丢弃 ++
						LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 nic Dispatch Copy Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}

					// 如果不只一个匹配项则需要复制包并派送,一般来说都不会进入此分支
					// 如果确有需求,为了防止CPU阻塞可以将下方打印注释,并使用 M2M DMA 复制包
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc ETH0 nic More Than One Matched\n\r", __FILE__, __LINE__);
				}

				// 过滤器条目重新尾插回等待匹配链表
				_critical_sec_start();
				anos_ffilter_list_del(ffEntryMatchedListFromUsr_ptr, &(ffilter_it_ptr->m_ffNode));
				anos_ffilter_list_add_tail(ffEntryWaitMatchListFromUsr_ptr, &(ffilter_it_ptr->m_ffNode));
				_critical_sec_end();
				dstSvc_ptr = ANOS_NULL;
				curPktdCopy_ptr = ANOS_NULL;
			}

			if (isPktdDispatched == ANOS_FALSE)
			{
				ANOS_Pktd_Free_ItMask(curPkt_ptr);
				fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_netDevStatus.m_rxFilterDropPackets++; // 接收过滤丢弃 ++

				fg_eth0NicRxfilterUnknowPktCnt++;
				if (fg_eth0NicRxfilterUnknowPktCnt >= 1000)
				{
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc ETH0 Nic Rxfilter Unknow Pkt (1000times)\n\r", __FILE__, __LINE__); //* 此警告可以注释
					fg_eth0NicRxfilterUnknowPktCnt = 0;
				}
			}
			curPktNode_ptr = ANOS_NULL;
			curPkt_ptr = ANOS_NULL;
			isPktdDispatched = ANOS_FALSE;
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
			return e_tAssert_err;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_nic)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_list_t *thisNICRxList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList);
		if (thisNICRxList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] Rx List Invalid\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}
		_critical_sec_start();
		// 判断本服务的接收缓冲区是否有包,有包就执行rx过滤任务,将包分下去
		if (anos_list_is_empty(thisNICRxList_ptr) == ANOS_FALSE)
		{
			return e_tAssert_run;
		}
		_critical_sec_end();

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
	anos_taskmd_t *E0_NIC_RxFilter_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 在服务中注册并添加此任务
	 * @note
	 */
	anos_err_t E0_NIC_RxFilter_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   E0_NIC_RXFILTER_TASK_NAME,
										   E0_NIC_RXFILTER_TASK_TYPE,
										   E0_NIC_RXFILTER_TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", E0_NIC_RXFILTER_TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", E0_NIC_RXFILTER_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除此任务
	 * @note
	 */
	anos_err_t E0_NIC_RxFilter_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t E0_NIC_RxFilter_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复此任务
	 * @note
	 */
	anos_err_t E0_NIC_RxFilter_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++