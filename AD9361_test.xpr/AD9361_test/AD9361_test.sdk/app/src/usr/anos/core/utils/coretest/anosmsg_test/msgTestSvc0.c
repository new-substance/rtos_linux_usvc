/*---------------------------*\
			Include
\*---------------------------*/
#include "msgTestSvc0.h"
#include "anoscore.h"
#include "anostask.h"
#include "anostw.h"
#include "anostwtim.h"
#include "anostime_ex.h"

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
							Svc Info
	\*-------------------------------------------------------*/

/**/ #define MSG_TEST_0_SVC_PRV_NAME "svc#msgTest0"
/**/ #define MSG_TEST_0_SVC_DEAMON_NAME "stask#msgTest0_d"
/**/ #define MSG_TEST_0_SVC_ID (0xfff0)
/**/ #define MSG_TEST_0_SVC_GID0 (0)
/**/ #define MSG_TEST_0_SVC_GID1 (0)
/**/ #define MSG_TEST_0_SVC_GID2 (0)
/**/ #define MSG_TEST_0_SVC_VERSION (0)

	anos_usvcd_t *g_svc_msgTest0_ptr;

	/*-------------------------------------------------------*\
							Svc Basic
	\*-------------------------------------------------------*/

	static anos_usvcd_t fg_svc;				   // 服务实例
	static anos_usvcd_t *fg_svc_ptr = &fg_svc; // 服务实例指针

	/*-----------------------------*\
			Daemon & Init/Deinit
	\*-----------------------------*/

	static void _svcd(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _svcd_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_err_t _svc_init(void *f_usrPara_ptr);
	static anos_err_t _svc_deinit(void *f_usrPara_ptr);

	/**
	 * @brief 守护任务函数体
	 * @param f_thisTaskmd_ptr 本任务管理描述符,指向当前任务的管理结构,用于任务状态管理和调度
	 * @param f_usrPara_ptr 本服务指针,传入用户定义的服务结构体指针,类型为 void*,需转换为 anos_usvcd_t*
	 * @return None 无返回值,函数通过返回语句提前退出或自然结束
	 * @note 用户可以修改此函数逻辑,但不建议直接更改核心状态处理流程,以免影响服务状态机或任务管理的稳定性
	 * @details 本函数作为服务守护任务的主体,负责根据服务状态执行相应操作:
	 *          - 在 starting 状态下,检查子任务状态并在全部运行后标记服务为 running；
	 *          - 在 shutting_down 状态下,检查子任务停止情况,清空任务和消息队列,自删除守护任务,并标记服务为 stopped；
	 *          - 在 running 状态下,处理接收到的消息；
	 *          - 其他状态视为错误并记录日志.
	 *          函数通过条件分支管理服务生命周期,确保状态转换和资源清理的正确性.
	 * @attention 若修改函数,需确保状态检查和资源释放逻辑完整,避免导致服务状态异常或内存泄漏.
	 */
	static void _svcd(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_err_t r;

		if (thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _svcd Invalid\n\r");
			return;
		}
		anos_usvc_task_status_t taskStatus = e_uSvcStatus_error;
		// 如果服务正在启动,则检查启动状态,完全启动后则将服务标记为 running
		if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_starting)
		{
			taskStatus = anos_usvc_get_all_task_status(thisSvc_ptr);
			if (taskStatus == e_uSvcTaskStatus_error)
			{
				LOCAL_PRINTF("ERR: _svcd[%s] <starting> get_all_task_status Error\n\r", thisSvc_ptr->m_uSvcName);
				return;
			}
			if (taskStatus == e_uSvcTaskStatus_allRunning || e_uSvcTaskStatus_none)
			{
				// 设置服务运行状态
				thisSvc_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_running;
			}
			return;
		}
		// 如果服务正在关闭,则检查关闭状态,完全关闭后则将服务标记为 stopped
		else if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_shutting_down)
		{
			taskStatus = anos_usvc_get_all_task_status(thisSvc_ptr);
			if (taskStatus == e_uSvcTaskStatus_error)
			{
				LOCAL_PRINTF("ERR: _svcd[%s] <shutting_down> get_all_task_status Error\n\r", thisSvc_ptr->m_uSvcName);
				return;
			}
			if (taskStatus == e_uSvcTaskStatus_allStopped || e_uSvcTaskStatus_none)
			{
				// 确认关闭后清空管理队列
				r = anos_usvc_clear_task_list(thisSvc_ptr);
				if (r != ANOS_EOK)
				{
					LOCAL_PRINTF("ERR: _svcd[%s] clear_task Error\n\r", thisSvc_ptr->m_uSvcName);
					return;
				}
				// 清除自身消息队列
				if (anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr))
				{
					r = anos_usvc_clear_msg_list(thisSvc_ptr);
					if (r != ANOS_EOK)
					{
						LOCAL_PRINTF("ERR: _svcd[%s] clear_msg_list Error\n\r", thisSvc_ptr->m_uSvcName);
						return;
					}
				}
				// 守护任务自删除
				r = ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
				if (r != ANOS_EOK)
				{
					LOCAL_PRINTF("ERR: _svcd[%s] Task_Del Error\n\r", thisSvc_ptr->m_uSvcName);
					return;
				}
				// 设置服务停止状态
				thisSvc_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_stopped;
			}
			// 未删除完成则等待下一次调度再次查看
			return;
		}
		else if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
		{
			if (anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr))
			{
				r = thisSvc_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr(thisSvc_ptr->m_uSvcMsgCtrld.m_msgProcPara_ptr);
				if (r != ANOS_EOK)
				{
					LOCAL_PRINTF("ERR: _svcd[%s] msg_received Error\n\r", thisSvc_ptr->m_uSvcName);
					return;
				}
				return;
			}
			// 除了处理消息可能也有其他需要运行此任务情况,因此这里不报错
			return;
		}
		else
		{
			LOCAL_PRINTF("ERR: _svcd Error Status\n\r");
			return;
		}
		return;
	}

	/**
	 * @brief 服务守护任务断言函数函数体
	 * @param f_thisTaskmd_ptr 本任务管理描述符,指向当前任务的管理结构,用于任务状态管理和调度
	 * @param f_usrPara_ptr 本服务指针,传入用户定义的服务结构体指针,类型为 void*,需转换为 anos_usvcd_t*
	 * @return anos_task_assert_t 返回任务断言状态,指示任务是否需要运行 等待或出错,具体枚举值包括:
	 *         - e_tAssert_run: 任务需要运行
	 *         - e_tAssert_wait: 任务等待
	 *         - e_tAssert_err: 任务出错
	 * @note 在服务状态为 starting 和 shutting_down 时会运行守护任务；
	 *       当接收到消息时也会触发运行；
	 *       在 error 状态时会调用私有错误回调函数；
	 *       用户可以修改此函数逻辑,但不建议直接更改核心状态处理流程,以免影响系统稳定性
	 */
	static anos_task_assert_t _svcd_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		if (thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _svcmd_ast Invalid\n\r");
			return e_tAssert_err;
		}

		if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_starting ||
			thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_shutting_down ||
			(anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr)))
		{
			return e_tAssert_run;
		}

		if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_error)
		{
			thisSvc_ptr->mu_uSvcPrv.m_debug.m_err_callback();
			return e_tAssert_wait;
		}
		return e_tAssert_wait;
	}

	/*-------------------------------------------------------*\
							Svc Usr Static
	\*-------------------------------------------------------*/

	static anos_taskmd_t *fg_prvTaskmd0_ptr = ANOS_NULL; // 私有任务0(主线程任务)
	static void _prvTask0(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _prvTask0_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	// static anos_tw_taskmd_t *fg_prvTwTaskmd0_ptr = ANOS_NULL; // 私有任务1(定时任务)
	// static void prvTwTask0(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

	static anos_err_t _svc_msg_proc(void *f_usrPara); // 消息处理函数

	static anos_twtim_t *fg_prvTimer0_ptr; // 私有计时器0指针
	static void _prvTimer0_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	//...

	/**
	 * @brief 服务初始化函数
	 * @param f_usrPara_ptr = thisSvc_ptr, 本服务指针
	 * @return anos_err_t
	 * @note 内部含守护任务初始化,是用户可更改其内容方便完成服务功能
	 * 		但是 //!守护任务必须被首先初始化
	 */
	static anos_err_t _svc_init(void *f_usrPara_ptr)
	{
		if (f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _svc_init Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;

		//* 守护任务初始化
		thisSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr = ANOS_USvc_Daemon_Task_Reg(thisSvc_ptr,
																					 MSG_TEST_0_SVC_DEAMON_NAME,
																					 e_tType_resident,
																					 e_tPriority_1,
																					 _svcd,
																					 thisSvc_ptr,
																					 _svcd_ast,
																					 thisSvc_ptr);
		ANOS_USvc_Daemon_Task_Add(thisSvc_ptr, thisSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr);

		//* 用户任务初始化
		// // usr eg: 主线程任务示例:{
		fg_prvTaskmd0_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
											   "sTask#_prvTask0",
											   e_tType_resident,
											   e_tPriority_1,
											   _prvTask0,
											   thisSvc_ptr,
											   _prvTask0_ast,
											   thisSvc_ptr,
											   ANOS_NULL,
											   ANOS_NULL,
											   ANOS_NULL,
											   ANOS_NULL);
		ANOS_USvc_Task_Add(thisSvc_ptr, fg_prvTaskmd0_ptr);
		// // } eg end: 主线程任务示例

		// // usr eg: 定时任务示例:{
		// fg_prvTwTaskmd0_ptr = ANOS_USvc_Tw_Task_Reg(thisSvc_ptr,
		// 											"sTwTask#_prvTwTask0",
		// 											prvTwTask0,
		// 											thisSvc_ptr,
		// 											10,
		// 											anos_time_tw_set_abs_ms(2000));
		// ANOS_USvc_Tw_Task_Add(thisSvc_ptr, fg_prvTwTaskmd0_ptr);
		// // } eg end: 定时任务示例

		//* 其他初始化
		//!(注意此区域初始化的计时器等实例在服务销毁时不会自动释放)

		// usr eg: 私有计时器:{
		fg_prvTimer0_ptr = anos_twtim_alloc();
		anos_twtim_reg(fg_prvTimer0_ptr,
					   anos_time_twtim_set_abs_ms(100),
					   e_twtimCountMode_down,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   _prvTimer0_callback,
					   thisSvc_ptr);
		anos_twtim_add(fg_prvTimer0_ptr);
		anos_twtim_it_enable(fg_prvTimer0_ptr);
		anos_twtim_autoreload_enable(fg_prvTimer0_ptr);
		anos_twtim_start(fg_prvTimer0_ptr);
		// } eg end: 私有计时器

		return ANOS_EOK;
	}

	/**
	 * @brief 上电测试 逆初始化
	 * @param f_usrPara_ptr 参数
	 * @return anos_err_t
	 * @note 未测试
	 */
	static anos_err_t _svc_deinit(void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;

		//* 其他逆初始化
		// usr eg: 私有计时器:{
		anos_twtim_del(fg_prvTimer0_ptr);
		// } eg end: 私有计时器
	}

	/**
	 * @brief 消息处理函数 (eg)
	 * @note 用户自定义
	 */
	static anos_err_t _svc_msg_proc(void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_msg_frame_t *recvFrame_ptr;
		if (anos_usvc_is_msg_received(thisSvc_ptr))
		{
			// 接收
			recvFrame_ptr = ANOS_USvc_Recv_Msg(thisSvc_ptr);
			if (recvFrame_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Svc[%d]: Got Message Error\n\r", thisSvc_ptr->m_uSvcId);
				return ANOS_ERROR;
			}

			// 处理
			if (recvFrame_ptr->m_msgCtrl.m_msgErrCode != ANOS_MSG_ERR_CODE_OK)
			{
				thisSvc_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgErrNum++;
				LOCAL_PRINTF("DBG: Svc[%d]: Got Error Message From Svc[%d][G:%d/%d/%d]\n\r",
							 thisSvc_ptr->m_uSvcId,
							 recvFrame_ptr->m_srcId,
							 recvFrame_ptr->ms_msgGroup.m_groupMask0_4b,
							 recvFrame_ptr->ms_msgGroup.m_groupMask1_12b,
							 recvFrame_ptr->ms_msgGroup.m_groupMask2_16b);
				LOCAL_PRINTF("DBG: Err Msg Is: %s\n\r", recvFrame_ptr->m_msgData);
			}
			else
			{
				// LOCAL_PRINTF("DBG: Svc[%d]: Got Message From Svc[%d][G:%d/%d/%d]\n\r",
				// 			 thisSvc_ptr->m_uSvcId,
				// 			 recvFrame_ptr->m_srcId,
				// 			 recvFrame_ptr->ms_msgGroup.m_groupMask0_4b,
				// 			 recvFrame_ptr->ms_msgGroup.m_groupMask1_12b,
				// 			 recvFrame_ptr->ms_msgGroup.m_groupMask2_16b);
				// LOCAL_PRINTF("DBG: Msg Is: %s\n\r", recvFrame_ptr->m_msgData);
			}

			// 释放
			ANOS_USvc_Free_Msg(recvFrame_ptr);
		}
		return ANOS_EOK;
	}
	/*-------------------------*\
			 Svc Usr App
	\*-------------------------*/

	/**
	 * @brief 私有任务0(主线程任务) 用来测试高速发送消息
	 */
	static void _prvTask0(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_err_t r;

		uint8_t msgBuf[] = "msgTestSvc 0 to 1 Force";
		anos_msg_frame_t *frameTo1_ptr;
		frameTo1_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		if (frameTo1_ptr != ANOS_NULL)
		{
			if (ANOS_USvc_Is_Svc_Active(0xfff1))
			{
				r = ANOS_USvc_Send_Msg(thisSvc_ptr, frameTo1_ptr, 0xfff1, sizeof(msgBuf), msgBuf);
				if (r != ANOS_EOK)
				{
					ANOS_USvc_Free_Msg(frameTo1_ptr);
				}
			}
			else
			{
				ANOS_USvc_Free_Msg(frameTo1_ptr);
			}
		}
		// else
		// {
		// 	// none
		// }

		//* 高速申请释放测试
		anos_msg_frame_t *frameTmp_ptr;
		frameTmp_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		ANOS_USvc_Free_Msg(frameTmp_ptr);

		return;
	}

	anos_bool_t isNeedToSendMsg = ANOS_FALSE;
	static anos_task_assert_t _prvTask0_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		isNeedToSendMsg = !isNeedToSendMsg;
		if (isNeedToSendMsg == ANOS_TRUE)
		{
			return e_tAssert_run;
		}
		return e_tAssert_wait;
	}

	/**
	 * @brief 私有计时器0中断回调函数
	 */
	static void _prvTimer0_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_err_t r;

		//* 向 svc#msgTest1 服务 发送消息测试
		uint8_t msgBuf[] = "msgTestSvc 0 to 1";
		anos_msg_frame_t *frameTo1_ptr;
		frameTo1_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		if (frameTo1_ptr != ANOS_NULL)
		{
			if (ANOS_USvc_Is_Svc_Active(0xfff1))
			{
				r = ANOS_USvc_Send_Msg(thisSvc_ptr, frameTo1_ptr, 0xfff1, sizeof(msgBuf), msgBuf);
				if (r != ANOS_EOK)
				{
					ANOS_USvc_Free_Msg(frameTo1_ptr);
				}
			}
			else
			{
				ANOS_USvc_Free_Msg(frameTo1_ptr);
			}
		}

		//* 向所有服务发送广播消息
		uint8_t msgBufBroadcast[] = "msgTestSvc 0 to B";
		anos_msg_frame_t *frameToB_ptr;
		frameToB_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		if (frameToB_ptr != ANOS_NULL)
		{
			r = ANOS_USvc_Send_Broadcast_Msg(thisSvc_ptr, frameToB_ptr, sizeof(msgBufBroadcast), msgBufBroadcast);
			if (r != ANOS_EOK)
			{
				ANOS_USvc_Free_Msg(frameToB_ptr);
			}
		}

		//* 向服务 msgTest2 msgTest3 发送组播消息
		uint8_t msgBufGroup[] = "msgTestSvc 0 to G";
		anos_msg_frame_t *frameToG_ptr;
		frameToG_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		if (frameToG_ptr != ANOS_NULL)
		{
			r = ANOS_USvc_Send_Multicast_Msg(thisSvc_ptr,
											 frameToG_ptr,
											 1,
											 2,
											 ANOS_MSG_GID2_MASK,
											 sizeof(msgBufGroup),
											 msgBufGroup);
			if (r != ANOS_EOK)
			{
				ANOS_USvc_Free_Msg(frameToG_ptr);
			}
		}

#if (MSG_TSET_SVC0_ERR_MSG_TEST_ENABLE == 1)
		//* 向不存在服务发送单播消息以验证NACK
		//! 报严重警告是正常的
		uint8_t msgBufErr[] = "msgTestSvc 0 to Err";
		anos_msg_frame_t *frameToE_ptr;
		frameToE_ptr = ANOS_USvc_Alloc_Msg(thisSvc_ptr);
		if (frameToE_ptr != ANOS_NULL)
		{
			r = ANOS_USvc_Send_Msg(thisSvc_ptr, frameToE_ptr, 0xfffe, sizeof(msgBufErr), msgBufErr);
			if (r != ANOS_EOK)
			{
				ANOS_USvc_Free_Msg(frameToE_ptr);
			}
		}
#endif

		return;
	}

	/*-------------------------------------------------------*\
						Svc	Usr Extern
	\*-------------------------------------------------------*/

	/**
	 * @brief 用户 服务逆初始化
	 * @return anos_err_t
	 */
	anos_err_t MSG_TEST_0_Svc_Usr_Init(void)
	{
		anos_err_t r = ANOS_EOK;

		//* 通用注册
		fg_svc_ptr = &fg_svc;
		g_svc_msgTest0_ptr = fg_svc_ptr;
		r |= ANOS_USvc_Reg(fg_svc_ptr,				// 指向微服务描述符结构体的指针, 用于存储注册信息.
						   MSG_TEST_0_SVC_PRV_NAME, // 微服务的名称, 固定长度数组, 最大长度为 ANOS_USVC_NAME_MAXLEN.
						   MSG_TEST_0_SVC_ID,		// 微服务的唯一 ID, 手动指定, 用作哈希键, 取值范围: 0-0xff00 (用户定义).
						   MSG_TEST_0_SVC_VERSION,	// 微服务的版本号.
						   e_uSvcType_none,			// 微服务的类型, 决定具体的操作和参数.
						   MSG_TEST_0_SVC_GID0,		// 微服务的组播组标识, 用于分组和消息传递.
						   MSG_TEST_0_SVC_GID1,		// 微服务的组播组标识, 用于分组和消息传递.
						   MSG_TEST_0_SVC_GID2,		// 微服务的组播组标识, 用于分组和消息传递.
						   _svc_init,				// 微服务的初始化函数指针, 在服务启动时调用.
						   fg_svc_ptr,				// 初始化函数的参数指针, 传递给初始化函数.
						   _svc_deinit,				// 微服务的逆初始化函数指针, 在服务关闭时调用.
						   fg_svc_ptr,				// 逆初始化函数的参数指针, 传递给逆初始化函数.
						   _svc_msg_proc,			// 消息处理函数指针
						   fg_svc_ptr);				// 消息处理函数参数指针
		//* 私有注册
		// r |= ANOS_USvc_Dbg_Reg(fg_svc_ptr, ANOS_NULL, ANOS_NULL, ANOS_NULL);

		//* 服务创建
		r |= ANOS_USvc_Creat(fg_svc_ptr);

		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: MSG_TEST_0_Svc_Init Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 用户 服务初始化
	 * @return anos_err_t
	 */
	anos_err_t MSG_TEST_0_Svc_Usr_Deinit(void)
	{
		anos_err_t r;
		r = ANOS_USvc_Destroy(fg_svc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: MSG_TEST_0_Svc_Deinit Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
