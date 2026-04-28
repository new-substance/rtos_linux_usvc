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

#ifndef __ANOSMUTEX_H_PROTECT
#define __ANOSMUTEX_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

/**
 * @brief 可重入锁最大深度(默认4)
 * @note 超过报错
 */
#define ANOS_MUTEX_MAX_RECURSIVE_DEPTH (4U)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 互斥锁结构
	 * @param m_owner_ptr (void *) 当前持有者
	 * @param m_timeoutCnt 超时计数器
	 * @param m_lockCnt 超时计数器
	 * @param m_isRecursive 是否可重入
	 */
	typedef struct
	{
		void *m_owner_ptr;
		uint32_t m_timeoutCnt;
		uint32_t m_lockCnt;
		anos_bool_t m_isRecursive;
	} anos_mutexd_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	/* API接口 */

	extern anos_err_t anos_mutex_init(anos_mutexd_t *f_mutexd_ptr,
									  uint32_t f_timeoutCnt,
									  anos_bool_t f_isRecursive);
	extern anos_err_t anos_mutex_lock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr);
	extern anos_err_t anos_mutex_trylock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr);
	extern anos_err_t anos_mutex_unlock(anos_mutexd_t *f_mutexd_ptr, void *f_caller_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSMUTEX_H_PROTECT

/*-------------------------------------------------------*\
					Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/