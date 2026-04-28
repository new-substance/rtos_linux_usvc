//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-10 16:41:48
 * File Name: anosmsg.h
 * Module Name: ANOS 集中式轻量化消息队列
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-10
 * v-beta   | 25-04-07
 * ------------------
 * Description:
 * 1. 支持3级组播(Multicast)和广播
 * 2. 消息帧结构 (anos_msg_frame_t) - 字符画表示
 * 		帧控制 (Bytes)
 * 		帧头和帧体 (10Bytes):
 * 		|-----------------|-----------------|-----------------|-----------------|-----------------|
 * 		| m_destId        | m_msgGroup      | m_srcId         | m_msgLen        | m_msgData       |
 * 		| 16 Bits         | 32 Bits         | 16 Bits         | 16 Bits         | Variable Length |
 * 		|                 | (4+12+16 Bits)  |                 |                 |                 |
 * 		|-----------------|-----------------|-----------------|-----------------|-----------------|
 *
 * 		帧头和帧体 总大小 (不含 m_msgData): 16 + 32 + 16 + 16 = 10Bytes
 *
 * 		字段说明:
 * 		- m_destId (16 Bits)        : 目的服务ID,标识消息的目标服务.
 * 		                              	- 特殊值: 0xFFFF 表示广播ID,消息将发送对应服务组.
 * 		- m_msgGroup (32 Bits)      : 组播消息组,用于组播消息的分组.
 * 		  - m_groupMask0_4b (4 Bits) 	: 最高级组掩码,取值范围 0~15.
 * 		  - m_groupMask1_12b (12 Bits)	: 组掩码1,取值范围 0~4095.
 * 		  - m_groupMask2_16b (16 Bits)	: 最低级组掩码,取值范围 0~65535.
 * 		                              		- 特殊值: 0xF_FFF_FFFF 表示广播消息组,消息将发送到所有服务.
 * 		- m_srcId (16 Bits)         : 源服务ID,标识消息的发送服务.
 * 		- m_msgLen (16 Bits)        : 消息长度,指示 m_msgData 的字节数.
 * 		- m_msgData (Variable Length): 实际消息数据,长度由 m_msgLen 指定.
 *
 * 		实际分配时需加上 m_msgData 长度.
 *
 * 3.消息发送方式:
 *		(1). 发送给单一服务: destID 不为 0xFFFF, Group 被忽略(默认 0xFFBADBAD)
 *		(2). 发送某一级服务: destID 为 0xFFFF, Group 按掩码匹配
 *		(3). 广播: destID 为 0xFFFF, Group 为 0xFFFF_FFFF
 * 4.对于消息 超时机制 和 传输失败机制:
 * 		(1). ANOS消息处理任务 本身不提供超时机制,如有特定应用如传感器阵列等任务需要用到的
 * 			需要用户使用 软件计时器(twtim) 握手实现
 *		(2). ANOS消息处理任务 提供异步传输失败机制 消息处理任务会返回 NACK 消息 但是用户需要
 * 			自行处理 NACK 分支
 * 		(3). 服务间消息通过 msgID 和 时间戳(gtim_cnt) 唯一区分
 * 		(4). 对于组播和广播不论有没有目的服务都不会返回错误
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosmsg.h"
#include "anostask.h"
#include "anossem.h"
#include "anosmp.h"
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

// 释放信号量
#define _anos_msg_set_sem() anos_sem_set(&g_anos_uSvcMsgTaskRecvSem)
// 获取信号量(不等待)
#define _anos_msg_get_sem() anos_sem_get(&g_anos_uSvcMsgTaskRecvSem, 0)

	/**
	 * @brief 微服务消息处理接收队列信号量
	 * @note 未测试
	 */
	anos_sem_t g_anos_uSvcMsgTaskRecvSem;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 微服务消息处理接收队列
	 * @note 临界区内服务消息接收队列
	 */
	static anos_list_t fg_anos_uSvcMsgTaskRecvList;
	static anos_list_t *fg_anos_uSvcMsgTaskRecvList_ptr = ANOS_NULL;

	/**
	 * @brief 微服务消息条目池
	 */
	static anos_list_t fg_anos_uSvcMsgPoolList;
	static anos_list_t *fg_anos_uSvcMsgPoolList_ptr = ANOS_NULL;

	/**
	 * @brief 微服务消息处理任务描述符指针
	 * @note 属于内核单任务(默认最高优先级)
	 */
	anos_taskmd_t *fg_anos_uSvcMsg_taskmd_ptr;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static anos_task_assert_t _anos_msg_task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void _anos_msg_task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	static anos_msg_frame_t *anos_msg_recv_from_task(void);
	static anos_err_t _anos_msg_send_to_svc(anos_usvcd_t *f_destSvc_ptr, anos_msg_frame_t *f_msg_ptr);
	static anos_err_t _anos_msg_copy(anos_msg_frame_t *f_msgDest_ptr, anos_msg_frame_t *f_msgSrc_ptr);
	static anos_bool_t _anos_msg_match_group(anos_usvcd_t *f_destSvc_ptr, anos_msg_frame_t *f_msg_ptr);

	static anos_err_t anos_msg_send_nack_to_svc(anos_usvcd_t *f_destSvc_ptr,
												anos_msg_frame_t *f_msgNeedNack_ptr,
												int8_t f_errCode);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 微服务消息处理任务断言函数
	 * @param f_usrPara_ptr NULL
	 * @return anos_task_assert_t
	 * @note 当 微服务消息处理接收队列 信号量大于0 时运行消息处理任务
	 * 		否则等待
	 */
	static anos_task_assert_t _anos_msg_task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		f_usrPara_ptr = ANOS_NULL;

		if (g_anos_uSvcMsgTaskRecvSem.m_count > 0)
		{
			return e_tAssert_run;
		}
		return e_tAssert_wait;
	}

	/**
	 * @brief 微服务消息处理任务函数
	 * @details 处理服务间通信的核心任务,从全局消息队列接收消息并根据目的 ID 分发.
	 *          支持单播(直接发送)和组播(复制并发送),仅转发给运行中的服务.
	 *
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效任务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_usrPara_ptr    用户参数指针,未使用,始终置为 NULL
	 * @return None
	 *
	 * @note - 子函数(anos_msg_alloc, anos_msg_free, anos_msg_send_to_svc, anos_msg_send_nack_to_svc, _anos_msg_copy)
	 *         内部包含临界区保护,确保线程安全.
	 *       - 仅处理状态为 e_msgStatus_pending 的消息.
	 *       - 单播失败时发送 NACK,组播失败时跳过并释放备份消息.
	 *       - 若参数无效或处理失败,通过 LOCAL_PRINTF 输出错误或警告.
	 *
	 * @see g_anos_usvc_ht_ptr, g_usr_usvc_ht_ptr, anos_msg_send_to_svc, anos_msg_send_nack_to_svc, _anos_msg_copy
	 *
	 * @par API 功能:
	 *      1. 检查任务描述符,若无效则退出.
	 *      2. 循环从队列获取消息,检查状态,仅处理 pending 消息.
	 *      3. 单播:查找源和目的服务,若目的运行则发送,否则回执 NACK.
	 *      4. 组播:遍历服务哈希表,匹配组 ID,复制并发送给运行服务.
	 *      5. 处理完释放原消息.
	 */
	void _anos_msg_task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		f_usrPara_ptr = NULL;
		anos_err_t r = ANOS_EOK;

		if (f_thisTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _anos_msg_task Invalid\n\r");
			return;
		}

		//* 临界区内消息转发
		while (_anos_msg_get_sem() == ANOS_SEMEOK)
		{
			//* 弹出消息
			anos_list_t *tmpNode_ptr;
			anos_msg_frame_t *tmpMsg_ptr;

			_critical_sec_start(get_msg);
			tmpNode_ptr = anos_list_pop_head(fg_anos_uSvcMsgTaskRecvList_ptr);
			_critical_sec_end(get_msg);

			if (tmpNode_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: _anos_msg_task Get Msg Error\n\r");
				return;
			}
			tmpMsg_ptr = anos_msg_list_entry(tmpNode_ptr);

			// 仅处理 pending 消息
			if (tmpMsg_ptr->m_msgCtrl.m_msgStatus != e_msgStatus_pending)
			{
				LOCAL_PRINTF("CWR: _anos_msg_task Msg Status Error : {%d->%d}\n\r",
							 tmpMsg_ptr->m_srcId,
							 tmpMsg_ptr->m_destId);
				anos_msg_free(tmpMsg_ptr);
				tmpMsg_ptr = ANOS_NULL;
				continue;
			}

			//* 解析消息
			// --- 详情见 visio 状态机
			// l2 源ID断言 (顺便做了目的ID断言)
			anos_usvcd_t *tmpSrcSvc_ptr;
			anos_usvcd_t *tmpDestSvc_ptr;
			_critical_sec_start(ast_svc);
			tmpSrcSvc_ptr = (anos_usvcd_t *)anos_hash_table_find(g_anos_usvc_ht_ptr, &(tmpMsg_ptr->m_srcId));
			tmpDestSvc_ptr = (anos_usvcd_t *)anos_hash_table_find(g_anos_usvc_ht_ptr, &(tmpMsg_ptr->m_destId));
			_critical_sec_end(ast_svc);

			if (tmpSrcSvc_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("CWR: Unknow SrcID[%d]! \n\r", tmpMsg_ptr->m_srcId);
				// 跳过并释放此消息
				anos_msg_free(tmpMsg_ptr);
				tmpMsg_ptr = ANOS_NULL;
				continue;
			}

			// l2 目的ID断言
			if (tmpMsg_ptr->m_destId == ANOS_MSG_MULTICAST_SVCID)
			{
				// 如果是多播服务ID则直接去看服务组,这里就不进行处理
			}
			else
			{
				// 如果是单播服务ID则处理
				if (tmpDestSvc_ptr == ANOS_NULL)
				{
					LOCAL_PRINTF("CWR: Unknow dest Svc[%d] : {%d->%d}! \n\r",
								 tmpMsg_ptr->m_destId,
								 tmpMsg_ptr->m_srcId,
								 tmpMsg_ptr->m_destId);
					// 确认源Svc Running 然后 发送 消息传输失败回执(NACK) [消息打回]
					if (tmpSrcSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
					{
						r = anos_msg_send_nack_to_svc(tmpSrcSvc_ptr, tmpMsg_ptr, ANOS_MSG_ERR_CODE_NO_DEST);
						if (r != ANOS_EOK)
						{
							LOCAL_PRINTF("ERR: _anos_msg_task: ANOS_MSG_ERR_CODE_NO_DEST : {%d->%d}!\n\r",
										 tmpMsg_ptr->m_srcId,
										 tmpMsg_ptr->m_destId);
						}
					}
					else
					{
						LOCAL_PRINTF("CWR: Lost src Svc[%d] When NACK \n\r", tmpMsg_ptr->m_srcId);
					}
					// 跳过并释放此消息
					anos_msg_free(tmpMsg_ptr);
					tmpMsg_ptr = ANOS_NULL;
					continue;
				}
				else
				{
					// 确认目的Svc Running 然后 发送 消息
					if (tmpDestSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
					{
						if (tmpDestSvc_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr != ANOS_NULL)
						{
							// 如果目标服务有消息处理能力则发送
							r = _anos_msg_send_to_svc(tmpDestSvc_ptr, tmpMsg_ptr);
							if (r != ANOS_EOK)
							{
								LOCAL_PRINTF("ERR: _anos_msg_task: send_to_svc Error : {%d->%d}!\n\r",
											 tmpMsg_ptr->m_srcId,
											 tmpMsg_ptr->m_destId);
							}
						}
						else
						{
							// 如果目标服务无消息处理能力则 [消息打回]
							r = anos_msg_send_nack_to_svc(tmpSrcSvc_ptr, tmpMsg_ptr, ANOS_MSG_ERR_CODE_DEST_NO_CAP);
							if (r != ANOS_EOK)
							{
								LOCAL_PRINTF("ERR: _anos_msg_task: ANOS_MSG_ERR_CODE_DEST_NO_CAP : {%d->%d}!\n\r",
											 tmpMsg_ptr->m_srcId,
											 tmpMsg_ptr->m_destId);
							}
							// 跳过并释放此消息
							anos_msg_free(tmpMsg_ptr);
							tmpMsg_ptr = ANOS_NULL;
						}
					}
					else // 目的服务未运行 [消息打回]
					{
						LOCAL_PRINTF("CWR: dest Svc[%d] Stoped : {%d->%d}! \n\r",
									 tmpMsg_ptr->m_destId,
									 tmpMsg_ptr->m_srcId,
									 tmpMsg_ptr->m_destId);
						r = anos_msg_send_nack_to_svc(tmpSrcSvc_ptr, tmpMsg_ptr, ANOS_MSG_ERR_CODE_DEST_STOPED);
						if (r != ANOS_EOK)
						{
							LOCAL_PRINTF("ERR: _anos_msg_task: ANOS_MSG_ERR_CODE_DEST_STOPED : {%d->%d}!\n\r",
										 tmpMsg_ptr->m_srcId,
										 tmpMsg_ptr->m_destId);
						}
						anos_msg_free(tmpMsg_ptr);
						tmpMsg_ptr = ANOS_NULL;
					}
					continue;
				}
			}

			// l2 消息组断言 (这里要处理组播或者广播了,注意要把自己剔除掉)
			anos_hash_node_t *itHashNode_ptr = ANOS_NULL;
			anos_usvcd_t *itSvc_ptr = ANOS_NULL;
			anos_hash_node_t *tmpHashNode_ptr = ANOS_NULL;
			anos_msg_frame_t *backupMsg_ptr = ANOS_NULL;

			anos_hash_table_foreach_safe(g_anos_usvc_ht_ptr, itHashNode_ptr, tmpHashNode_ptr)
			{
				itSvc_ptr = (anos_usvcd_t *)itHashNode_ptr->m_val_ptr;
				if (itSvc_ptr->m_uSvcId == tmpMsg_ptr->m_srcId)
				{
					// 不转发给发送源服务
					continue;
				}

				if (_anos_msg_match_group(itSvc_ptr, tmpMsg_ptr) == ANOS_TRUE) // 如果掩码匹配成功则发送消息
				{
					if (itSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
					{
						// 目标服务运行则进行下一步发送断言
						if (itSvc_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr != ANOS_NULL)
						{
							// 如果目标服务有消息处理能力 则 构建新消息备份并发送
							backupMsg_ptr = anos_msg_alloc();
							if (backupMsg_ptr == ANOS_NULL)
							{
								LOCAL_PRINTF("ERR: _anos_msg_task: broadcast alloc Error : {%d->%d}!\n\r",
											 tmpMsg_ptr->m_srcId,
											 tmpMsg_ptr->m_destId);
								continue;
							}
							r |= _anos_msg_copy(backupMsg_ptr, tmpMsg_ptr);
							backupMsg_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_pending;
							r |= _anos_msg_send_to_svc(itSvc_ptr, backupMsg_ptr);
							if (r != ANOS_EOK)
							{
								LOCAL_PRINTF("ERR: _anos_msg_task: broadcast send_to_svc Error : {%d->%d}!\n\r",
											 backupMsg_ptr->m_srcId,
											 backupMsg_ptr->m_destId);
								anos_msg_free(backupMsg_ptr);
								backupMsg_ptr = ANOS_NULL;
								continue;
							}
						}
						// else
						// {
						// 	// 如果目标服务无消息处理能力则 [直接跳过 / 消息打回(解除注释启用)]
						// 	LOCAL_PRINTF("CWR: _anos_msg_task: ANOS_MSG_ERR_CODE_DEST_NO_CAP : {%d->%d}!\n\r",
						// 				 tmpMsg_ptr->m_srcId,
						// 				 itSvc_ptr->m_uSvcId);
						// 	r = anos_msg_send_nack_to_svc(tmpSrcSvc_ptr, tmpMsg_ptr, ANOS_MSG_ERR_CODE_DEST_NO_CAP);
						// 	if (r != ANOS_EOK)
						// 	{
						// 		LOCAL_PRINTF("ERR: _anos_msg_task: ANOS_MSG_ERR_CODE_DEST_NO_CAP : {%d->%d}!\n\r",
						// 					 tmpMsg_ptr->m_srcId,
						// 					 itSvc_ptr->m_uSvcId);
						// 	}
						// 	continue;
						// }
					}
					// else
					// {
					// 	// 如果服务不工作则不执行任何操作,直接跳过
					// }
				}
				// else
				// {
				// 	// 如果未匹配上直接跳过
				// }
			}
			// 释放掉原消息
			anos_msg_free(tmpMsg_ptr);
			tmpMsg_ptr = ANOS_NULL;
			continue;
		}
	}

	/**
	 * @brief 消息处理任务接收消息帧
	 * @details 从消息处理任务的接收队列中获取一个已处理的消息帧(anos_msg_frame_t),
	 *          并将其状态设置为使用中,交还给用户.
	 *
	 * @return anos_msg_frame_t*
	 *         - \b 非 NULL: 成功接收的消息帧指针
	 *         - \b ANOS_NULL: 接收失败(队列为空 状态错误或信号量获取失败)
	 *
	 * @note - 默认有临界区保护(通过 _critical_sec_start/end 实现).
	 *       - 仅接收状态为 ANOS_MSG_STATUS_FINISH 的消息帧(已由消息处理任务处理).
	 *       - 接收后消息帧状态变为 ANOS_MSG_STATUS_USING.
	 *
	 * @see anos_msg_send_to_task, fg_anos_uSvcMsgTaskRecvList_ptr
	 */
	static anos_msg_frame_t *anos_msg_recv_from_task(void)
	{
		anos_list_t *tmpNode_ptr;
		anos_msg_frame_t *r_msgFrame_ptr;

		_critical_sec_start();
		if (_anos_msg_get_sem() == ANOS_SEMEOK)
		{
			tmpNode_ptr = anos_list_pop_head(fg_anos_uSvcMsgTaskRecvList_ptr);
			if (tmpNode_ptr == ANOS_NULL)
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: msg_recv Error\n\r");
				return ANOS_NULL;
			}
			r_msgFrame_ptr = anos_msg_list_entry(tmpNode_ptr);
			if (r_msgFrame_ptr->m_msgCtrl.m_msgStatus != e_msgStatus_finish)
			{
				// 仅有经过消息处理任务处理的消息才可以被接收
				_critical_sec_end();
				LOCAL_PRINTF("ERR: msg_recv Status Error\n\r");
				return ANOS_NULL;
			}
			r_msgFrame_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_using; // 交还到用户手中
		}
		else
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: msg_recv No Sem\n\r");
			return ANOS_NULL;
		}
		_critical_sec_end();
		return r_msgFrame_ptr;
	}

	/**
	 * @brief 发送消息到服务
	 * @details 该函数将消息帧 (f_msg_ptr) 发送到目标服务 (f_destSvc_ptr) 的本地消息队列.
	 *          发送前检查消息状态,成功后将消息状态置为完成并加入队列尾部.
	 *
	 * @param f_destSvc_ptr   目标服务描述符指针,类型为 anos_usvcd_t*,指向接收消息的服务结构体
	 *        有效参数:
	 *        - \b 非 NULL:必须指向有效的 anos_usvcd_t 结构体
	 *        - \b ANOS_NULL:无效参数,将导致函数失败
	 * @param f_msg_ptr       消息帧指针,类型为 anos_msg_frame_t*,指向待发送的消息结构体
	 *        有效参数:
	 *        - \b 非 NULL:必须指向有效的 anos_msg_frame_t 结构体
	 *        - \b ANOS_NULL:无效参数,将导致函数失败
	 * @return anos_err_t
	 *         - \b ANOS_EOK:消息发送成功,成功加入目标服务队列
	 *         - \b ANOS_ERROR:发送失败,可能原因包括参数无效 消息状态错误 服务未运行或服务无消息处理能力
	 *
	 * @note - 函数在临界区 (_critical_sec_start/end) 内操作,确保线程安全.
	 *       - 仅发送状态为 e_msgStatus_pending 的消息,其他状态将导致失败.
	 *       - 发送成功后,消息状态变更为 e_msgStatus_finish,并添加至目标服务的本地消息队列尾部 (m_localMsgList_ptr).
	 *       - 若参数无效 服务已停止或服务无消息处理能力,会通过 LOCAL_PRINTF 输出错误信息.
	 *       - 本函数及其变体 anos_msg_send_nack_to_svc 仅限消息处理任务 (_anos_msg_task) 调用.
	 *
	 * @see anos_msg_frame_t, anos_usvcd_t, anos_msg_send_nack_to_svc
	 */
	anos_err_t _anos_msg_send_to_svc(anos_usvcd_t *f_destSvc_ptr, anos_msg_frame_t *f_msg_ptr)
	{
		if (f_destSvc_ptr == ANOS_NULL || f_msg_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_send_to_svc Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_msg_ptr->m_msgCtrl.m_msgStatus != e_msgStatus_pending)
		{
			LOCAL_PRINTF("ERR: msg_send_to_svc Status Error\n\r");
			return ANOS_ERROR;
		}

		if (f_destSvc_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_send_to_svc Dest Svc No Cap\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		if (f_destSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
		{
			f_msg_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_finish;
			anos_list_add_tail(f_destSvc_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr,
							   &(f_msg_ptr->m_msgFrameNode));
			_critical_sec_end();
			return ANOS_EOK;
		}
		_critical_sec_end();

		LOCAL_PRINTF("ERR: msg_send_to_svc Dest Svc Stopped\n\r");
		return ANOS_ERROR;
	}

	/**
	 * @brief 复制消息帧的帧体
	 * @details 该函数将源消息帧 (f_msgSrc_ptr) 的帧路由和帧数据字段复制到目标消息帧 (f_msgDest_ptr).
	 *          仅复制帧体部分(不包括帧控制字段,如 m_msgFrameNode m_frameID 和 m_msgCtrl),
	 *          用于在消息处理中重用或转发消息内容.
	 *
	 * @param f_msgDest_ptr   目标消息帧指针,类型为 anos_msg_frame_t*,接收复制数据的消息帧
	 *        有效参数:
	 *        - \b 非 NULL: 有效的目标消息帧指针
	 *        - \b ANOS_NULL: 无效参数,将导致函数失败
	 * @param f_msgSrc_ptr    源消息帧指针,类型为 anos_msg_frame_t*,提供复制数据的消息帧
	 *        有效参数:
	 *        - \b 非 NULL: 有效的源消息帧指针
	 *        - \b ANOS_NULL: 无效参数,将导致函数失败
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 成功完成消息帧复制
	 *         - \b ANOS_ERROR: 操作失败,通常由于参数无效
	 *
	 * @note - 仅复制帧路由 (m_destId, ms_msgGroup, m_srcId) 和帧数据 (m_msgLen, m_msgData) 字段.
	 *       - 不修改帧控制字段 (m_msgFrameNode, m_frameID, m_msgCtrl),保持目标消息帧的原有控制信息.
	 *       - 若参数无效,会通过 LOCAL_PRINTF 输出错误信息.
	 * 		 - 默认有临界区保护
	 */
	static anos_err_t _anos_msg_copy(anos_msg_frame_t *f_msgDest_ptr, anos_msg_frame_t *f_msgSrc_ptr)
	{
		if (f_msgDest_ptr == ANOS_NULL || f_msgSrc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_copy Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_msgDest_ptr->m_destId = f_msgSrc_ptr->m_destId;
		f_msgDest_ptr->ms_msgGroup.m_groupMask0_4b = f_msgSrc_ptr->ms_msgGroup.m_groupMask0_4b;
		f_msgDest_ptr->ms_msgGroup.m_groupMask1_12b = f_msgSrc_ptr->ms_msgGroup.m_groupMask1_12b;
		f_msgDest_ptr->ms_msgGroup.m_groupMask2_16b = f_msgSrc_ptr->ms_msgGroup.m_groupMask2_16b;
		f_msgDest_ptr->m_srcId = f_msgSrc_ptr->m_srcId;
		f_msgDest_ptr->m_msgLen = f_msgSrc_ptr->m_msgLen;
		memcpy(f_msgDest_ptr->m_msgData, f_msgSrc_ptr->m_msgData, f_msgSrc_ptr->m_msgLen);
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 服务组 ID 匹配函数
	 * @details 检查目标服务 (f_destSvc_ptr) 的组 ID 与消息帧 (f_msg_ptr) 的组 ID 是否匹配.
	 *          采用掩码匹配规则:除去消息中设为掩码的位(全 1)外,其余位必须完全相同.
	 *
	 * @param f_destSvc_ptr   目标服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_msg_ptr       消息帧指针,类型为 anos_msg_frame_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效消息帧
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_bool_t
	 *         - \b ANOS_TRUE: 组 ID 匹配成功
	 *         - \b ANOS_FALSE: 匹配失败或参数无效
	 *
	 * @note - 掩码匹配规则:消息组 ID 的掩码位(全 1,如 GID0=0xF, GID1=0xFFF, GID2=0xFFFF)自动匹配,
	 *         非掩码位需与服务组 ID 完全相同.
	 *       - 若服务组 ID 非法(等于掩码值),返回 ANOS_FALSE.
	 *       - 函数为静态函数,限制在当前文件作用域内使用.
	 *       - 若参数无效或匹配失败,会通过 LOCAL_PRINTF 输出错误信息.
	 *
	 * @see anos_usvcd_t, anos_msg_frame_t
	 *
	 * @par API 逻辑:
	 *      1. 检查参数有效性,若无效返回 ANOS_FALSE.
	 *      2. 提取服务和消息的组 ID(GID0 GID1 GID2),应用掩码.
	 *      3. 检查服务 GID 是否非法,若非法返回 ANOS_FALSE.
	 *      4. 判断消息 GID 是否为掩码,若是则自动匹配,否则比较对应位.
	 *      5. 若三级 GID 均匹配,返回 ANOS_TRUE,否则返回 ANOS_FALSE.
	 *      6. 默认有临界区保护.
	 */
	static anos_bool_t _anos_msg_match_group(anos_usvcd_t *f_destSvc_ptr, anos_msg_frame_t *f_msg_ptr)
	{
		if (f_destSvc_ptr == ANOS_NULL || f_msg_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_match_group Invalid\n\r");
			return ANOS_FALSE;
		}

		_critical_sec_start();
		// 目标服务GID
		uint32_t destGID0 = f_destSvc_ptr->ms_uSvcGroup.m_groupMask0_4b & ANOS_MSG_GID0_MASK;
		uint32_t destGID1 = f_destSvc_ptr->ms_uSvcGroup.m_groupMask1_12b & ANOS_MSG_GID1_MASK;
		uint32_t destGID2 = f_destSvc_ptr->ms_uSvcGroup.m_groupMask2_16b & ANOS_MSG_GID2_MASK;

		// 消息内GID
		uint32_t msgGID0 = f_msg_ptr->ms_msgGroup.m_groupMask0_4b & ANOS_MSG_GID0_MASK;
		uint32_t msgGID1 = f_msg_ptr->ms_msgGroup.m_groupMask1_12b & ANOS_MSG_GID1_MASK;
		uint32_t msgGID2 = f_msg_ptr->ms_msgGroup.m_groupMask2_16b & ANOS_MSG_GID2_MASK;
		_critical_sec_end();

		// 目标服务GID不合法
		if (destGID0 == ANOS_MSG_GID0_MASK ||
			destGID1 == ANOS_MSG_GID1_MASK ||
			destGID2 == ANOS_MSG_GID2_MASK)
		{
			LOCAL_PRINTF("ERR: msg_match_group destGID Error\n\r");
			return ANOS_FALSE;
		}

		// 判断掩码位
		anos_bool_t isMsgGID0Mask = (msgGID0 == ANOS_MSG_GID0_MASK) ? ANOS_TRUE : ANOS_FALSE;
		anos_bool_t isMsgGID1Mask = (msgGID1 == ANOS_MSG_GID1_MASK) ? ANOS_TRUE : ANOS_FALSE;
		anos_bool_t isMsgGID2Mask = (msgGID2 == ANOS_MSG_GID2_MASK) ? ANOS_TRUE : ANOS_FALSE;

		// 判断非掩码位是否完全相等
		anos_bool_t isGID0Match = ANOS_FALSE;
		anos_bool_t isGID1Match = ANOS_FALSE;
		anos_bool_t isGID2Match = ANOS_FALSE;

		if (isMsgGID0Mask)
		{
			isGID0Match = ANOS_TRUE;
		}
		else
		{
			isGID0Match = (destGID0 == msgGID0) ? ANOS_TRUE : ANOS_FALSE;
		}
		if (isMsgGID1Mask)
		{
			isGID1Match = ANOS_TRUE;
		}
		else
		{
			isGID1Match = (destGID1 == msgGID1) ? ANOS_TRUE : ANOS_FALSE;
		}
		if (isMsgGID2Mask)
		{
			isGID2Match = ANOS_TRUE;
		}
		else
		{
			isGID2Match = (destGID2 == msgGID2) ? ANOS_TRUE : ANOS_FALSE;
		}

		// 返回结果
		if (isGID0Match == ANOS_TRUE &&
			isGID1Match == ANOS_TRUE &&
			isGID2Match == ANOS_TRUE)
		{
			return ANOS_TRUE;
		}
		return ANOS_FALSE;
	}

	/**
	 * @brief 发送否定应答消息到指定服务
	 * @details 该函数为指定服务 (f_destSvc_ptr) 创建并发送一个错误消息帧 (NACK),基于原始消
	 * 			息帧 (f_msgNeedNack_ptr) 的信息.新消息帧将被标记为错误类型并完成状态,并直接
	 * 			发送到目标服务的接收队列.
	 *
	 * @param f_destSvc_ptr 目标服务指针,类型为 anos_usvcd_t*,指向接收错误消息的服务
	 *        有效参数:
	 *        - \b 非 NULL: 有效的服务指针
	 *        - \b ANOS_NULL: 无效参数,将导致函数失败
	 * @param f_msgNeedNack_ptr   原始消息帧指针,类型为 anos_msg_frame_t*,需要响应的消息
	 *        有效参数:
	 *        - \b 非 NULL: 有效的消息帧指针
	 *        - \b ANOS_NULL: 无效参数,将导致函数失败
	 * @param f_errCode           错误码,8 位有符号整数,表示否定应答的原因
	 *        有效参数:
	 *        - \b ANOS_MSG_ERR_CODE_NO_DEST (-1): 无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_DEST_STOPED (-2): 目标服务已停止
	 *        - \b ANOS_MSG_ERR_CODE_GROUP_NO_DEST (-3): 组播无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_GROUP_DEST_STOPED (-4): 组播目标服务已停止
	 *        - \b ANOS_MSG_ERR_CODE_BROADCAST_NO_DEST (-5): 广播无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_BROADCAST_DEST_STOPED (-6): 广播目标服务已停止
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 成功创建并发送错误消息帧
	 *         - \b ANOS_ERROR: 操作失败,可能原因包括无效参数或消息分配失败
	 *
	 * @note - 函数包含消息创建和发送逻辑,仅限消息处理任务 (_anos_msg_task) 调用.
	 *       - 使用 anos_msg_alloc 分配新消息帧,失败时返回 ANOS_ERROR.
	 *       - m_msgFrameNode 和 m_frameID 保持默认值,不予修改.
	 *       - 若参数无效或分配失败,会通过 LOCAL_PRINTF 输出错误信息.
	 *       - 发送操作通过 _anos_msg_send_to_svc 实现,直接将消息放入目标服务接收队列.
	 * 		 - 默认有临界区保护
	 *
	 * @see anos_msg_alloc, _anos_msg_send_to_svc, anos_msg_frame_t, anos_usvcd_t
	 */
	anos_err_t anos_msg_send_nack_to_svc(anos_usvcd_t *f_destSvc_ptr,
										 anos_msg_frame_t *f_msgNeedNack_ptr,
										 int8_t f_errCode)
	{
		if (f_destSvc_ptr == ANOS_NULL || f_msgNeedNack_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: send_nack_to_svc Invalid\n\r");
			return ANOS_ERROR;
		}
		anos_err_t r;
		anos_msg_frame_t *tmpErrMsg_ptr;
		tmpErrMsg_ptr = anos_msg_alloc();
		if (tmpErrMsg_ptr == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: send_nack_to_svc msg_alloc Error\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		// m_msgFrameNode 不操作
		// m_frameID 不操作
		tmpErrMsg_ptr->m_destId = f_msgNeedNack_ptr->m_destId;
		tmpErrMsg_ptr->ms_msgGroup.m_groupMask0_4b = f_msgNeedNack_ptr->ms_msgGroup.m_groupMask0_4b;
		tmpErrMsg_ptr->ms_msgGroup.m_groupMask1_12b = f_msgNeedNack_ptr->ms_msgGroup.m_groupMask1_12b;
		tmpErrMsg_ptr->ms_msgGroup.m_groupMask2_16b = f_msgNeedNack_ptr->ms_msgGroup.m_groupMask2_16b;
		tmpErrMsg_ptr->m_srcId = f_msgNeedNack_ptr->m_srcId;
		tmpErrMsg_ptr->m_msgLen = f_msgNeedNack_ptr->m_msgLen;
		tmpErrMsg_ptr->m_msgCtrl.m_msgErrCode = f_errCode;
		tmpErrMsg_ptr->m_msgCtrl.m_msgType = ANOS_MSG_TYPE_ERR;
		// m_msgStatus 应当为 pending 否则会在 _anos_msg_send_to_svc 内失败
		tmpErrMsg_ptr->m_msgCtrl.m_msgStatus = f_msgNeedNack_ptr->m_msgCtrl.m_msgStatus;
		tmpErrMsg_ptr->m_msgCtrl.m_msgTimeStamp = f_msgNeedNack_ptr->m_msgCtrl.m_msgTimeStamp;
		memcpy(tmpErrMsg_ptr->m_msgData, f_msgNeedNack_ptr->m_msgData, tmpErrMsg_ptr->m_msgLen);
		_critical_sec_end();

		// 此函数仅能由消息处理任务(_anos_msg_task)调用,直接回执到对应服务接收队列
		r = _anos_msg_send_to_svc(f_destSvc_ptr, tmpErrMsg_ptr);
		if (r != ANOS_EOK)
		{
			anos_msg_free(tmpErrMsg_ptr);
			LOCAL_PRINTF("ERR: send_nack_to_svc send Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 服务间消息初始化
	 * @details 初始化服务间消息系统,包括消息处理任务的接收队列 消息信号量和消息条目池.
	 *          该函数在系统启动时调用,用于准备消息通信的基础设施.
	 *
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 初始化成功
	 *         - \b ANOS_EASSERT: 断言失败(消息帧结构体大小超过限制)
	 *
	 * @note - 在 ANOS_USvc_Init 内调用.
	 *       - 初始化内容包括:
	 *         1. 消息处理任务的接收队列(fg_anos_uSvcMsgTaskRecvList).
	 *         2. 消息信号量(g_anos_uSvcMsgTaskRecvSem).
	 *         3. 消息条目池(fg_anos_uSvcMsgPoolList),包含多个消息帧(anos_msg_frame_t).
	 *       - 要求 anos_msg_frame_t 结构体大小不超过 ANOS_SVCMSG_PER_SIZE.
	 *       - 当前消息处理任务(fg_anos_uSvcMsg_taskmd)
	 *
	 * @see ANOS_USvc_Init, anos_msg_frame_t, fg_anos_uSvcMsgPoolList
	 */
	anos_err_t _anos_msg_init(void)
	{
		// 断言检查:确保消息帧结构体大小不超过每块内存限制
		ANOS_DASSERT(sizeof(anos_msg_frame_t) < ANOS_SVCMSG_PER_SIZE,
					 "ERR: Message Frame Struct Size is too Large!\n\r", ANOS_EASSERT);
		int a = sizeof(anos_msg_frame_t);
		//* 初始化消息处理任务接收队列
		fg_anos_uSvcMsgTaskRecvList_ptr = &fg_anos_uSvcMsgTaskRecvList;
		anos_list_init(fg_anos_uSvcMsgTaskRecvList_ptr);

		//* 初始化消息信号量
		// g_anos_uSvcMsgTaskRecvSem 用于同步消息处理任务,初始值为 0
		anos_sem_init(&g_anos_uSvcMsgTaskRecvSem, 0);

		//* 初始化消息条目池子
		fg_anos_uSvcMsgPoolList_ptr = &fg_anos_uSvcMsgPoolList;
		anos_list_init(fg_anos_uSvcMsgPoolList_ptr);

		// 遍历消息池中的每个消息块,初始化 anos_msg_frame_t 结构体
		uint8_t *tmpU8_ptr;
		tmpU8_ptr = g_anosSvcMsg_mpd.m_baseAddr;
		memset(tmpU8_ptr, 0, g_anosSvcMsg_mpd.m_totalSize);
		anos_msg_frame_t *tmpFrame_ptr = (anos_msg_frame_t *)tmpU8_ptr;
		uint32_t ix;
		for (ix = 0; ix < g_anosSvcMsg_mpd.m_blockTotalNum; ix++)
		{
			// 初始化消息帧节点(双向链表节点)
			anos_list_init(&(tmpFrame_ptr->m_msgFrameNode));

			// 设置消息ID为索引值,用于唯一标识消息帧
			tmpFrame_ptr->m_frameID = ix;

			// 设置帧状态为空闲,表示消息块可用
			tmpFrame_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_free;
			tmpFrame_ptr->m_msgCtrl.m_msgType = ANOS_MSG_TYPE_NORMAL;
			tmpFrame_ptr->m_msgCtrl.m_msgErrCode = ANOS_MSG_ERR_CODE_OK;
			tmpFrame_ptr->m_msgCtrl.m_msgTimeStamp = 0;

			// 初始化路由字段为 0
			tmpFrame_ptr->m_destId = 0;
			tmpFrame_ptr->ms_msgGroup.m_groupMask0_4b = 0;
			tmpFrame_ptr->ms_msgGroup.m_groupMask1_12b = 0;
			tmpFrame_ptr->ms_msgGroup.m_groupMask2_16b = 0;
			tmpFrame_ptr->m_srcId = 0;

			// 初始化消息长度为 0
			tmpFrame_ptr->m_msgLen = 0;

			// 注释掉的数据域清零操作(可选)
			// memset(tmpFrame_ptr->m_msgData, 0, ANOS_MSG_MAXLEN);

			// 将消息帧加池子待用
			anos_list_add_tail(fg_anos_uSvcMsgPoolList_ptr, &(tmpFrame_ptr->m_msgFrameNode));

			// 移动到下一个消息块(按每块大小偏移)
			tmpFrame_ptr = (anos_msg_frame_t *)((uint8_t *)tmpFrame_ptr + g_anosSvcMsg_mpd.m_blockPerSize);
		}

		//* 初始化消息处理任务

		fg_anos_uSvcMsg_taskmd_ptr = ANOS_Task_Reg_ItMask(ANOS_MSG_TASK_NAME,
														  e_tType_resident,
														  e_tPriority_0,
														  _anos_msg_task,
														  ANOS_NULL,
														  _anos_msg_task_ast,
														  ANOS_NULL,
														  ANOS_NULL,
														  ANOS_NULL,
														  ANOS_NULL,
														  ANOS_NULL);
		ANOS_Task_Add_ItMask(fg_anos_uSvcMsg_taskmd_ptr);

		return ANOS_EOK;
	}

	/**
	 * @brief 分配一个消息帧
	 * @details 从全局消息池 (fg_anos_uSvcMsgPoolList_ptr) 中分配一个空闲的消息帧 (anos_msg_frame_t).
	 *          分配成功后,将消息帧状态设置为使用中 (e_msgStatus_using),并更新时间戳.
	 *
	 * @return anos_msg_frame_t*
	 *         - \b 非 NULL: 成功分配的消息帧指针
	 *         - \b ANOS_NULL: 分配失败,可能原因包括消息池为空或消息帧状态非空闲
	 *
	 * @note - 函数包含临界区保护,使用 _critical_sec_start 和 _critical_sec_end 确保线程安全.
	 *       - 仅分配状态为 e_msgStatus_free 的消息帧,其他状态将导致分配失败.
	 *       - 分配成功后,消息帧状态变更为 e_msgStatus_using,并记录当前全局计数器时间戳.
	 *       - 若分配失败,会通过 LOCAL_PRINTF 输出错误信息.
	 *
	 * @see anos_msg_free, fg_anos_uSvcMsgPoolList_ptr, anos_get_gcnt
	 */
	anos_msg_frame_t *anos_msg_alloc(void)
	{
		anos_msg_frame_t *r_msgFrame_ptr;
		anos_list_t *tmpNode_ptr;

		_critical_sec_start();
		tmpNode_ptr = anos_list_pop_head(fg_anos_uSvcMsgPoolList_ptr);
		if (tmpNode_ptr == ANOS_NULL)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: msg_allloc Run Out Error\n\r");
			return ANOS_NULL;
		}
		r_msgFrame_ptr = anos_msg_list_entry(tmpNode_ptr);
		if (r_msgFrame_ptr->m_msgCtrl.m_msgStatus != e_msgStatus_free)
		{
			// 仅有初始化后的消息才可以被alloc出来
			_critical_sec_end();
			LOCAL_PRINTF("ERR: msg_allloc Msg Status Error\n\r");
			return ANOS_NULL;
		}
		r_msgFrame_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_using;
		r_msgFrame_ptr->m_msgCtrl.m_msgTimeStamp = (anos_tick_t)anos_get_gcnt();
		r_msgFrame_ptr->m_msgCtrl.m_msgType = ANOS_MSG_TYPE_NORMAL;
		r_msgFrame_ptr->m_msgCtrl.m_msgErrCode = ANOS_MSG_ERR_CODE_OK;
		_critical_sec_end();

		return r_msgFrame_ptr;
	}

	/**
	 * @brief 释放一个消息帧
	 * @details 将使用中的消息帧(anos_msg_frame_t)归还到池子,
	 *          并重置其字段,状态设置为空闲.
	 *
	 * @param f_msg_ptr 待释放的消息帧指针
	 *                  - \b 非 NULL: 有效的消息帧指针
	 *                  - \b ANOS_NULL: 无效指针(返回错误)
	 *
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 释放成功
	 *         - \b ANOS_ERROR: 释放失败(指针无效或状态错误)
	 *
	 * @note - 默认有临界区保护(通过 _critical_sec_start/end 实现).
	 *       - 仅释放状态为非 ANOS_MSG_STATUS_FREE 的消息帧,防止重复释放.
	 *       - 释放后消息帧状态变为 ANOS_MSG_STATUS_FREE.
	 *
	 * @see anos_msg_alloc, fg_anos_uSvcMsgPoolList_ptr
	 */
	anos_err_t anos_msg_free(anos_msg_frame_t *f_msg_ptr)
	{
		if (f_msg_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_free Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msg_ptr->m_msgCtrl.m_msgStatus == e_msgStatus_free)
		{
			// 不允许重复释放
			LOCAL_PRINTF("ERR: msg_free Msg Status Error\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();

		// m_frameID = m_frameID; // 不变
		f_msg_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_free;
		f_msg_ptr->m_msgCtrl.m_msgType = ANOS_MSG_TYPE_NORMAL;
		f_msg_ptr->m_msgCtrl.m_msgErrCode = ANOS_MSG_ERR_CODE_OK;
		f_msg_ptr->m_msgCtrl.m_msgTimeStamp = 0;
		f_msg_ptr->m_destId = 0;
		f_msg_ptr->ms_msgGroup.m_groupMask0_4b = 0;
		f_msg_ptr->ms_msgGroup.m_groupMask1_12b = 0;
		f_msg_ptr->ms_msgGroup.m_groupMask2_16b = 0;
		f_msg_ptr->m_srcId = 0;
		f_msg_ptr->m_msgLen = 0;
		// 注释掉的数据域清零操作 (可选)
		// memset(f_msg_ptr->m_msgData, 0, ANOS_MSG_MAXLEN);

		// 将消息帧加入接收队列尾部
		anos_list_add_tail(fg_anos_uSvcMsgPoolList_ptr, &(f_msg_ptr->m_msgFrameNode));

		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 设置消息帧内容
	 * @details 为消息帧(anos_msg_frame_t)填充路由和数据字段,包括目的服务ID
	 *          组播消息组 源服务ID 消息长度和数据内容.
	 * @param f_msg_ptr     待设置的消息帧指针
	 *                      - \b 非 NULL: 有效消息帧指针
	 *                      - \b ANOS_NULL: 无效指针(返回错误)
	 * @param f_destId      目的服务ID,16 位
	 *                      - 特殊值: 0xFFFF 表示广播ID
	 * @param f_msgGroup0   组掩码0,16 位(仅低 4 位有效,取值 0~15)
	 * @param f_msgGroup1   组掩码1,16 位(仅低 12 位有效,取值 0~4095)
	 * @param f_msgGroup2   组掩码2,16 位(取值 0~65535)
	 *                      - 特殊值: f_msgGroup0=0xF, f_msgGroup1=0xFFF, f_msgGroup2=0xFFFF 表示广播消息组
	 * @param f_srcId       源服务ID,16 位
	 * @param f_msgLen      消息长度,16 位,指示 f_msgData_ptr 的字节数
	 * @param f_msgData_ptr 消息数据指针,指向待填充的数据
	 *                      - \b 非 NULL: 有效数据指针
	 *                      - \b ANOS_NULL: 无效指针(返回错误)
	 *
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 设置成功
	 *         - \b ANOS_ERROR: 设置失败(指针无效或长度超限)
	 *
	 * @note - 默认有临界区保护(通过 _critical_sec_start/end 实现).
	 *       - 消息长度 f_msgLen 不能超过 ANOS_MSG_MAXLEN.
	 *
	 * @see anos_msg_frame_t
	 */
	anos_err_t anos_msg_set(anos_msg_frame_t *f_msg_ptr,
							uint16_t f_destId,
							uint16_t f_msgGroup0,
							uint16_t f_msgGroup1,
							uint16_t f_msgGroup2,
							uint16_t f_srcId,
							uint16_t f_msgLen,
							uint8_t *f_msgData_ptr)
	{
		if (f_msg_ptr == ANOS_NULL || f_msgData_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: set_msg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msgLen > ANOS_MSG_MAXLEN)
		{
			LOCAL_PRINTF("ERR: set_msg Error Length\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();

		f_msg_ptr->m_destId = f_destId;
		f_msg_ptr->ms_msgGroup.m_groupMask0_4b = f_msgGroup0;
		f_msg_ptr->ms_msgGroup.m_groupMask1_12b = f_msgGroup1;
		f_msg_ptr->ms_msgGroup.m_groupMask2_16b = f_msgGroup2;
		f_msg_ptr->m_srcId = f_srcId;
		f_msg_ptr->m_msgLen = f_msgLen;
		memcpy(f_msg_ptr->m_msgData, f_msgData_ptr, f_msgLen);

		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 发送消息帧
	 * @details 将消息帧(anos_msg_frame_t)发送到消息处理任务的接收队列,
	 *          并通过信号量通知消息处理任务.
	 *
	 * @param f_msg_ptr 待发送的消息帧指针
	 *                  - \b 非 NULL: 有效消息帧指针
	 *                  - \b ANOS_NULL: 无效指针(返回错误)
	 *
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 发送成功
	 *         - \b ANOS_ERROR: 发送失败(指针无效 状态错误或信号量获取失败)
	 *
	 * @note - 默认有临界区保护(通过 _critical_sec_start/end 实现).
	 *       - 仅发送状态为 ANOS_MSG_STATUS_USING 的消息帧.
	 *       - 发送后消息帧状态变为 ANOS_MSG_STATUS_PENDING.
	 * 		 - 微服务消息发送函数会调用此函数
	 *
	 * @see anos_msg_recv_from_task, fg_anos_uSvcMsgTaskRecvList_ptr
	 */
	anos_err_t anos_msg_send_to_task(anos_msg_frame_t *f_msg_ptr)
	{
		if (f_msg_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: msg_send Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msg_ptr->m_msgCtrl.m_msgStatus != e_msgStatus_using)
		{
			// 仅有正在被用户使用的消息才可以使用此发送函数
			LOCAL_PRINTF("ERR: msg_send Status Error\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		if (_anos_msg_set_sem() == ANOS_SEMEOK)
		{
			f_msg_ptr->m_msgCtrl.m_msgStatus = e_msgStatus_pending;
			anos_list_add_tail(fg_anos_uSvcMsgTaskRecvList_ptr, &(f_msg_ptr->m_msgFrameNode));
		}
		else
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: msg_send No Sem!\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS 消息状态统计
	 */
	void anos_msg_stats_dump(void)
	{
		uint32_t msgPoolLeft = 0;
		if (fg_anos_uSvcMsgPoolList_ptr != ANOS_NULL)
		{
			_critical_sec_start();
			msgPoolLeft = anos_list_count(fg_anos_uSvcMsgPoolList_ptr);
			_critical_sec_end();
			LOCAL_PRINTF("DBG: ANOS Msg Pool Left = %d\n\r", msgPoolLeft);
		}

		anos_hash_node_t *itHashNode_ptr = ANOS_NULL;
		anos_usvcd_t *itSvc_ptr = ANOS_NULL;
		anos_hash_node_t *tmpHashNode_ptr = ANOS_NULL;
		anos_msg_frame_t *backupMsg_ptr = ANOS_NULL;

		anos_hash_table_foreach_safe(g_anos_usvc_ht_ptr, itHashNode_ptr, tmpHashNode_ptr)
		{
			itSvc_ptr = (anos_usvcd_t *)itHashNode_ptr->m_val_ptr;
			LOCAL_PRINTF("DBG: Svc[%d] Stats: \n\r", itSvc_ptr->m_uSvcId);
			LOCAL_PRINTF("DBG:        Send Num : %d \n\r", (uint32_t)itSvc_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgSendNum);
			LOCAL_PRINTF("DBG:        Recv Num : %d \n\r", (uint32_t)itSvc_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgRecvNum);
			LOCAL_PRINTF("DBG:        Err  Num : %d \n\r", (uint32_t)itSvc_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgErrNum);
		}
	}

#ifdef __cplusplus
}
#endif // Compatible C++
