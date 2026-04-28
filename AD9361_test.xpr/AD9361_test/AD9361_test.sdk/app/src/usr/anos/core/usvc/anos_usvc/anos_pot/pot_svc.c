//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-11 14:45:59
 * File Name: pot_svc.h
 * Module Name: ANOS Power On Test uSvc
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-11
 * ------------------
 * Description:
 * 上电测试服务
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/

#include "pot_svc.h"
#include "anoscore.h"
#include "anosusvc.h"
#include "anostask.h"
#include "anostw.h"
#include "anoslist.h"
#include "anostwtim.h"
#include "anostime_ex.h"

//* prv task ...
#include "pot_once.h"
#include "pot_dump.h"
#include "pot_timer.h"
#include "pot_twtask.h"

// test include
#include "xbsp_sgdma_test.h"
#include "anospkt_test.h"
#include "anostask_test.h"
#include "anoshash_test.h"
#include "anossmm_test.h"
#include "anosmutex_test.h"
#include "anossta_test.h"
#include "anostminfo_test.h"
#include "anossem_test.h"
#include "xbsp_emacps_test.h"
#include "anosmsg_test.h"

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

#define SWITCH_TIMER_TEST_SWITCH 1
#define SWITCH_TIMER_TEST_OTHER (!SWITCH_TIMER_TEST_SWITCH)

	/*-------------------------------------------------------*\
							Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 上电测试服务指针
	 */
	static anos_usvcd_t *fg_potSvc_ptr = ANOS_NULL;

	/**
	 * @brief 上电测试服务实例
	 */
	static anos_usvcd_t fg_potSvc;

	/**
	 * @brief 任务开关交换计时器
	 */
	static anos_twtim_t *fg_testTimerSwitch_ptr = ANOS_NULL;

	/**
	 * @brief 自删除测试计时器
	 */
	static anos_twtim_t *fg_testTimerSelfDel_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void switchTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	static void selfDelTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);

	/*-----------------------------*\
			Daemon & Init/Deinit
	\*-----------------------------*/

	static void _svcd(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _svcd_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void pot_svc_err_callback(void);
	static anos_err_t pot_svc_init(void *f_para_ptr);
	static anos_err_t pot_svc_deinit(void *f_para_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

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

	static void pot_svc_err_callback(void)
	{
		LOCAL_PRINTF("ERR: pot_svc_err_callback\n\r");
		return;
	}

	/**
	 * @brief 上电测试 初始化
	 * @param f_para_ptr 参数
	 * @return anos_err_t
	 * @note 内部含守护任务初始化
	 */
	static anos_err_t pot_svc_init(void *f_para_ptr)
	{
		if (f_para_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: pot_svc_init Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *potSvc_ptr = (anos_usvcd_t *)f_para_ptr;

		//* 初始化守护任务
		potSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr = ANOS_USvc_Daemon_Task_Reg(potSvc_ptr,
																					"svct#-pot_svcmd",
																					e_tType_resident,
																					e_tPriority_1,
																					_svcd,
																					potSvc_ptr,
																					_svcd_ast,
																					potSvc_ptr);
		// 守护任务添加
		ANOS_USvc_Daemon_Task_Add(potSvc_ptr, potSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr);

		//* 初始化测试任务 & 定时打印任务

		r = Pot_Once_Init(potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: pot_svc: Pot_Once_Init Init Error\n\r");
			return ANOS_ERROR;
		}

		r = Pot_Dump_Init(potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: pot_svc: Pot_Dump_Init Init Error\n\r");
			return ANOS_ERROR;
		}

		r = POT_TWTASK_Tw_Task_Init(potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: pot_svc: POT_TWTASK_Tw_Task Init Error\n\r");
			return ANOS_ERROR;
		}

		//* 其他初始化
		// 初始化测试计时器//!(注意服务销毁后计时器不会被销毁)

		r = Pot_Timer_Init(potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: pot_svc: Pot_Timer_Init Init Error\n\r");
			return ANOS_ERROR;
		}

		LOCAL_PRINTF("INF: pot_svc Starting...\n\r");

		return ANOS_EOK;
	}

	/**
	 * @brief 上电测试 逆初始化
	 * @param f_para_ptr 参数
	 * @return anos_err_t
	 * @note 未测试
	 */
	static anos_err_t pot_svc_deinit(void *f_para_ptr)
	{
		anos_usvcd_t *potSvc_ptr = (anos_usvcd_t *)f_para_ptr;
		anos_err_t r = ANOS_EOK;

		//* 其他逆初始化
		r = Pot_Timer_Deinit(potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: pot_svc: Pot_Timer_Deinit Deinit Error\n\r");
			return ANOS_ERROR;
		}
	}

	/**
	 * @brief switch 计时器回调函数
	 * @note 有一个服务启停和发包测试,此timer仅用于内和调试时使用
	 */
	static void switchTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisPotSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_err_t r = ANOS_EOK;

		LOCAL_PRINTF("DBG: test switchTimer_callback!\n\r"); // 仅可调试时观察开启

#if (SWITCH_TIMER_TEST_SWITCH == 1)
		// * 服务启停测试
		switch (thisPotSvc_ptr->m_uSvcInfo.m_uSvcStatus)
		{
		case e_uSvcStatus_stopped:
		{
			LOCAL_PRINTF("DBG: switchTimer Start potsvc!\n\r");
			ANOS_USvc_Creat(thisPotSvc_ptr);

			// ANOS_USvc_Creat(thisPotSvc_ptr); //! 测试连续操作,报错是正常的
			// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

			break;
		}
		case e_uSvcStatus_starting:
		{
			LOCAL_PRINTF("DBG: switchTimer potsvc Starting!\n\r");
			break;
		}
		case e_uSvcStatus_running:
		{
			LOCAL_PRINTF("DBG: switchTimer Close potsvc!\n\r");
			ANOS_USvc_Destroy(thisPotSvc_ptr);

			// ANOS_USvc_Destroy(thisPotSvc_ptr); //! 测试连续操作,报错是正常的
			// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

			break;
		}
		case e_uSvcStatus_error:
		{
			LOCAL_PRINTF("ERR: switchTimer potsvc error!\n\r");
			break;
		}
		case e_uSvcStatus_shutting_down:
		{
			LOCAL_PRINTF("DBG: switchTimer potsvc Shutting Down!\n\r");
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: switchTimer potsvc default error!\n\r");
			break;
		}
		}
#endif

#if (SWITCH_TIMER_TEST_OTHER == 1)

#endif
		// 检测到自删除计时器关闭后立刻开启
		if (fg_testTimerSelfDel_ptr->ms_flags.m_isRunning_1b == 0)
		{
			fg_testTimerSelfDel_ptr = anos_twtim_alloc();
			r |= anos_twtim_reg(fg_testTimerSelfDel_ptr,
								anos_time_twtim_set_abs_ms(100),
								e_twtimCountMode_down,
								e_twtim_ctype_float,
								ANOS_NULL,
								selfDelTimer_callback,
								fg_potSvc_ptr);
			r |= anos_twtim_add(fg_testTimerSelfDel_ptr);
			r |= anos_twtim_it_enable(fg_testTimerSelfDel_ptr);
			r |= anos_twtim_autoreload_enable(fg_testTimerSelfDel_ptr);
			r |= anos_twtim_start(fg_testTimerSelfDel_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: switchTimer_callback: fg_testTimerSelfDel_ptr Error\n\r");
				return ANOS_ERROR;
			}
		}

		_critical_sec_start();
		//* 测试服务信息查看
		// ANOS_USvc_Dump(fg_potSvc_ptr);
		// ANOS_USvc_Dump(g_svc_msgTest0_ptr);
		// ANOS_USvc_Dump(g_svc_msgTest1_ptr);
		//* 全局资源查看
		// t_todo: 缺少一种对全局静态内存资源的检查和调试输出函数,需要尽可能覆盖所有静态内存队列链表等资源
		_critical_sec_end();
	}

	/**
	 * @brief 自删除软件计时器测试
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static selfDelCnt = 0;
	static void selfDelTimer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTimer_ptr == ANOS_NULL || f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: selfDelTimer_callback Invalid!\n\r");
			return;
		}

		anos_usvcd_t *tmpSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;

		if (selfDelCnt < 10)
		{
			selfDelCnt++;
		}
		else
		{

			LOCAL_PRINTF("DBG: selfDelTimer Svc Name [%s]!\n\r", tmpSvc_ptr->m_uSvcName);
			LOCAL_PRINTF("DBG: selfDelTimer Del!\n\r");
			anos_twtim_del(f_thisTimer_ptr);
		}

		return;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 上电测试服务
	 * @return anos_err_t
	 * @note 可以参考本服务为例程
	 */
	anos_err_t Pot_Svc_Init(void)
	{
		anos_err_t r = ANOS_EOK;

		//* 通用注册
		fg_potSvc_ptr = &fg_potSvc;
		r |= ANOS_USvc_Reg(fg_potSvc_ptr,	 // 指向微服务描述符结构体的指针, 用于存储注册信息.
						   "svc#-anos_pot",	 // 微服务的名称, 固定长度数组, 最大长度为 ANOS_USVC_NAME_MAXLEN.
						   ANOS_USVC_POT_ID, // 微服务的唯一 ID, 手动指定, 用作哈希键, 取值范围: 0-0xff00 (用户定义).
						   0,				 // 微服务的版本号.
						   e_uSvcType_dbg,	 // 微服务的类型, 决定具体的操作和参数.
						   0,				 // 微服务的组播组标识, 用于分组和消息传递.
						   0,				 // 微服务的组播组标识, 用于分组和消息传递.
						   0,				 // 微服务的组播组标识, 用于分组和消息传递.
						   pot_svc_init,	 // 微服务的初始化函数指针, 在服务启动时调用.
						   fg_potSvc_ptr,	 // 初始化函数的参数指针, 传递给初始化函数.
						   pot_svc_deinit,	 // 微服务的逆初始化函数指针, 在服务关闭时调用.
						   fg_potSvc_ptr,	 // 逆初始化函数的参数指针, 传递给逆初始化函数.
						   ANOS_NULL,		 // 消息处理函数指针
						   ANOS_NULL);		 // 消息处理函数参数指针
		//* 私有注册
		r |= ANOS_USvc_Dbg_Reg(fg_potSvc_ptr, pot_svc_err_callback, ANOS_NULL, ANOS_NULL);

		//* 服务创建
		r |= ANOS_USvc_Creat(fg_potSvc_ptr);

		//* 查看服务信息
		_critical_sec_start();
		ANOS_USvc_Dump(fg_potSvc_ptr);
		_critical_sec_end();

		//* 开关和发包测试计时器(用来测试临界区和开关特性)此处计时器
		//* 是非标的仅供测试,当服务被销毁时以下资源不受影响继续工作
		fg_testTimerSwitch_ptr = anos_twtim_alloc();
		r |= anos_twtim_reg(fg_testTimerSwitch_ptr,
							anos_time_twtim_set_abs_ms(10000),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							switchTimer_callback,
							fg_potSvc_ptr);
		r |= anos_twtim_add(fg_testTimerSwitch_ptr);
		r |= anos_twtim_it_enable(fg_testTimerSwitch_ptr);
		r |= anos_twtim_autoreload_enable(fg_testTimerSwitch_ptr);
		r |= anos_twtim_start(fg_testTimerSwitch_ptr);

		fg_testTimerSelfDel_ptr = anos_twtim_alloc();
		r |= anos_twtim_reg(fg_testTimerSelfDel_ptr,
							anos_time_twtim_set_abs_ms(100),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							selfDelTimer_callback,
							fg_potSvc_ptr);
		r |= anos_twtim_add(fg_testTimerSelfDel_ptr);
		r |= anos_twtim_it_enable(fg_testTimerSelfDel_ptr);
		r |= anos_twtim_autoreload_enable(fg_testTimerSelfDel_ptr);
		r |= anos_twtim_start(fg_testTimerSelfDel_ptr);

		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Pot_Svc_Init Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 上电测试服务(逆初始化)
	 * @return anos_err_t
	 * @note 可以参考本服务为例程
	 */
	anos_err_t Pot_Svc_Deinit(void)
	{
		anos_err_t r;
		r = ANOS_USvc_Destroy(fg_potSvc_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Pot_Svc_Deinit Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 返回 本 usvcd 指针
	 * @note 无 NULL 校验
	 */
	anos_usvcd_t *Pot_Svc_Get_Usvcd(void)
	{
		return fg_potSvc_ptr;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
