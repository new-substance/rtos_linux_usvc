/*---------------------------*\
			Include
\*---------------------------*/
#include "pot_twtask.h" //"this_twtask.h"
#include "pot_svc.h"	//"father_svc.h"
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

#define POT_TWTASK_TW_TASK_NAME "svcTwTask-pot_twtask"
#define POT_TWTASK_TW_TASK_EXEC_OFFSET_TICK 10
#define POT_TWTASK_TW_TASK_PERIOD_IN_MS 1000

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 本时间轮任务管理描述符
	 */
	static anos_tw_taskmd_t *fg_twTaskmd_ptr = ANOS_NULL;

	/**
	 * @brief 溢出测试内存指针
	 */
	static uint8_t *fg_test_mem_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void _twtask(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);
	static void _twtask_init(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);
	static void _twtask_deinit(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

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
	static void _twtask(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _twtask[%p] Invalid Error!\n\r", _twtask);
			return;
		}
		anos_usvcd_t *tmpSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;
		anos_err_t r;

		/* Usr Logic */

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
	static void _twtask_init(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _twtask_init[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
			return;
		}
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;
		anos_usvcd_t *thisSvc_ptr = f_usrPara_ptr;
		anos_err_t r;

		/* Usr Init */
		LOCAL_PRINTF("DBG: Svc[%s]Task [%s] : _twtask_init[%s:%d] !\n\r",
					 tmpTwTaskd_ptr->m_tName,
					 thisSvc_ptr->m_uSvcName,
					 __FILE__,
					 __LINE__);
		fg_test_mem_ptr = anos_calloc_itmask(1, 1024);
		LOCAL_PRINTF("DBG: _pot_once_init : fg_test_mem_ptr = [%08x]!\n\r", fg_test_mem_ptr);
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void _twtask_deinit(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _twtask_deinit[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
			return;
		}
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;
		anos_usvcd_t *thisSvc_ptr = f_usrPara_ptr;
		anos_err_t r;

		/* Usr Deinit */
		LOCAL_PRINTF("DBG: Svc[%s]Task [%s] : _twtask_deinit[%s:%d] !\n\r",
					 tmpTwTaskd_ptr->m_tName,
					 thisSvc_ptr->m_uSvcName,
					 __FILE__,
					 __LINE__);
		anos_free_itmask(fg_test_mem_ptr);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t POT_TWTASK_Tw_Task_Init(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		fg_twTaskmd_ptr = ANOS_USvc_Tw_Task_Reg(thisSvc_ptr,
												POT_TWTASK_TW_TASK_NAME,
												_twtask,
												thisSvc_ptr,
												POT_TWTASK_TW_TASK_EXEC_OFFSET_TICK,
												anos_time_tw_set_abs_ms(POT_TWTASK_TW_TASK_PERIOD_IN_MS),
												_twtask_init,
												thisSvc_ptr,
												_twtask_deinit,
												thisSvc_ptr);
		if (fg_twTaskmd_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		// 调用微服务版本时间轮任务添加
		r = ANOS_USvc_Tw_Task_Add(thisSvc_ptr, fg_twTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Add Task [%s] Error \n\r", POT_TWTASK_TW_TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Init */
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t POT_TWTASK_Tw_Task_Deinit(anos_usvcd_t *thisSvc_ptr)
	{
		// NONE 因为主线程任务和时间轮任务都交由微服务管理,
		// 因此如果服务任务没有多余用户空间可以不用逆初始化

		/* Other Usr Deinit */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++