//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-06 19:48:02
 * File Name: pot_once.c
 * Module Name:
 *
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-06
 * ------------------
 * Description:
 * 上电测试单次执行主线程任务
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "pot_once.h"
#include "pot_svc.h"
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
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 上电测试任务(主线程任务)
	 */
	static anos_taskmd_t *fg_potTestTaskmd_ptr = ANOS_NULL;

	/**
	 * @brief 溢出测试内存指针
	 */
	static uint8_t *fg_test_mem_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void pot_once(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t pot_once_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);

	static void _pot_once_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void _pot_once_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 上电一次测试任务
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针
	 * @param f_usrPara_ptr 用户参数,预期为微服务描述符指针
	 * @return 无
	 * @note 仅运行一次后自动删除
	 */
	static void pot_once(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisPotSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		if (f_thisTaskmd_ptr == ANOS_NULL || thisPotSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: pot_once Invalid\n\r");
			return;
		}

		// ANOS_Tw_Task_Init_Test();

		// ANOS_Task_Init_Test();

		// ANSO_Hash_Test(); //! 报错Err是正常现象
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

		// ANOS_Twtim_Test(); //! 报错Err是正常现象
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

		// ANOS_STAD_Test(); //! 报错Err是正常现象
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

		// ANOS_Tminfo_Test(); //! 报错Err是正常现象
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

		// ANOS_Sem_Test(); //! 报错Err是正常现象
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");

		// ANOS_MAC_Test();

		LOCAL_PRINTF("DBG: pot_once running!\n\r");
		return;
	}

	/**
	 * @brief 上电一次测试任务断言函数
	 * @param f_thisTaskmd_ptr 任务模块指针
	 * @param f_para_ptr 参数指针,预期为微服务描述符指针
	 *        有效参数:
	 *        - \b anos_usvcd_t 微服务描述符
	 * @return anos_task_assert_t 任务断言状态
	 */
	static anos_task_assert_t pot_once_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
	{
		anos_usvcd_t *thisPotSvc_ptr = (anos_usvcd_t *)f_para_ptr;
		if (thisPotSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: pot_once_ast Invalid\n\r");
			return e_tAssert_err;
		}

		// 只运行一次
		if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 0)
		{
			return e_tAssert_run;
		}

		// 不运行
		return e_tAssert_wait;
	}

	/**
	 * @brief pot_once 初始化函数
	 */
	static void _pot_once_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTaskmd_ptr == ANOS_NULL || f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _pot_once_init Invalid Error!\n\r");
		}
		anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

		_critical_sec_start();
		LOCAL_PRINTF("DBG: _pot_once_init!\n\r");
		LOCAL_PRINTF("DBG: taskname: %s!\n\r", tmpTaskd_ptr->m_tName);
		HASCH_Init_Test(); //! 测试时如果想要 HASCH 能够允许发送 则要调用此函数
		_critical_sec_end();

		fg_test_mem_ptr = anos_calloc_itmask(1, 1024);
		LOCAL_PRINTF("DBG: _pot_once_init : fg_test_mem_ptr = [%08x]!\n\r", fg_test_mem_ptr);
	}

	/**
	 * @brief pot_once 逆初始化函数
	 */
	static void _pot_once_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTaskmd_ptr == ANOS_NULL || f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _pot_once_deinit Invalid Error!\n\r");
		}
		anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

		_critical_sec_start();
		LOCAL_PRINTF("DBG: _pot_once_deinit!\n\r");
		LOCAL_PRINTF("DBG: taskname: %s!\n\r", tmpTaskd_ptr->m_tName);
		_critical_sec_end();

		anos_free_itmask(fg_test_mem_ptr);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化上电一次测试任务
	 * @param thisSvc_ptr 微服务描述符指针
	 *        有效参数:
	 *        - \b anos_usvcd_t 微服务描述符
	 * @return anos_err_t 初始化结果
	 */
	anos_err_t Pot_Once_Init(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_potTestTaskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
												  "svct#-pot_once",
												  e_tType_autoDelete,
												  e_tPriority_1,
												  pot_once,
												  thisSvc_ptr,
												  pot_once_ast,
												  thisSvc_ptr,
												  _pot_once_init,
												  thisSvc_ptr,
												  _pot_once_deinit,
												  thisSvc_ptr);
		if (fg_potTestTaskmd_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_potTestTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		//! 连续添加测试,报错为正常,但应当不影响系统运行
		// _critical_sec_start();
		// r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_potTestTaskmd_ptr);
		// LOCAL_PRINTF("CWR: Lask ERR Is For DBG!\n\r");
		// _critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 逆初始化上电一次测试任务
	 * @param thisSvc_ptr 微服务描述符指针
	 *        有效参数:
	 *        - \b anos_usvcd_t 微服务描述符
	 * @return anos_err_t 逆初始化结果
	 * @note 无需额外逆初始化,主线程任务由微服务管理
	 */
	anos_err_t Pot_Once_Deinit(anos_usvcd_t *thisSvc_ptr)
	{
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++