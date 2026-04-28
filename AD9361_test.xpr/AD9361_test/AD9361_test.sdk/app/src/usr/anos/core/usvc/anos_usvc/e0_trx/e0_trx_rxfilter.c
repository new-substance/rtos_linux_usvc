/*---------------------------*\
			Include
\*---------------------------*/
#include "e0_trx_rxfilter.h" //"this_task.h"
#include "e0_trx_svc.h"		 //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"
#include "xbsp_emacps.h"
#include "anospktd.h"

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

#define E0_TRX_RXFILTER_TASK_NAME "svct#-e0_trx-rxfilter"
#define E0_TRX_RXFILTER_TASK_TYPE e_tType_resident
#define E0_TRX_RXFILTER_TASK_PRIORITY e_tPriority_1

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 本主线程任务管理描述符
	 */
	static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

	/**
	 * @brief ETH0 TRX 接收过滤器未知包计数
	 */
	static uint32_t fg_eth0TrxRxfilterUnknowPktCnt = 0;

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
	 * @brief 处理接收队列中的数据包,执行过滤和派送操作.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向数据包发送/接收服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 函数在临界区内处理接收队列,可能因包复制或大量数据包导致较长时间占用.
	 *       如果数据包匹配多个过滤器,将进行复制派送,可能增加内存和 CPU 开销.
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

		// 获取父服务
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

		anos_queue_eth_wait_proc_t *rxWaitProcQ_ptr = fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_rxWaitProcList_ptr;
		anos_list_t *ffEntryWaitMatchListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryWaitMatchListFromUsr;
		anos_list_t *ffEntryMatchedListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryMatchedListFromUsr;
		anos_ffilter_entry_t *ffilter_it_ptr;
		anos_ffilter_entry_t *ffilter_tmp_ptr;
		uint32_t rxWaitProcCnt = 0;
		uint32_t ix = 0;
		anos_pktd_t *curPktd_ptr = ANOS_NULL;
		anos_bool_t isPktdDispatched = ANOS_FALSE; // 如果只有一个过滤器条目匹配上则直接派送包描述符,否则第一次直接派送,之后复制派送
		anos_usvcd_t *dstSvc_ptr = ANOS_NULL;	   // 目的服务指针
		anos_pktd_t *curPktdCopy_ptr = ANOS_NULL;  // 复制目的包描述符指针

		// 接管接收队列并分流 //t_bug:待优化,现在这种写法临界区太大了(优化成取出来处理完放回去模式)
		_critical_sec_start();
		rxWaitProcCnt = anos_queue_get_used(rxWaitProcQ_ptr);
		for (ix = 0; ix < rxWaitProcCnt; ix++)
		{
			isPktdDispatched = ANOS_FALSE;
			r = XBSP_EMACPS_0_Recv(&curPktd_ptr);
			if (r != ANOS_EOK || curPktd_ptr == ANOS_NULL)
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc ETH0 Recv Error\n\r", __FILE__, __LINE__);
				return;
			}

			// 在过滤表中匹配
			ffilter_it_ptr = ANOS_NULL;
			ffilter_tmp_ptr = ANOS_NULL;
			anos_ffilter_list_foreach_entry_safe(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				if (ffilter_it_ptr->m_filter_fun_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc ETH0 filter fun Invalid\n\r", __FILE__, __LINE__);
					return;
				}

				if (ffilter_it_ptr->m_filter_fun_ptr(curPktd_ptr) == e_ffilterReturn_true)
				{
					// 如果匹配则送入匹配表
					anos_ffilter_list_del(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr);
					anos_ffilter_list_add_tail(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr);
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
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc ETH0 Lost Dst Svc\n\r", __FILE__, __LINE__);
					continue;
				}

				// 第一次直接派发包描述符
				if (isPktdDispatched == ANOS_FALSE)
				{
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nic:
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPktd_ptr->m_pktdNode));
						break;
					case e_uSvcType_hamac:
						// ETH0 不走混合接入
						ANOS_Pktd_Free_ItMask(curPktd_ptr);
						LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch e_uSvcType_hamac Not Support\n\r", __FILE__, __LINE__);
						break;

					default:
						ANOS_Pktd_Free_ItMask(curPktd_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}
					isPktdDispatched = ANOS_TRUE;
				}
				else
				{
					// 包复制
					curPktdCopy_ptr = pktgen_pkt_copy(curPktd_ptr);

					// 如果嫌烦可以注释掉
					LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Dispatch Copied\n\r", __FILE__, __LINE__);

					if (curPktdCopy_ptr == ANOS_NULL)
					{
						_critical_sec_end();
						LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch Copy Error\n\r", __FILE__, __LINE__);
						return;
					}
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nic:
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPktdCopy_ptr->m_pktdNode));
						break;
					case e_uSvcType_hamac:
						// ETH0 不走混合接入
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						LOCAL_PRINTF("ERR: _task[%s:%d] ETH0 Dispatch e_uSvcType_hamac Not Support\n\r", __FILE__, __LINE__);
						break;

					default:
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}

					// 如果不只一个匹配项则需要复制包并派送,一般来说都不会进入此分支
					// 如果确有需求,为了防止CPU阻塞可以将下方打印注释,并使用 M2M DMA 复制包
					LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 More Than One Matched\n\r", __FILE__, __LINE__);
				}

				// 过滤器条目重新尾插回等待匹配链表
				anos_ffilter_list_del(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr);
				anos_ffilter_list_add_tail(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr);
				dstSvc_ptr = ANOS_NULL;
				curPktdCopy_ptr = ANOS_NULL;
			}

			// 如果没有匹配到过滤器条目(在此处处理,可以直接释放或送入废包处理服务)
			if (isPktdDispatched == ANOS_FALSE)
			{
				ANOS_Pktd_Free_ItMask(curPktd_ptr);

				fg_eth0TrxRxfilterUnknowPktCnt++;
				if (fg_eth0TrxRxfilterUnknowPktCnt == 1000)
				{
					// 此警告可以注释
					LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 TRX Unknow Pkt (1000times)\n\r", __FILE__, __LINE__);
					fg_eth0TrxRxfilterUnknowPktCnt = 0;
				}
			}
			curPktd_ptr = ANOS_NULL;
		}
		_critical_sec_end();

		return;
	}

	/**
	 * @brief 检查以太网设备(ETH0)接收任务是否需要运行,通过检查待处理接收队列.
	 * @param f_thisTaskmd_ptr 指向当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_para_ptr 用户参数指针,指向当前微服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 微服务描述符.
	 * @return anos_task_assert_t 任务断言状态:
	 *         - \b e_tAssert_run:待处理接收队列(m_rxWaitProcList_ptr)中有数据包,任务应运行.
	 *         - \b e_tAssert_wait:待处理接收队列为空,任务应等待.
	 *         - \b e_tAssert_err:参数无效或父服务类型错误(非e_uSvcType_ethtrx).
	 * @note - 函数在临界区内检查接收队列(m_rxWaitProcList_ptr)以确保线程安全:
	 *       - 使用前需确保父服务(通过 E0_TRX_Svc_Get_Usvcd 获取)已初始化且类型为 e_uSvcType_ethtrx.
	 *       - 若队列非空(rxWaitProcCnt > 0),返回 e_tAssert_run；否则返回 e_tAssert_wait.
	 *       - 若参数无效或队列操作失败,将打印错误日志.
	 *       - 建议验证父服务和队列的初始化状态以避免运行时错误.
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
		uint32_t rxWaitProcCnt = 0;

		// 获取父服务
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		fatherSvc_ptr = E0_TRX_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return e_tAssert_wait;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_ethtrx)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_queue_eth_wait_proc_t *rxWaitProcQ_ptr = fatherSvc_ptr->mu_uSvcPrv.m_pkttrx.m_rxWaitProcList_ptr;
		_critical_sec_start();
		rxWaitProcCnt = anos_queue_get_used(rxWaitProcQ_ptr);
		_critical_sec_end();
		if (rxWaitProcCnt > 0)
		{
			return e_tAssert_run;
		}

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
	anos_taskmd_t *E0_TRX_RxFilter_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 在服务中注册并添加此任务
	 * @note
	 */
	anos_err_t E0_TRX_RxFilter_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   E0_TRX_RXFILTER_TASK_NAME,
										   E0_TRX_RXFILTER_TASK_TYPE,
										   E0_TRX_RXFILTER_TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", E0_TRX_RXFILTER_TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", E0_TRX_RXFILTER_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除此任务
	 * @note
	 */
	anos_err_t E0_TRX_RxFilter_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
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
	anos_err_t E0_TRX_RxFilter_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复此任务
	 * @note
	 */
	anos_err_t E0_TRX_RxFilter_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++