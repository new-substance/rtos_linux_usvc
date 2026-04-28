//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-25 11:40:36
 * File Name: anostminfo_test.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-25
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

#include "anostminfo_test.h"
#include "anosmp.h"
#include "anostask.h"
#include "anostw.h"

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
	 * @brief 测试任务管理信息模块的所有功能.
	 * @note 该函数测试初始化 分配 释放等功能,并验证边界条件.
	 */
	anos_err_t ANOS_Tminfo_Test(void)
	{
		anos_err_t r = 0; // 测试返回值,0 表示成功

		// 测试 ANOS_Tminfo_Init
		LOCAL_PRINTF("DBG: Testing ANOS_Tminfo_Init...\n\r");
		if (ANOS_Tminfo_Init() != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Tminfo_Init failed\n\r");
			return -1;
		}
		LOCAL_PRINTF("DBG: ANOS_Tminfo_Init succeeded\n\r");

		// 测试 anos_tminfo_alloc
		LOCAL_PRINTF("DBG: Testing anos_tminfo_alloc...\n\r");
		anos_tminfo_t *tminfo1 = anos_tminfo_alloc();
		if (tminfo1 == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_alloc failed\n\r");
			return -2;
		}
		LOCAL_PRINTF("DBG: anos_tminfo_alloc succeeded, ptr=%p\n\r", (void *)tminfo1);

		// 测试 anos_tminfo_alloc_itmask
		LOCAL_PRINTF("DBG: Testing anos_tminfo_alloc_itmask...\n\r");
		anos_tminfo_t *tminfo2 = anos_tminfo_alloc_itmask();
		if (tminfo2 == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_alloc_itmask failed\n\r");
			return -3;
		}
		LOCAL_PRINTF("DBG: anos_tminfo_alloc_itmask succeeded, ptr=%p\n\r", (void *)tminfo2);

		// 测试 anos_tminfo_copy
		anos_taskd_t tmpTaskd;
		anos_tw_taskd_t tmpTwTaskd;

		anos_tminfo_copy(tminfo1, &tmpTaskd, e_tminfoType_taskmd);
		anos_tminfo_copy(tminfo2, &tmpTwTaskd, e_tminfoType_twTaskmd);

		// 测试 anos_tminfo_free
		LOCAL_PRINTF("DBG: Testing anos_tminfo_free...\n\r");
		if (anos_tminfo_free(tminfo1) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_free failed\n\r");
			return -4;
		}
		LOCAL_PRINTF("DBG: anos_tminfo_free succeeded\n\r");

		// 测试 anos_tminfo_free_itmask
		LOCAL_PRINTF("DBG: Testing anos_tminfo_free_itmask...\n\r");
		if (anos_tminfo_free_itmask(tminfo2) != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_free_itmask failed\n\r");
			return -5;
		}
		LOCAL_PRINTF("DBG: anos_tminfo_free_itmask succeeded\n\r");

		// 测试释放空指针
		LOCAL_PRINTF("DBG: Testing free with NULL...\n\r");
		if (anos_tminfo_free(ANOS_NULL) != ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_free did not handle NULL correctly\n\r");
			return -6;
		}
		LOCAL_PRINTF("DBG: anos_tminfo_free handled NULL correctly\n\r");

		// 测试分配耗尽
		LOCAL_PRINTF("DBG: Testing allocation exhaustion...\n\r");
		anos_tminfo_t *tminfos[ANOS_TMINFO_MAXNUM];
		int i;
		for (i = 0; i < ANOS_TMINFO_MAXNUM; i++)
		{
			tminfos[i] = anos_tminfo_alloc();
			if (tminfos[i] == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Allocation exhausted at %d\n\r", i);
				break;
			}
		}
		anos_tminfo_t *tmpOverflow = anos_tminfo_alloc();
		if (tmpOverflow != ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Test Runout Error\n\r");
			return -7;
		}

		LOCAL_PRINTF("INF: All tests passed\n\r");
		return r;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
