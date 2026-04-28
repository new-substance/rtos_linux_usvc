/*---------------------------*\
			Include
\*---------------------------*/
#include "e0_trx_txhw.h" //"this_task.h"
#include "e0_trx_svc.h"	 //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"
#include "xbsp_emacps.h"
#include "anosqueue.h"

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

#define E0_TRX_TXHW_TASK_NAME "svct#-e0_trx_txhw"
#define E0_TRX_TXHW_TASK_TYPE e_tType_resident
#define E0_TRX_TXHW_TASK_PRIORITY e_tPriority_1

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
	 * @brief 以太网设备发送任务处理函数
	 * @param f_thisTaskmd_ptr 指向当前任务描述符的指针
	 * @param f_usrPara_ptr 用户参数指针,指向当前微服务描述符 (anos_usvcd_t)
	 *        有效参数:
	 *        - \b f_thisTaskmd_ptr: 必须为有效的任务描述符指针
	 *        - \b f_usrPara_ptr: 必须为有效的微服务描述符指针
	 * @return None
	 * @note 该函数用于处理以太网设备(ETH0)的发送任务:
	 *       - 调用 XBSP_EMACPS_Tx_BDRing_To_Hw 将待发送队列中的数据包传输到硬件
	 *       - 操作涉及临界区保护以确保线程安全
	 *       - 未经过测试,使用前需验证功能
	 *       - 若参数无效或硬件传输失败,将打印错误日志并返回 ANOS_ERROR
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
		fatherSvc_ptr = E0_TRX_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_ethtrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		// 直接接管 ETH0 发送队列
		xbsp_emacps_devd_t *eth0_emac_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_trxDev_ptr;
		anos_queue_eth_wait_trans_t *eth0WaitTransQ_ptr = eth0_emac_devd_ptr->m_emacpsQueue.m_txWaitTransQ_ptr;
		anos_queue_eth_wait_done_t *eth0WaitDoneQ_ptr = eth0_emac_devd_ptr->m_emacpsQueue.m_txWaitDoneQ_ptr;
		anos_usvcd_t *srcSvc_ptr;
		anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
		anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
		anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_fhEntryListFromUsr);

		//* 先直接发送一次 (先发直接入队的)
		_critical_sec_start(firstTx);
		if (anos_queue_get_used(eth0WaitTransQ_ptr) > 0)
		{
			r = XBSP_EMACPS_Tx_BDRing_To_Hw(eth0_emac_devd_ptr, eth0WaitTransQ_ptr, eth0WaitDoneQ_ptr);
			if (r != ANOS_EOK)
			{
				_critical_sec_end(firstTx);
				LOCAL_PRINTF("ERR: _task[%s:%d] Tx to HW failed!\n\r", __FILE__, __LINE__);
				return;
			}
		}
		_critical_sec_end(firstTx);

		//* 收集再发送一次 //t_bug:待优化,现在这种写法临界区太大了(优化成取出来处理完放回去模式)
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
			case e_uSvcType_nic:
				if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList)) == ANOS_FALSE)
				{
					anos_pktd_t *pktd_it_ptr = ANOS_NULL;
					anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
					anos_pkt_list_foreach_entry_safe(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList),
													 pktd_it_ptr,
													 pktd_tmp_ptr)
					{
						anos_pkt_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList), pktd_it_ptr);
						ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(pktd_it_ptr, eth0WaitTransQ_ptr);
					}
				}
				break;
			case e_uSvcType_hamac:
				if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList)) == ANOS_FALSE)
				{
					anos_pktd_t *pktd_it_ptr = ANOS_NULL;
					anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
					anos_pkt_list_foreach_entry_safe(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList),
													 pktd_it_ptr,
													 pktd_tmp_ptr)
					{
						anos_pkt_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), pktd_it_ptr);
						ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(pktd_it_ptr, eth0WaitTransQ_ptr);
					}
				}
				break;
			default:
				LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				break;
			}
		}

		_critical_sec_end(hub);

		_critical_sec_start(secondTx);
		// 判断是否收集到包并发送
		if (anos_queue_get_used(eth0WaitTransQ_ptr) == 0)
		{
			// 没有要发的就不发
			_critical_sec_end(secondTx);
			return;
		}

		r = XBSP_EMACPS_Tx_BDRing_To_Hw(eth0_emac_devd_ptr, eth0WaitTransQ_ptr, eth0WaitDoneQ_ptr);
		if (r != ANOS_EOK)
		{
			_critical_sec_end(secondTx);
			LOCAL_PRINTF("ERR: _task[%s:%d] Tx to HW failed!\n\r", __FILE__, __LINE__);
			return;
		}

		_critical_sec_end(secondTx);

		return;
	}

	/**
	 * @brief 检查以太网设备(ETH0)发送任务是否需要运行,通过检查待发送队列和集线条目.
	 * @param f_thisTaskmd_ptr 指向当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_para_ptr 用户参数指针,指向当前微服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 微服务描述符.
	 * @return anos_task_assert_t 任务断言状态:
	 *         - \b e_tAssert_run:待发送队列或集线服务中有数据包,任务应运行.
	 *         - \b e_tAssert_wait:待发送队列和集线服务均为空,任务应等待.
	 *         - \b e_tAssert_err:参数无效或队列操作失败,断言错误.
	 * @note - 函数在临界区内检查队列和集线条目以确保线程安全:
	 *       - 优先检查 MAC 层待发送队列(m_txWaitTransQ_ptr),若非空则返回 e_tAssert_run.
	 *       - 若队列为空,遍历集线条目(m_fhEntryListFromUsr),检查关联服务的发送队列(nic 或 hamac 类型).
	 *       - 使用前需确保所有指针和队列已正确初始化.
	 *       - 若参数无效或队列操作失败,将打印错误日志并返回 e_tAssert_err.
	 */
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;
		if (thisSvc_ptr == ANOS_NULL || f_thisTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] Invalid\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		fatherSvc_ptr = E0_TRX_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return e_tAssert_wait;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_ethtrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}
		xbsp_emacps_devd_t *eth0_emac_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_trxDev_ptr;
		anos_queue_eth_wait_trans_t *eth0WaitTransQ_ptr = eth0_emac_devd_ptr->m_emacpsQueue.m_txWaitTransQ_ptr;
		anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_fhEntryListFromUsr);
		uint32_t qUsed = 0;
		anos_bool_t isFhubNeedTrans = ANOS_FALSE;

		if (eth0_emac_devd_ptr == ANOS_NULL ||
			eth0WaitTransQ_ptr == ANOS_NULL ||
			fhEntryListFromUsr_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc emac_devd Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		// Usr Assert Logic
		_critical_sec_start(checkUsed);
		// 首先监视被接管MAC层Tx队列,如果调用过直接发送则直接进入任务
		qUsed = anos_queue_get_used(eth0WaitTransQ_ptr);
		if (eth0WaitTransQ_ptr->m_q_errCode != ANOS_QEOK)
		{
			_critical_sec_end(checkUsed);
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] Get Queue Used Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}
		if (qUsed > 0)
		{
			_critical_sec_end(checkUsed);
			return e_tAssert_run;
		}
		_critical_sec_end(checkUsed);

		_critical_sec_start(checkHubEntry);
		// 其次遍历所有被接管Svc的fhub条目,有包则发送
		anos_usvcd_t *srcSvc_ptr;
		anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
		anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
		anos_fhub_list_foreach_entry_safe(fhEntryListFromUsr_ptr, fhub_it_ptr, fhub_tmp_ptr)
		{
			srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, fhub_it_ptr->m_srcSvcId); // 包源服务指针
			if (srcSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(srcSvc_ptr->m_uSvcId) == ANOS_FALSE))
			{
				// 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
				LOCAL_PRINTF("CWR: _task[%s:%d] Lost Src Svc\n\r", __FILE__, __LINE__);
				continue;
			}

			// 根据服务类型查看是否有待发送包
			switch (srcSvc_ptr->m_uSvcType)
			{
			case e_uSvcType_nic:
				if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList)) == ANOS_FALSE)
				{
					// 只要有包就发,当然你也可以在这里做控制,毕竟微服务就是为此而生的
					_critical_sec_end(checkHubEntry);
					return e_tAssert_run;
				}
				break;
			case e_uSvcType_hamac:
				if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList)) == ANOS_FALSE)
				{
					// 只要有包就发,当然你也可以在这里做控制,毕竟微服务就是为此而生的
					_critical_sec_end(checkHubEntry);
					return e_tAssert_run;
				}
				break;
			default:
				LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
				break;
			}
		}
		_critical_sec_end(checkHubEntry);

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
	anos_taskmd_t *E0_TRX_TxHw_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 在服务中注册并添加此任务
	 * @note
	 */
	anos_err_t E0_TRX_TxHw_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   E0_TRX_TXHW_TASK_NAME,
										   E0_TRX_TXHW_TASK_TYPE,
										   E0_TRX_TXHW_TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", E0_TRX_TXHW_TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", E0_TRX_TXHW_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除此任务
	 * @note
	 */
	anos_err_t E0_TRX_TxHw_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t E0_TRX_TxHw_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复此任务
	 * @note
	 */
	anos_err_t E0_TRX_TxHw_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++