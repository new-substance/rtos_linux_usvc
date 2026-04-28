//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-10 11:25:49
 * File Name: anosmutex.h
 * Module Name: ANOS 互斥锁
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-10
 * ------------------
 * Description:
 * 支持重入,支持临界区保护(废话)
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#include "anosmutex.h"
#include "anoscore.h"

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
	 * @brief 系统互斥锁的临界区保护变量
	 */
	volatile uint32_t _fg_irq_status_for_anos_mutex_prv_ = 0;

	static void _anosmutex_delay(uint32_t f_delayms);

	/*-------------------------------------------------------*\
						Static fun declaration
	\*-------------------------------------------------------*/

	/**
	 * @brief 互斥锁延时函数
	 * @param f_delayms 阻塞时间(不准确)
	 * @return None
	 * @note 不准确
	 */
	static void _anosmutex_delay(uint32_t f_delayms)
	{
		uint64_t tmpVal = (XPAR_CPU_CORTEXA9_0_CPU_CLK_FREQ_HZ) / 8000ULL;
		tmpVal = tmpVal * (uint64_t)f_delayms;
		if (tmpVal > UINT32_MAX)
		{
			LOCAL_PRINTF("ERR: mv88e1512_delay Overflow!\n\r");
			return;
		}

		while (tmpVal > 0)
		{
			tmpVal--;
		}
		return;
	}

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化互斥锁
	 * @param f_mutexd_ptr 互斥锁指针
	 * @param f_timeoutCnt 互斥锁超时值
	 * @param f_isRecursive 是否支持可重入
	 * @return anos_err_t
	 * @retval ANOS_EOK   初始化成功
	 * @retval ANOS_EINVAL 参数无效
	 */
	anos_err_t anos_mutex_init(anos_mutexd_t *f_mutexd_ptr,
							   uint32_t f_timeoutCnt,
							   anos_bool_t f_isRecursive)
	{
		if (f_mutexd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Mutex Init INVAL\n\r");
			return ANOS_EINVAL;
		}

		f_mutexd_ptr->m_lockCnt = 0;
		f_mutexd_ptr->m_owner_ptr = ANOS_NULL;
		f_mutexd_ptr->m_timeoutCnt = f_timeoutCnt;
		f_mutexd_ptr->m_isRecursive = f_isRecursive;
		return ANOS_EOK;
	}

	/**
	 * @brief 获取互斥锁(阻塞式)
	 * @param f_mutexd_ptr 互斥锁指针
	 * @param timeout 超时时间
	 * @return anos_err_t
	 * @retval ANOS_EOK   获取成功
	 * @retval ANOS_EINVAL 参数无效
	 * @retval ANOS_ERROR 非重入锁重入自身
	 * @retval ANOS_ETIMEOUT 超时
	 */
	anos_err_t anos_mutex_lock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr)
	{
		uint32_t waitTimeTmp = f_mutexd_ptr->m_timeoutCnt;
		uint32_t cpsrTmp = 0;
		if (f_mutexd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Mutex Lock INVAL\n\r");
			return ANOS_EINVAL;
		}

		cpsrTmp = _anos_core_intr_save(); // 屏蔽中断
		if (f_mutexd_ptr->m_lockCnt == 0)
		{
			f_mutexd_ptr->m_owner_ptr = f_caller_ptr;
			f_mutexd_ptr->m_lockCnt = ANOS_TRUE;
			_anos_core_intr_restore(cpsrTmp);
			return ANOS_EOK;
		}

		if (f_mutexd_ptr->m_isRecursive == ANOS_TRUE)
		{
			if (f_mutexd_ptr->m_owner_ptr == f_caller_ptr)
			{
				if (f_mutexd_ptr->m_lockCnt < ANOS_MUTEX_MAX_RECURSIVE_DEPTH)
				{
					f_mutexd_ptr->m_lockCnt++;
					_anos_core_intr_restore(cpsrTmp);
					return ANOS_EOK;
				}
				else
				{
					LOCAL_PRINTF("ERR: Mutex Lock Max RECURSIVE_DEPTH Error!\n\r");
					_anos_core_intr_restore(cpsrTmp);
					return ANOS_ERROR;
				}
			}
		}

		if (f_mutexd_ptr->m_owner_ptr == f_caller_ptr)
		{
			LOCAL_PRINTF("ERR: Mutex Lock Error\n\r");
			_anos_core_intr_restore(cpsrTmp);
			return ANOS_ERROR;
		}

		// 阻塞获取锁
		while (waitTimeTmp > 0)
		{
			_anos_core_intr_restore(cpsrTmp);
			_anosmutex_delay(1);
			cpsrTmp = _anos_core_intr_save();

			if (f_mutexd_ptr->m_lockCnt == 0)
			{
				f_mutexd_ptr->m_owner_ptr = f_caller_ptr;
				f_mutexd_ptr->m_lockCnt = ANOS_TRUE;
				_anos_core_intr_restore(cpsrTmp);
				return ANOS_EOK;
			}
			
			waitTimeTmp--;
		}

		// 超时
		_anos_core_intr_restore(cpsrTmp); // 恢复中断
		return ANOS_ETIMEOUT;
	}

	/**
	 * @brief 尝试获取互斥锁(非阻塞)
	 * @param f_mutexd_ptr 互斥锁指针
	 * @param f_caller_ptr 调用者
	 * @return anos_err_t
	 * @retval ANOS_EOK   获取成功
	 * @retval ANOS_EINVAL 参数无效
	 * @retval ANOS_EBUSY 锁已被占用
	 */
	extern anos_err_t anos_mutex_trylock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr)
	{
		if (f_mutexd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Mutex Try Lock INVAL\n\r");
			return ANOS_EINVAL;
		}
		_critical_sec_start();
		if (f_mutexd_ptr->m_lockCnt == 0)
		{
			f_mutexd_ptr->m_owner_ptr = f_caller_ptr;
			f_mutexd_ptr->m_lockCnt = ANOS_TRUE;
			_critical_sec_end();
			return ANOS_EOK;
		}

		if (f_mutexd_ptr->m_owner_ptr == f_caller_ptr &&
			f_mutexd_ptr->m_isRecursive == ANOS_TRUE)
		{
			f_mutexd_ptr->m_lockCnt++;
			_critical_sec_end();
			return ANOS_EOK;
		}
		_critical_sec_end();
		return ANOS_EBUSY;
	}
	/**
	 * @brief 释放互斥锁
	 * @param f_mutexd_ptr 互斥锁指针
	 * @param f_caller_ptr 调用者
	 * @return anos_err_t
	 * @retval ANOS_EOK     释放成功
	 * @retval ANOS_EINVAL  参数无效
	 */
	anos_err_t anos_mutex_unlock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr)
	{
		if (f_mutexd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Mutex Unlock INVAL\n\r");
			return ANOS_EINVAL;
		}

		_critical_sec_start();
		if (f_mutexd_ptr->m_owner_ptr != f_caller_ptr)
		{
			LOCAL_PRINTF("ERR: Mutex Unlock Unknow\n\r");
			_critical_sec_end();
			return ANOS_EINVAL;
		}

		// 等于0则不管,兼容可重入与不可重入情况
		if (--f_mutexd_ptr->m_lockCnt == 0)
		{
			f_mutexd_ptr->m_owner_ptr = ANOS_NULL;
		}
		_critical_sec_end();
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
