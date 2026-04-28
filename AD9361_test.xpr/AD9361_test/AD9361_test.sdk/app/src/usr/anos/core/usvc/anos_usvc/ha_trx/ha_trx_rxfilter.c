/*---------------------------*\
			Include
\*---------------------------*/
#include "ha_trx_rxfilter.h" //"this_task.h"
#include "ha_trx_svc.h"		 //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

#include "anospktd.h"
#include "amp_service.h"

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

#define _TASK_NAME "svct#-ha_trx_rxfilter"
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
		fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		anos_queue_rcvq_t *rxWaitProcQ_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_rxWaitProcList_ptr;
		anos_list_t *ffEntryWaitMatchListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_ffEntryWaitMatchListFromUsr;
		anos_list_t *ffEntryMatchedListFromUsr_ptr = &fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_ffEntryMatchedListFromUsr;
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
			curPktd_ptr = ANOS_Pktd_Rx_Wait_ProcQ_Deq();

			if (curPktd_ptr == ANOS_NULL)
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc ANOS_Pktd_Rx_Wait_ProcQ_Deq Error\n\r", __FILE__, __LINE__);
				return;
			}

			//* 填充 PHY 和 MAC 层包描述符信息
			curPktd_ptr->m_hyPhyCtrl_ptr = curPktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
			curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = curPktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;
			uint8_t frame_main_type = curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype;
			uint8_t frame_type = curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type;
			anos_bool_t unknownFrameFlag = ANOS_FALSE;
			switch (frame_main_type)
			{
			case ANOS_MANAGE_FRAME_MAIN_TYPE:
				curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
												   PKTGEN_MAC_80211_HDR_OFFSET +
												   PKTGEN_MAC_80211_MANAGE_HDR_LEN;
				break;

			case ANOS_CTRL_FRAME_MAIN_TYPE:
				LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc There is no mac hdr length with ANOS_CTRL_FRAME_MAIN_TYPE!\n\r",
							 __FILE__, __LINE__);
				// curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
				//                                  PKTGEN_MAC_80211_HDR_OFFSET +
				//                                  PKTGEN_MAC_80211_CTRL_HDR_LEN;
				break;

			case ANOS_CAT_FARME_MAIN_TYPE:
				// 对于其他主类型，进一步检查具体的帧类型
				switch (frame_type)
				{
				case e_ieee80211_frm_type_cat_action:
					curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
													   PKTGEN_MAC_80211_HDR_OFFSET +
													   PKTGEN_MAC_80211_MANAGE_HDR_LEN;
					break;

				case e_ieee80211_frm_type_cat_bar:
					curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
													   PKTGEN_MAC_80211_HDR_OFFSET +
													   PKTGEN_MAC_80211_CTRL_BAR_HDR_LEN;
					break;

				case e_ieee80211_frm_type_cat_ba:
					curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
													   PKTGEN_MAC_80211_HDR_OFFSET +
													   PKTGEN_MAC_80211_CTRL_UNCOMPRESSED_BA_HDR_LEN;
					break;

				default:
					// 默认情况使用标准头部长度
					curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
													   PKTGEN_MAC_80211_HDR_OFFSET +
													   PKTGEN_MAC_80211_HDR_LEN;
					break;
				}
				break;
			case ANOS_DATA_FRAME_MAIN_TYPE:
				curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr +
												   PKTGEN_MAC_80211_HDR_OFFSET +
												   PKTGEN_MAC_80211_HDR_LEN;
				break;
			default:
				LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Unknown Frame Main Type\n\r", __FILE__, __LINE__);
				unknownFrameFlag = ANOS_TRUE;
				ANOS_Pktd_Free_ItMask(curPktd_ptr);
				break;
			}
			if (unknownFrameFlag == ANOS_TRUE)
			{
				continue;
			}

			// 非CAT帧复制一份给CORE0(Linux)侧，原有处理流程保持不变
			if (frame_main_type != CAT_FRAME_MAIN_TYPE)
			{
				int ipcSendRet = -1;
				int ipcFrameLen = (int)anos_pktd_get_pbuf_len(curPktd_ptr);
				LOCAL_PRINTF("balabala\n");

				if (curPktd_ptr->m_pbuf_start_offset_ptr != ANOS_NULL && ipcFrameLen > 0)
				{
					ipcSendRet = amp_send_eth(curPktd_ptr->m_pbuf_start_offset_ptr, ipcFrameLen, 0);
				}

				if (ipcSendRet != 0)
				{
					static uint32_t ipcFailCount = 0;
					ipcFailCount++;
					if (ipcFailCount >= 10000)
					{
						ipcFailCount = 0;
						LOCAL_PRINTF("CWR: _task[%s:%d] IPC copy forward failed\n\r", __FILE__, __LINE__);
					}
				}
			}

			// if (curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype == ANOS_MANAGE_FRAME_MAIN_TYPE)
			// {
			//     curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET + PKTGEN_MAC_80211_MANAGE_HDR_LEN;
			// }
			// else if (curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype == ANOS_CTRL_FRAME_MAIN_TYPE)
			// {
			//     LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc There is no mac hdr length with ANOS_CTRL_FRAME_MAIN_TYPE!\n\r", __FILE__, __LINE__);
			//     // curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET + PKTGEN_MAC_80211_CTRL_HDR_LEN;
			// }
			// else
			// {
			//     curPktd_ptr->m_payload_start_ptr = curPktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET + PKTGEN_MAC_80211_HDR_LEN;
			// }

			// 新增：处理BA
			if (curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type_field.maintype == CAT_FRAME_MAIN_TYPE)
			{
				// 已经将重复检测整合进新的ANOS_CAT_LMAC_Recv_Proc函数
				r = ANOS_CAT_LMAC_Recv_Proc(curPktd_ptr);
				if (r == ANOS_EOK)
				{
					// BA相关帧处理成功无需上交
					curPktd_ptr = ANOS_NULL;
					continue;
				}
				else if (r == ANOS_ERROR)
				{
					_critical_sec_end();
					LOCAL_PRINTF("ERR: CAT LMAC process pkt failed!\n\r");
					return ANOS_ERROR;
				}
			}

			// 在过滤表中匹配
			ffilter_it_ptr = ANOS_NULL;
			ffilter_tmp_ptr = ANOS_NULL;
			anos_ffilter_list_foreach_entry_safe(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				if (ffilter_it_ptr->m_filter_fun_ptr == ANOS_NULL)
				{
					_critical_sec_end();
					LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Ha filter fun Invalid\n\r", __FILE__, __LINE__);
					return;
				}

				if (ffilter_it_ptr->m_filter_fun_ptr(curPktd_ptr) == e_ffilterReturn_true)
				{
					// 如果匹配则送入匹配表
					anos_ffilter_list_del(ffEntryWaitMatchListFromUsr_ptr, ffilter_it_ptr);
					anos_ffilter_list_add_tail(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr);
				}
			}

			ba_rx_session_t *ret_rx_session_ptr = ANOS_NULL;
			// 根据匹配到的数目执行直接派送或复制派送
			ffilter_it_ptr = ANOS_NULL;
			ffilter_tmp_ptr = ANOS_NULL;
			anos_ffilter_list_foreach_entry_safe(ffEntryMatchedListFromUsr_ptr, ffilter_it_ptr, ffilter_tmp_ptr)
			{
				dstSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, ffilter_it_ptr->m_dstSvcId); // 包库服务指针
				if (dstSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(dstSvc_ptr->m_uSvcId) == ANOS_FALSE))
				{
					// 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Ha Lost Dst Svc\n\r", __FILE__, __LINE__);
					continue;
				}

				// 第一次直接派发包描述符
				if (isPktdDispatched == ANOS_FALSE)
				{
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nic:
						if (curPktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type == ANOS_CAT_DATA_FRAME_TYPE)
						{
							if (ANOS_CAT_Responder_Recv_CATData(curPktd_ptr, &ret_rx_session_ptr) == ANOS_FALSE)
								break;
						}
						else
						{
							// 非CAT数据帧不处理BA
							anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPktd_ptr->m_pktdNode));
						}

						if (ret_rx_session_ptr != ANOS_NULL)
						{
							ANOS_CAT_BA_Reorder_And_Pass_Up(ret_rx_session_ptr, &(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList));
						}
						break;
					case e_uSvcType_hamac:
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacRxList), &(curPktd_ptr->m_pktdNode));
						break;
						// // 保留
						// ANOS_Pktd_Free_ItMask(curPktd_ptr);
						// LOCAL_PRINTF("CWR: _task[%s:%d] Ha Dispatch hamac Dst Svc Type\n\r", __FILE__, __LINE__);
						// break;

					default:
						ANOS_Pktd_Free_ItMask(curPktd_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] Ha Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}
					isPktdDispatched = ANOS_TRUE;
				}
				else
				{
					// 包复制
					curPktdCopy_ptr = pktgen_pkt_copy(curPktd_ptr);
					if (curPktdCopy_ptr == ANOS_NULL)
					{
						_critical_sec_end();
						LOCAL_PRINTF("ERR: _task[%s:%d] Ha Dispatch Copy Error\n\r", __FILE__, __LINE__);
						return;
					}
					//* 根据服务类型执行派送
					switch (dstSvc_ptr->m_uSvcType)
					{
					case e_uSvcType_nic:
						anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_netdevRxList), &(curPktdCopy_ptr->m_pktdNode));
						break;
					case e_uSvcType_hamac:
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						LOCAL_PRINTF("ERR: _task[%s:%d] Ha Dispatch e_uSvcType_hamac Not Support\n\r", __FILE__, __LINE__);
						break;

					default:
						ANOS_Pktd_Free_ItMask(curPktdCopy_ptr);
						LOCAL_PRINTF("CWR: _task[%s:%d] Ha Dispatch Unknow Dst Svc Type\n\r", __FILE__, __LINE__);
						break;
					}

					// 如果不只一个匹配项则需要复制包并派送,一般来说都不会进入此分支
					// 如果确有需求,为了防止CPU阻塞可以将下方打印注释,并使用 M2M DMA 复制包
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Ha More Than One Matched\n\r", __FILE__, __LINE__);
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
				static uint32_t count = 0;
				count++;
				if (count >= 10000)
				{
					count = 0;
					LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Ha Unknow %d Pkt\n\r", __FILE__, __LINE__, count);
				}
			}
			curPktd_ptr = ANOS_NULL;
		}
		_critical_sec_end();

		return;
	}

	/**
	 * @brief 检查混合接入接收任务是否需要运行,通过检查待处理接收队列.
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
	 *       - 使用前需确保父服务(通过 Ha_Trx_Svc_Get_Usvcd 获取)已初始化且类型为 e_uSvcType_hatrx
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
		fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return e_tAssert_wait;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		anos_queue_rcvq_t *rxWaitProcQ_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_rxWaitProcList_ptr;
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
	 * @brief 初始化混合接入接收过滤任务的私有资源.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 此函数在任务启动前被调用,用于执行任务级别的初始化操作.
	 *       当前实现仅进行参数有效性检查,用户可在标记处添加自定义初始化逻辑.
	 *       函数执行失败时会打印错误日志.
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
	 * @brief 清理混合接入接收过滤任务的私有资源.
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 此函数在任务停止后被调用,用于执行任务级别的资源回收操作.
	 *       当前实现仅进行参数有效性检查,用户可在标记处添加自定义清理逻辑.
	 *       函数执行失败时会打印错误日志.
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
	 * @brief 获取混合接入接收过滤任务的任务描述符
	 * @return anos_taskmd_t* 任务描述符指针:
	 *         - 成功: 有效的任务描述符指针
	 *         - 失败: ANOS_NULL
	 * @note 用于获取任务句柄,供任务管理函数使用
	 */
	anos_taskmd_t *Ha_TRX_RxFilter_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 将接收过滤任务注册并添加到指定服务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 任务注册并添加成功
	 *         - \b ANOS_ERROR: 注册或添加失败
	 * @note 任务初始化流程:
	 *       - 注册任务到微服务框架
	 *       - 将任务添加到微服务的任务队列
	 *       任务启动后会自动处理接收队列中的包
	 */
	anos_err_t Ha_TRX_RxFilter_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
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
	 * @brief 从服务中删除接收过滤任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务销毁流程:
	 *       - 从微服务任务队列删除任务
	 *       - 重置任务描述符指针
	 *       注意: 此操作不会清理已进入处理流程的包
	 */
	anos_err_t Ha_TRX_RxFilter_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
		fg_taskmd_ptr = ANOS_NULL;

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 在服务中挂起接收过滤任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务挂起操作:
	 *       - 暂停任务执行
	 *       - 接收队列中的包不会继续处理
	 *       - 注意临界区可能中断在中间状态
	 */
	anos_err_t Ha_TRX_RxFilter_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复接收过滤任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务恢复操作:
	 *       - 重新激活任务执行
	 *       - 会处理挂起期间积累的接收队列包
	 *       - 根据队列长度可能需要较长时间处理
	 */
	anos_err_t Ha_TRX_RxFilter_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
