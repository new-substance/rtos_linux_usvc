/*---------------------------*\
			Include
\*---------------------------*/
#include "ha_nic_rxfilter.h" //"this_task.h"
#include "ha_nic_svc.h"		 //"father_svc.h"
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

#define _TASK_NAME "svct#-ha_nic_rxfilter"
#define _TASK_TYPE e_tType_resident
#define _TASK_PRIORITY e_tPriority_1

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
	 * @brief 处理网卡接收队列中的数据包,执行过滤和派送操作.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向网卡服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 函数在临界区内处理网卡接收队列:
	 *       - 遍历网卡接收缓冲区中的数据包
	 *       - 通过用户注册的过滤器进行包匹配
	 *       - 将匹配的包分发给目标服务（支持直接派送或复制派送）
	 *       - 未匹配的包会被释放
	 *       注意: 多匹配时需要复制包,建议避免此情况以减少CPU开销.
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
		fatherSvc_ptr = Ha_NIC_Svc_Get_Usvcd();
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

			curPkt_ptr->m_i_netdev_ptr = fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr;

			_critical_sec_end(pop);

			// 将已向ha nic服务注册过滤器的服务且满足过滤要求的,暂时加入到匹配链表中
			anos_ffilter_list_foreach_entry_safe(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				if (ffilter_it_ptr->m_filter_fun_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Has filter fun Invalid\n\r", __FILE__, __LINE__);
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

			// 根据匹配到的数目执行直接派送或复制派送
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
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevRxListArr[NSTACK_RX_LIST_HA_INDEX]), &(curPkt_ptr->m_pktdNode));
						_critical_sec_end();
						break;
					}
						// case e_uSvcType_nic:
						// 	anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPkt_ptr->m_pktdNode));
						// 	break;
						// case e_uSvcType_hamac:
						// 	// ETH0 不走混合接入
						// 	ANOS_Pktd_Free_ItMask(curPkt_ptr);
						// 	LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch e_uSvcType_hamac Not Support\n\r", __FILE__, __LINE__);
						// 	break;

					default:
						ANOS_Pktd_Free_ItMask(curPkt_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] Ha nic Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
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
						LOCAL_PRINTF("ERR: _task[%s:%d] Ha Dispatch Copy Error\n\r", __FILE__, __LINE__);
						return;
					}
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nstack:
					{
						// t_bug:加入网络协议栈后补完
						LOCAL_PRINTF("CWR:----\n\r");
						break;
					}
						// case e_uSvcType_nic:
						// 	anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPktdCopy_ptr->m_pktdNode));
						// 	break;
						// case e_uSvcType_hamac:
						// 	// ETH0 不走混合接入
						// 	ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						// 	LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch e_uSvcType_hamac Not Support\n\r", __FILE__, __LINE__);
						// 	break;

					default:
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] Ha nic Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}

					// 如果不只一个匹配项则需要复制包并派送,一般来说都不会进入此分支
					// 如果确有需求,为了防止CPU阻塞可以将下方打印注释,并使用 M2M DMA 复制包
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Ha nic More Than One Matched\n\r", __FILE__, __LINE__);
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
				// 此警告可以注释
				LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc HA Nic Unknow Pkt\n\r", __FILE__, __LINE__);
			}
			curPktNode_ptr = ANOS_NULL;
			curPkt_ptr = ANOS_NULL;
			isPktdDispatched = ANOS_FALSE;
		}

		return;
	}

	/**
	 * @brief 检查网卡接收队列状态,判断任务是否需要运行.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_para_ptr 用户参数指针,指向网卡服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return anos_task_assert_t 任务断言状态:
	 *         - \b e_tAssert_run: 当网卡接收队列中有待处理数据包
	 *         - \b e_tAssert_wait: 当网卡接收队列为空
	 *         - \b e_tAssert_err: 参数无效或服务类型错误
	 * @note 函数在临界区内检查网卡接收队列(m_netdevRxList)状态:
	 *       - 接收队列非空时返回 e_tAssert_run 触发任务执行
	 *       - 注意参数有效性检查（服务存在且类型为e_uSvcType_nic）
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
		fatherSvc_ptr = Ha_NIC_Svc_Get_Usvcd();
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
	 * @brief 初始化网卡过滤任务的私有资源.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 此函数在任务启动前被调用:
	 *       - 进行任务资源初始化准备
	 *       - 当前实现仅包含参数有效性检查
	 *       - 用户可在"Usr Init"标记处添加自定义初始化逻辑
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
	 * @brief 清理网卡过滤任务的私有资源.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 此函数在任务停止后被调用:
	 *       - 执行任务级别的资源回收操作
	 *       - 当前实现仅包含参数有效性检查
	 *       - 用户可在"Usr Deinit"标记处添加自定义清理逻辑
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
	 * @brief 获取网卡接收过滤任务的描述符
	 * @return anos_taskmd_t* 任务描述符指针:
	 *         - 成功: 有效的任务描述符指针
	 *         - 失败: ANOS_NULL
	 * @note 用于获取任务句柄,供任务管理函数使用
	 */
	anos_taskmd_t *Ha_NIC_RxFilter_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 将网卡过滤任务注册并添加到指定服务中
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 *         - \b ANOS_ERROR: 注册或添加任务失败
	 * @note 初始化任务并将任务关联到指定微服务:
	 *       - 注册任务到微服务框架
	 *       - 将任务添加到微服务的任务队列
	 */
	anos_err_t Ha_NIC_RxFilter_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   _TASK_NAME,
										   _TASK_TYPE,
										   _TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", _TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", _TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除网卡过滤任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 从微服务中移除并注销任务:
	 *       - 从微服务的任务队列删除任务
	 *       - 重置任务描述符指针
	 */
	anos_err_t Ha_NIC_RxFilter_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
		fg_taskmd_ptr = ANOS_NULL;

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 在服务中挂起网卡集线器任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 暂停任务执行但保留任务状态:
	 *       - 任务保持在微服务任务队列中
	 *       - 可通过Ha_NIC_TxHub_Task_Resum_From恢复
	 */
	anos_err_t Ha_NIC_RxFilter_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复网卡集线器任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 恢复被挂起的任务执行:
	 *       - 任务从挂起状态恢复为就绪状态
	 *       - 当源服务队列有数据时任务将被调度执行
	 */
	anos_err_t Ha_NIC_RxFilter_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++