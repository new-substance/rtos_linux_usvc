//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-14 20:36:54
 * File Name: anos_twtim_test.c
 * Module Name: ANOS 时间轮驱动计时器测试
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-14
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
#include "anos_twtim_test.h"
#include "string.h" // 用于 memset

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
#include "anostwtim.h"
#include <string.h> // 用于 memset

	// 测试用回调函数
	static void TestCallback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("TestCallback: Timer=%p, Para=%p\n\r",
					 f_thisTimer_ptr, f_usrPara_ptr);
	}

	// 初始化测试环境(不调用 ANOS_Twtim_Init)
	static void TestSetup(anos_twtim_t *testTimer)
	{
		memset(testTimer, 0, sizeof(anos_twtim_t)); // 清零测试对象
		LOCAL_PRINTF("TestSetup: Timer initialized at %p\n\r", testTimer);
	}

	// 清理测试环境
	static void TestTeardown(anos_twtim_t *testTimer)
	{
		anos_twtim_stop(testTimer);
		anos_twtim_del(testTimer);
		while (testTimer->m_usrCtype != e_twtim_ctype_float)
		{
			// 阻塞等待计时器删除完成
		}

		LOCAL_PRINTF("TestTeardown: Timer cleaned at %p\n\r", testTimer);
	}

	// 测试 anos_twtim_reg
	static void Test_anos_twtim_reg(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_reg...\n\r");

		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();

		// 正常情况:上计数模式
		anos_err_t ret = anos_twtim_reg(testTimer,
										100,
										e_twtimCountMode_up,
										e_twtim_ctype_float,
										ANOS_NULL,
										TestCallback,
										(void *)0xDEADBEEF);
		if (ret == ANOS_EOK && testTimer->m_thisTim_ptr == testTimer &&
			testTimer->m_loadVal == 100 && testTimer->m_curCntVal == 0)
		{
			LOCAL_PRINTF("anos_twtim_reg: Success, mode=up, loadVal=100\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_reg: Failed, mode=up, loadVal=100, ret=%d\n\r", ret);
		}

		// 正常情况:添加和删除(参考伪代码)
		anos_twtim_add(testTimer);
		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("anos_twtim_reg: Add Error0\n\r");
		}
		TestTeardown(testTimer);

		// 正常情况:下计数模式(参考伪代码)
		testTimer = anos_twtim_alloc();
		ret = anos_twtim_reg(testTimer,
							 200,
							 e_twtimCountMode_down,
							 e_twtim_ctype_float,
							 ANOS_NULL,
							 TestCallback,
							 ANOS_NULL);
		if (ret == ANOS_EOK &&
			testTimer->m_thisTim_ptr == testTimer &&
			testTimer->m_loadVal == 200 &&
			testTimer->m_curCntVal == 200)
		{
			LOCAL_PRINTF("anos_twtim_reg: Success, mode=down, loadVal=200\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_reg: Failed, mode=down, loadVal=200, ret=%d\n\r", ret);
		}
		anos_twtim_add(testTimer);
		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("anos_twtim_reg: Add Error1\n\r");
		}
		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_reg(ANOS_NULL,
							 100,
							 e_twtimCountMode_up,
							 e_twtim_ctype_float,
							 ANOS_NULL,
							 TestCallback,
							 ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_reg: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_reg: Failed, null timer, ret=%d\n\r", ret);
		}

		LOCAL_PRINTF("\n\r");
	}

	// 测试 anos_twtim_add 和 anos_twtim_del
	static void Test_anos_twtim_add_del(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_add and anos_twtim_del...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);

		// 正常情况:添加和删除(参考伪代码)
		anos_err_t ret = anos_twtim_add(testTimer);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("anos_twtim_add: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_add: Failed, ret=%d\n\r", ret);
		}

		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_add(ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_add: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_add: Failed, null timer, ret=%d\n\r", ret);
		}

		LOCAL_PRINTF("\n\r");
	}

	// 测试自动重载使能/禁用
	static void Test_anos_twtim_autoreload(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_autoreload...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);

		// 正常情况:启用自动重载(参考伪代码)
		anos_err_t ret = anos_twtim_autoreload_enable(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_autoReload_1b == 1)
		{
			LOCAL_PRINTF("anos_twtim_autoreload_enable: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_autoreload_enable: Failed, ret=%d\n\r", ret);
		}

		// 正常情况:禁用自动重载
		ret = anos_twtim_autoreload_disable(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_autoReload_1b == 0)
		{
			LOCAL_PRINTF("anos_twtim_autoreload_disable: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_autoreload_disable: Failed, ret=%d\n\r", ret);
		}
		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_autoreload_enable(ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_autoreload_enable: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_autoreload_enable: Failed, null timer, ret=%d\n\r", ret);
		}
		LOCAL_PRINTF("\n\r");
	}

	// 测试中断使能/禁用和中断标志
	static void Test_anos_twtim_it(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_it...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);

		// 正常情况:启用中断(参考伪代码)
		anos_err_t ret = anos_twtim_it_enable(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_itEnable_1b == 1)
		{
			LOCAL_PRINTF("anos_twtim_it_enable: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_it_enable: Failed, ret=%d\n\r", ret);
		}

		// 正常情况:设置和清除中断标志
		ret = anos_twtim_it_set(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_itPending_1b == 1)
		{
			LOCAL_PRINTF("anos_twtim_it_set: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_it_set: Failed, ret=%d\n\r", ret);
		}

		ret = anos_twtim_it_clear(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_itPending_1b == 0)
		{
			LOCAL_PRINTF("anos_twtim_it_clear: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_it_clear: Failed, ret=%d\n\r", ret);
		}

		// 正常情况:禁用中断
		ret = anos_twtim_it_disable(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_itEnable_1b == 0)
		{
			LOCAL_PRINTF("anos_twtim_it_disable: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_it_disable: Failed, ret=%d\n\r", ret);
		}
		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_it_enable(ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_it_enable: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_it_enable: Failed, null timer, ret=%d\n\r", ret);
		}
		LOCAL_PRINTF("\n\r");
	}

	// 测试计时器启动和停止
	static void Test_anos_twtim_start_stop(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_start and anos_twtim_stop...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);
		anos_twtim_add(testTimer);

		// 正常情况:启动计时器(参考伪代码)
		anos_err_t ret = anos_twtim_start(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_isRunning_1b == 1 &&
			testTimer->m_curCntVal == 0)
		{
			LOCAL_PRINTF("anos_twtim_start: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_start: Failed, ret=%d\n\r", ret);
		}

		// 正常情况:停止计时器
		ret = anos_twtim_stop(testTimer);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_isRunning_1b == 0)
		{
			LOCAL_PRINTF("anos_twtim_stop: Success\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_stop: Failed, ret=%d\n\r", ret);
		}

		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_start(ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_start: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_start: Failed, null timer, ret=%d\n\r", ret);
		}

		LOCAL_PRINTF("\n\r");
	}

	// 测试模式设置
	static void Test_anos_twtim_set_mode(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_set_mode...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);

		// 正常情况:切换到下计数模式
		anos_err_t ret = anos_twtim_set_mode(testTimer, e_twtimCountMode_down);
		if (ret == ANOS_EOK && testTimer->ms_flags.m_countMode_1b == e_twtimCountMode_down &&
			testTimer->m_curCntVal == 100)
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Success, mode=down\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Failed, mode=down, ret=%d\n\r", ret);
		}

		// 错误情况:运行时切换模式
		anos_twtim_start(testTimer);
		ret = anos_twtim_set_mode(testTimer, e_twtimCountMode_up);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Success, timer running\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Failed, timer running, ret=%d\n\r", ret);
		}
		anos_twtim_stop(testTimer);
		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_set_mode(ANOS_NULL, e_twtimCountMode_up);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_mode: Failed, null timer, ret=%d\n\r", ret);
		}
		LOCAL_PRINTF("\n\r");
	}

	// 测试加载值和当前值设置
	static void Test_anos_twtim_set_load_cur(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_set_load and anos_twtim_set_cur...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);

		// 正常情况:设置加载值
		anos_err_t ret = anos_twtim_set_load(testTimer, 200);
		if (ret == ANOS_EOK && testTimer->m_loadVal == 200)
		{
			LOCAL_PRINTF("anos_twtim_set_load: Success, loadVal=200\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_load: Failed, loadVal=200, ret=%d\n\r", ret);
		}

		// 正常情况:设置当前值
		ret = anos_twtim_set_cur(testTimer, 50);
		if (ret == ANOS_EOK && testTimer->m_curCntVal == 50)
		{
			LOCAL_PRINTF("anos_twtim_set_cur: Success, curVal=50\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_cur: Failed, curVal=50, ret=%d\n\r", ret);
		}

		// 边界情况:当前值大于加载值
		ret = anos_twtim_set_cur(testTimer, 300);
		if (ret == ANOS_EOK && testTimer->m_curCntVal == 50)
		{ // 应保持不变
			LOCAL_PRINTF("anos_twtim_set_cur: Success, curVal > loadVal, unchanged\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_cur: Failed, curVal > loadVal, ret=%d\n\r", ret);
		}

		// 边界情况:最大值
		ret = anos_twtim_set_load(testTimer, UINT32_MAX);
		if (ret == ANOS_EOK && testTimer->m_loadVal == UINT32_MAX)
		{
			LOCAL_PRINTF("anos_twtim_set_load: Success, loadVal=MAX\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_load: Failed, loadVal=MAX, ret=%d\n\r", ret);
		}
		TestTeardown(testTimer);

		// 错误情况:空指针
		ret = anos_twtim_set_load(ANOS_NULL, 100);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("anos_twtim_set_load: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_set_load: Failed, null timer, ret=%d\n\r", ret);
		}
		LOCAL_PRINTF("\n\r");
	}

	// 测试获取当前值
	static void Test_anos_twtim_get_cur(void)
	{
		LOCAL_PRINTF("Testing anos_twtim_get_cur...\n\r");
		anos_twtim_t *testTimer;
		testTimer = anos_twtim_alloc();
		// 初始化计时器
		anos_twtim_reg(testTimer,
					   100,
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   TestCallback,
					   ANOS_NULL);
		anos_twtim_set_cur(testTimer, 50);

		// 正常情况:获取当前值
		anos_tick_t curVal = anos_twtim_get_cur(testTimer);
		if (curVal == 50)
		{
			LOCAL_PRINTF("anos_twtim_get_cur: Success, curVal=50\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_get_cur: Failed, expected=50, got=%u\n\r", curVal);
		}
		TestTeardown(testTimer);

		// 错误情况:空指针
		curVal = anos_twtim_get_cur(ANOS_NULL);
		if (curVal == (anos_tick_t)-1)
		{
			LOCAL_PRINTF("anos_twtim_get_cur: Success, null timer\n\r");
		}
		else
		{
			LOCAL_PRINTF("anos_twtim_get_cur: Failed, null timer, got=%u\n\r", curVal);
		}
		LOCAL_PRINTF("\n\r");
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	// 主测试函数
	anos_err_t ANOS_Twtim_Test(void)
	{

		LOCAL_PRINTF("Starting anos_twtim tests...\n\r\n\r");

		// 运行所有测试
		Test_anos_twtim_reg();
		Test_anos_twtim_add_del();
		Test_anos_twtim_autoreload();
		Test_anos_twtim_it();
		Test_anos_twtim_start_stop();
		Test_anos_twtim_set_mode();
		Test_anos_twtim_set_load_cur();
		Test_anos_twtim_get_cur();

		LOCAL_PRINTF("All tests completed.\n\r");
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
