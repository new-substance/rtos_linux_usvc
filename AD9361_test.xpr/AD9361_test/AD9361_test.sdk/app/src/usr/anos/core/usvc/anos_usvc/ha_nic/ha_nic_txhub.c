/*---------------------------*\
			Include
\*---------------------------*/
#include "ha_nic_txhub.h" //"this_task.h"
#include "ha_nic_svc.h"	  //"father_svc.h"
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

#define _TASK_NAME "svct#-ha_nic_txhub"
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
	 * @brief 处理网卡发送集线器任务,收集来自源服务的包并调度到网卡发送队列
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前网卡服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 函数实现源服务发送队列到网卡发送队列的数据调度:
	 *       - 遍历注册在集线器中的源服务(如网络栈服务)
	 *       - 从源服务发送队列获取数据包
	 *       - 设置源MAC地址后调度到网卡发送队列
	 *       注意: 使用临界区保护队列操作,防止数据竞争.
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
				anos_list_t *tmpNStackTxList_ptr = &(srcSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_HA_INDEX]);
				if (tmpNStackTxList_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] NStackSvc tx list is null\n\r", __FILE__, __LINE__);
					break;
				}

				anos_bool_t isListEmpty = ANOS_TRUE;
				anos_list_node_t *tmpNode_ptr = ANOS_NULL;
				anos_pktd_t *pktdTmp_ptr = ANOS_NULL;
				uint8_t *tmpHaMacAddr = ANOS_NULL;

				_critical_sec_start(if_empty);
				isListEmpty = anos_list_is_empty(tmpNStackTxList_ptr);
				_critical_sec_end(if_empty);

				tmpHaMacAddr = fatherSvc_ptr->mu_uSvcPrv.m_nic.m_netdev_ptr->m_macAddr;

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

						r = pktgen_mac_80211_set_src_addr(pktdTmp_ptr, tmpHaMacAddr);
						if (r != ANOS_EOK)
						{
							LOCAL_PRINTF("ERR:  _task[%s:%d] Ha nic pkt set source address failed!\n\r", __FILE__, __LINE__);
							ANOS_Pktd_Free_ItMask(pktdTmp_ptr);
							break;
						}

						_critical_sec_start(nic_hub_send);
						anos_pkt_list_add_tail(tmpFatherSvcTxList_ptr, &(pktdTmp_ptr->m_pktdNode));
						_critical_sec_end(nic_hub_send);
					}
				}

				break;
			}

			// case e_uSvcType_hamac:
			//     if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList)) == ANOS_FALSE)
			//     {
			//         anos_pktd_t *pktd_it_ptr = ANOS_NULL;
			//         anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
			//         anos_pkt_list_foreach_entry_safe(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList),
			//                                          pktd_it_ptr,
			//                                          pktd_tmp_ptr)
			//         {
			//             anos_pkt_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), pktd_it_ptr);
			//             ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(pktd_it_ptr, eth0WaitTransQ_ptr);
			//         }
			//     }
			//     break;
			default:
				LOCAL_PRINTF("CWR: _task[%s:%d] Ha Nic Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				break;
			}
		}

		return;
	}

	/**
	 * @brief 检查源服务发送队列状态,判断集线器任务是否需要运行
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_para_ptr 用户参数指针,指向当前网卡服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return anos_task_assert_t 任务断言状态:
	 *         - \b e_tAssert_run: 当任一源服务的发送队列存在待处理数据包
	 *         - \b e_tAssert_wait: 所有源服务的发送队列均为空
	 *         - \b e_tAssert_err: 参数无效或服务类型错误
	 * @note 函数在临界区内检查源服务发送队列:
	 *       - 主要关注网络栈服务(NSTACK)的发送队列
	 *       - 父服务类型需为e_uSvcType_nic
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
				anos_list_t *tmpNStackTxList_ptr = &(srcSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_HA_INDEX]);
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
				LOCAL_PRINTF("CWR: _task[%s:%d] Ha Nic Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				_critical_sec_end(hub);
				return e_tAssert_err;
				break;
			}
		}

		_critical_sec_end(hub);
		// 不运行
		return e_tAssert_wait;
	}

	/**
	 * @brief 初始化网卡集线器任务的私有资源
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
	 * @brief 清理网卡集线器任务的私有资源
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
	 * @brief 获取网卡集线器任务的描述符
	 * @return anos_taskmd_t* 任务描述符指针:
	 *         - 成功: 有效的任务描述符指针
	 *         - 失败: ANOS_NULL
	 * @note 用于获取任务句柄,供任务管理函数使用
	 */
	anos_taskmd_t *Ha_NIC_TxHub_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 将网卡集线器任务注册并添加到指定服务中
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
	anos_err_t Ha_NIC_TxHub_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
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
	 * @brief 从服务中删除网卡集线器任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 从微服务中移除并注销任务:
	 *       - 从微服务的任务队列删除任务
	 *       - 重置任务描述符指针
	 */
	anos_err_t Ha_NIC_TxHub_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t Ha_NIC_TxHub_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t Ha_NIC_TxHub_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++