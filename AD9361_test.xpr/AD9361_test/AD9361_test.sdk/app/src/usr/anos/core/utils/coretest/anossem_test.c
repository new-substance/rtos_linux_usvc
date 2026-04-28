//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-28 17:47:00
 * File Name: anossem_test.c
 * Module Name: ANOS Semaphore Test
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-28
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
#include "anossem_test.h"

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

	/**
	 * @brief ANOS 信号量测试
	 * @return none
	 */
	void ANOS_Sem_Test(void)
	{
		anos_sem_t sem;
		anos_sem_err_t ret;

		LOCAL_PRINTF("Starting semaphore API test...\n\r");

		// 测试 1: 初始化 - 正常情况
		// 目的: 验证信号量能够以正初始值正确初始化
		// 预期: 返回 ANOS_SEMEOK,信号量计数设置为 1
		ret = anos_sem_init(&sem, 1);
		if (ret != ANOS_SEMEOK || sem.m_count != 1)
		{
			LOCAL_PRINTF("Test 1: anos_sem_init with count 1 - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 1: anos_sem_init with count 1 - Passed\n\r");

		// 测试 2: 初始化 - 无效参数(空指针)
		// 目的: 检查对空指针的错误处理
		// 预期: 返回 ANOS_SEMERROR,信号量状态未被修改
		ret = anos_sem_init(ANOS_NULL, 1);
		if (ret != ANOS_SEMERROR)
		{
			LOCAL_PRINTF("Test 2: anos_sem_init with null ptr - Failed (ret=%d)\n\r", ret);
			return;
		}
		LOCAL_PRINTF("Test 2: anos_sem_init with null ptr - Passed\n\r");

		// 测试 3: 初始化 - 负计数
		// 目的: 验证对负初始计数的错误处理
		// 预期: 返回 ANOS_SEMERROR,原有信号量计数保持不变
		ret = anos_sem_init(&sem, -1);
		if (ret != ANOS_SEMERROR || sem.m_count != 1)
		{
			LOCAL_PRINTF("Test 3: anos_sem_init with negative count - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 3: anos_sem_init with negative count - Passed\n\r");

		// 测试 4: 获取信号量 - 成功
		// 目的: 测试在信号量可用时能否正确获取
		// 预期: 返回 ANOS_SEMEOK,计数从 1 减到 0
		ret = anos_sem_get(&sem, 0);
		if (ret != ANOS_SEMEOK || sem.m_count != 0)
		{
			LOCAL_PRINTF("Test 4: anos_sem_get with available semaphore - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 4: anos_sem_get with available semaphore - Passed\n\r");

		// 测试 5: 获取信号量 - 超时(count = 0)
		// 目的: 检查当信号量不可用且超时为 0 时的行为
		// 预期: 返回 ANOS_SEMTOUT,计数保持为 0
		ret = anos_sem_get(&sem, 0);
		if (ret != ANOS_SEMTOUT || sem.m_count != 0)
		{
			LOCAL_PRINTF("Test 5: anos_sem_get with timeout 0 - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 5: anos_sem_get with timeout 0 - Passed\n\r");

		// 测试 6: 获取信号量 - 无效参数(空指针)
		// 目的: 验证对空指针的错误处理
		// 预期: 返回 ANOS_SEMERROR
		ret = anos_sem_get(ANOS_NULL, 0);
		if (ret != ANOS_SEMERROR)
		{
			LOCAL_PRINTF("Test 6: anos_sem_get with null ptr - Failed (ret=%d)\n\r", ret);
			return;
		}
		LOCAL_PRINTF("Test 6: anos_sem_get with null ptr - Passed\n\r");

		// 测试 7: 设置信号量 - 正常
		// 目的: 测试信号量计数能否正确增加
		// 预期: 返回 ANOS_SEMEOK,计数从 0 增加到 1
		ret = anos_sem_set(&sem);
		if (ret != ANOS_SEMEOK || sem.m_count != 1)
		{
			LOCAL_PRINTF("Test 7: anos_sem_set - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 7: anos_sem_set - Passed\n\r");

		// 测试 8: 设置信号量 - 无效参数(空指针)
		// 目的: 检查对空指针的错误处理
		// 预期: 返回 ANOS_SEMERROR
		ret = anos_sem_set(ANOS_NULL);
		if (ret != ANOS_SEMERROR)
		{
			LOCAL_PRINTF("Test 8: anos_sem_set with null ptr - Failed (ret=%d)\n\r", ret);
			return;
		}
		LOCAL_PRINTF("Test 8: anos_sem_set with null ptr - Passed\n\r");

		// 测试 9: 清除信号量 - 正常
		// 目的: 验证信号量计数能否被清零
		// 预期: 返回 ANOS_SEMEOK,计数从 1 变为 0
		ret = anos_sem_clear(&sem);
		if (ret != ANOS_SEMEOK || sem.m_count != 0)
		{
			LOCAL_PRINTF("Test 9: anos_sem_clear - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 9: anos_sem_clear - Passed\n\r");

		// 测试 10: 清除信号量 - 无效参数(空指针)
		// 目的: 检查对空指针的错误处理
		// 预期: 返回 ANOS_SEMERROR
		ret = anos_sem_clear(ANOS_NULL);
		if (ret != ANOS_SEMERROR)
		{
			LOCAL_PRINTF("Test 10: anos_sem_clear with null ptr - Failed (ret=%d)\n\r", ret);
			return;
		}
		LOCAL_PRINTF("Test 10: anos_sem_clear with null ptr - Passed\n\r");

		// 测试 11: 忙等待获取 - 设置后获取
		// 目的: 测试在信号量初始不可用但随后被设置时的忙等待行为
		// 预期: 设置后获取成功,返回 ANOS_SEMEOK,计数从 1 减到 0
		ret = anos_sem_init(&sem, 0);
		if (ret != ANOS_SEMEOK)
		{
			LOCAL_PRINTF("Test 11: anos_sem_init - Failed (ret=%d)\n\r", ret);
			return;
		}
		ret = anos_sem_set(&sem); // 增加计数
		if (ret != ANOS_SEMEOK)
		{
			LOCAL_PRINTF("Test 11: anos_sem_set - Failed (ret=%d)\n\r", ret);
			return;
		}
		ret = anos_sem_get(&sem, 10); // 使用非零超时
		if (ret != ANOS_SEMEOK || sem.m_count != 0)
		{
			LOCAL_PRINTF("Test 11: anos_sem_get with busy wait - Failed (ret=%d, count=%d)\n\r", ret, sem.m_count);
			return;
		}
		LOCAL_PRINTF("Test 11: anos_sem_get with busy wait - Passed\n\r");

		LOCAL_PRINTF("All semaphore API tests completed successfully!\n\r");
	}

#ifdef __cplusplus
}
#endif // Compatible C++