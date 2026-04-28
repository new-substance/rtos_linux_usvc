//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-10 15:11:32
 * File Name: anosmutex_test.c
 * Module Name: 互斥锁测试
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-10
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosmutex_test.h"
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

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	anos_err_t ANOS_Mutex_Test(void)
	{
		anos_mutexd_t mutex;
		void *thread1 = (void *)0x1234;
		void *thread2 = (void *)0x5678;
		anos_err_t ret;

		LOCAL_PRINTF("=== Enhanced Mutex Test ===\n\r");

		/* 初始化测试 */
		ret = anos_mutex_init(&mutex, 3, ANOS_TRUE); // 超时3 ticks
		LOCAL_PRINTF("Init recursive mutex: %s\n\r", ret == ANOS_EOK ? "PASS" : "FAIL");

		/* 递归锁深度测试 */
		for (int i = 0; i < ANOS_MUTEX_MAX_RECURSIVE_DEPTH; i++)
		{
			ret = anos_mutex_lock(&mutex, thread1);
			LOCAL_PRINTF("Recursive lock depth %d: %s\n\r", i + 1,
						 ret == ANOS_EOK ? "PASS" : "FAIL");
		}

		// 超过最大深度应失败
		ret = anos_mutex_lock(&mutex, thread1);
		LOCAL_PRINTF("Exceed max recursive depth: %s\n\r",
					 ret == ANOS_ERROR ? "PASS" : "FAIL");

		// 释放所有递归锁
		for (int i = 0; i < ANOS_MUTEX_MAX_RECURSIVE_DEPTH; i++)
		{
			anos_mutex_unlock(&mutex, thread1);
		}

		/* 精确超时测试 */
		anos_mutex_lock(&mutex, thread1);		// 线程1持锁
		ret = anos_mutex_lock(&mutex, thread2); // 线程2尝试获取
		LOCAL_PRINTF("Timeout result: %s (Expected timeout after 3 ticks)\n\r",
					 ret == ANOS_ETIMEOUT ? "PASS" : "FAIL");
		anos_mutex_unlock(&mutex, thread1);

		/* 竞争条件测试-测试 10000000 次 */

		for (size_t i = 0; i < 10000000; i++)
		{
			_critical_sec_start();
			anos_mutex_lock(&mutex, thread1);
			_critical_sec_end();

			// 线程2在中断恢复后立即尝试获取
			ret = anos_mutex_trylock(&mutex, thread2);
			if (ret != ANOS_EBUSY)
			{
				LOCAL_PRINTF("Competition test: FAIL\n\r");
			}
			anos_mutex_unlock(&mutex, thread1);
		}
		LOCAL_PRINTF("Competition test: Finish\n\r");

		LOCAL_PRINTF("=== Test Complete ===\n\r");

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
