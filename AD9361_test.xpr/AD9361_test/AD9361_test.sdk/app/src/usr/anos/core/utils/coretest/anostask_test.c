//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-24 12:01:40
 * File Name: anostask_test.c
 * Module Name: ANOS Task Test
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-24
 * ------------------
 * Description:
 * 主线程任务测试
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anostask.h"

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
					//*** Test ***
	\*-------------------------------------------------------*/
	// static fg_testTaskRPH_Lock = 0;
	// static fg_testTaskRPH_Cnt = 0;
	// static anos_taskmd_t *testTaskmd1_ptr;
	// static anos_taskmd_t *testTaskmd2_ptr;
	// static anos_taskmd_t *testTaskmd3_ptr;
	// static anos_taskmd_t *testTaskmd4_ptr;
	// static anos_taskmd_t *testTaskmd5_ptr;
	// static anos_taskmd_t *testTaskmd6_ptr;
	// static anos_taskmd_t *testTaskmd7_ptr;
	// static anos_taskmd_t *testTaskmd8_ptr;
	// static anos_taskmd_t *testTaskmd9_ptr;
	// static anos_taskmd_t *testTaskmd10_ptr;
	// static anos_taskmd_t *testTaskmd11_ptr;
	// static anos_taskmd_t *testTaskmd12_ptr;
	// static anos_taskmd_t *testTaskmd13_ptr;
	// static anos_taskmd_t *testTaskmd14_ptr;
	// static anos_taskmd_t *testTaskmd15_ptr;
	// static anos_taskmd_t *testTaskmd16_ptr;
	// static anos_taskmd_t *testTaskRPH_ptr;
	// static anos_taskmd_t *testTaskRPL_ptr;
	// static anos_taskmd_t *testTaskStar_ptr;

	static anos_taskmd_t *testTaskmd17_ptr;
	static anos_taskmd_t *testTaskmd18_ptr;
	static anos_taskmd_t *testTaskmd19_ptr;
	static anos_taskmd_t *testTaskmd20_ptr;

	anos_taskmd_t *ISRtestTaskmd1_ptr = ANOS_NULL;
	anos_taskmd_t *ISRtestTaskmd2_ptr = ANOS_NULL;

	static void anos_test1(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask1\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
		// ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
		// if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 2)
		// ANOS_Task_Suspend_ItMask(f_thisTaskmd_ptr);
		// ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
		// ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	}

	static void anos_test2(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask2\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
		// ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
		// if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 2)
		// 	ANOS_Task_Resume_ItMask(testTaskmd1_ptr);
		// 		ANOS_Task_Suspend_ItMask(testTaskmd3_ptr);
		// 	if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 5)
		// 		ANOS_Task_Del_ItMask(testTaskmd3_ptr);
		// ANOS_Task_Suspend(ISRtestTaskmd2_ptr);
		// ANOS_Task_Del(ISRtestTaskmd2_ptr);
	}

	// static void anos_test3(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask3\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	// ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test4(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask4\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test5(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask5\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test6(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask6\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test7(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask7\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test8(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask8\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test9(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask9\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test10(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask10\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test11(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask11\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test12(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask12\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test13(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask13\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test14(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask14\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test15(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask15\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_test16(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask16\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
	// }
	// static void anos_testTaskRPH(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask17\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	// 	fg_testTaskRPH_Cnt = f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt;
	// }
	// static void anos_testTaskRPL(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TestTask18\n\r");
	// 	if (fg_testTaskRPH_Cnt >= 3)
	// 	{
	// 		LOCAL_PRINTF("CWR: Resume TaskStar!\n\r");
	// 		ANOS_Task_Resume_ItMask(testTaskStar_ptr);
	// 		if (testTaskmd4_ptr->m_taskd_ptr->m_tInfo.m_tStatus == e_tStatus_suspend)
	// 		{
	// 			LOCAL_PRINTF("CWR: Resume Task4!\n\r");
	// 			ANOS_Task_Resume_ItMask(testTaskmd4_ptr);
	// 		}
	// 		ANOS_Task_Sample_Info_Dump_All();
	// 	}
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr);
	// }
	// static void anos_testTaskStar(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	// {
	// 	LOCAL_PRINTF(" *** In TaskStar\n\r");
	// 	ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr);
	// 	// ANOS_Task_Sample_Info_Dump_All();
	// }

	static void anos_test17(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask17\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
		if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->TestTask17,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Suspend_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->TestTask17,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Resume_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->TestTask17,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_test18(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask18\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
		if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->TestTask18,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Suspend_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->TestTask18,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Resume_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->TestTask18,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_test19(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask19\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
		if (f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->TestTask19,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Suspend_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->TestTask19,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
			ANOS_Task_Resume_ItMask(f_thisTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->TestTask19,cnt==%d\n\r", f_thisTaskmd_ptr->m_taskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_test20(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In TestTask20\n\r");
		ANOS_Task_Full_Info_Dump(f_thisTaskmd_ptr->m_taskd_ptr);
	}

	//* Assert Function

	static anos_task_assert_t anos_test1_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	static anos_task_assert_t anos_test2_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	// static anos_task_assert_t anos_test3_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test4_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test5_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test6_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test7_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test8_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test9_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test10_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test11_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test12_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test13_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test14_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test15_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_test16_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	// static anos_task_assert_t anos_testTaskRPH_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	if (fg_testTaskRPH_Lock == 0)
	// 	{
	// 		fg_testTaskRPH_Lock = 1;
	// 		return e_tAssert_run;
	// 	}
	// 	if (fg_testTaskRPH_Lock == 1)
	// 	{
	// 		fg_testTaskRPH_Lock = 0;
	// 		return e_tAssert_wait;
	// 	}
	// 	return e_tAssert_wait;
	// }

	// static anos_task_assert_t anos_testTaskRPL_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }
	// static anos_task_assert_t anos_testTaskStar_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	// {
	// 	return e_tAssert_run;
	// }

	static anos_task_assert_t anos_test17_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	static anos_task_assert_t anos_test18_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	static anos_task_assert_t anos_test19_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	static anos_task_assert_t anos_test20_assert(anos_taskmd_t *f_thisTaskmd_ptr, void *f_ptr)
	{
		return e_tAssert_run;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	anos_err_t ANOS_Task_Init_Test(void)
	{

		// testTaskmd1_ptr = ANOS_Task_Reg_ItMask("TestTask1",
		// 									   e_tType_resident,
		// 									   e_tPriority_0,
		// 									   anos_test1,
		// 									   ANOS_NULL,
		// 									   anos_test1_assert,
		// 									   ANOS_NULL);

		// testTaskmd2_ptr = ANOS_Task_Reg_ItMask("TestTask2",
		// 									   e_tType_resident,
		// 									   e_tPriority_0,
		// 									   anos_test2,
		// 									   ANOS_NULL,
		// 									   anos_test2_assert,
		// 									   ANOS_NULL);

		// testTaskmd3_ptr = ANOS_Task_Reg_ItMask("TestTask3",
		// 									   e_tType_resident,
		// 									   e_tPriority_0,
		// 									   anos_test3,
		// 									   ANOS_NULL,
		// 									   anos_test3_assert,
		// 									   ANOS_NULL);

		// testTaskmd4_ptr = ANOS_Task_Reg_ItMask("TestTask4",
		// 									   e_tType_resident,
		// 									   e_tPriority_0,
		// 									   anos_test4,
		// 									   ANOS_NULL,
		// 									   anos_test4_assert,
		// 									   ANOS_NULL);

		// testTaskmd5_ptr = ANOS_Task_Reg_ItMask("TestTask5",
		// 									   e_tType_resident,
		// 									   e_tPriority_1,
		// 									   anos_test5,
		// 									   ANOS_NULL,
		// 									   anos_test5_assert,
		// 									   ANOS_NULL);

		// testTaskmd6_ptr = ANOS_Task_Reg_ItMask("TestTask6",
		// 									   e_tType_resident,
		// 									   e_tPriority_1,
		// 									   anos_test6,
		// 									   ANOS_NULL,
		// 									   anos_test6_assert,
		// 									   ANOS_NULL);

		// testTaskmd7_ptr = ANOS_Task_Reg_ItMask("TestTask7",
		// 									   e_tType_resident,
		// 									   e_tPriority_1,
		// 									   anos_test7,
		// 									   ANOS_NULL,
		// 									   anos_test7_assert,
		// 									   ANOS_NULL);

		// testTaskmd8_ptr = ANOS_Task_Reg_ItMask("TestTask8",
		// 									   e_tType_resident,
		// 									   e_tPriority_1,
		// 									   anos_test8,
		// 									   ANOS_NULL,
		// 									   anos_test8_assert,
		// 									   ANOS_NULL);

		// testTaskmd9_ptr = ANOS_Task_Reg_ItMask("TestTask9",
		// 									   e_tType_resident,
		// 									   e_tPriority_2,
		// 									   anos_test9,
		// 									   ANOS_NULL,
		// 									   anos_test9_assert,
		// 									   ANOS_NULL);

		// testTaskmd10_ptr = ANOS_Task_Reg_ItMask("TestTask10",
		// 										e_tType_resident,
		// 										e_tPriority_2,
		// 										anos_test10,
		// 										ANOS_NULL,
		// 										anos_test10_assert,
		// 										ANOS_NULL);

		// testTaskmd11_ptr = ANOS_Task_Reg_ItMask("TestTask11",
		// 										e_tType_resident,
		// 										e_tPriority_2,
		// 										anos_test11,
		// 										ANOS_NULL,
		// 										anos_test11_assert,
		// 										ANOS_NULL);

		// testTaskmd12_ptr = ANOS_Task_Reg_ItMask("TestTask12",
		// 										e_tType_resident,
		// 										e_tPriority_2,
		// 										anos_test12,
		// 										ANOS_NULL,
		// 										anos_test12_assert,
		// 										ANOS_NULL);

		// testTaskmd13_ptr = ANOS_Task_Reg_ItMask("TestTask13",
		// 										e_tType_resident,
		// 										e_tPriority_3,
		// 										anos_test13,
		// 										ANOS_NULL,
		// 										anos_test13_assert,
		// 										ANOS_NULL);

		// testTaskmd14_ptr = ANOS_Task_Reg_ItMask("TestTask14",
		// 										e_tType_resident,
		// 										e_tPriority_3,
		// 										anos_test14,
		// 										ANOS_NULL,
		// 										anos_test14_assert,
		// 										ANOS_NULL);

		// testTaskmd15_ptr = ANOS_Task_Reg_ItMask("TestTask15",
		// 										e_tType_resident,
		// 										e_tPriority_3,
		// 										anos_test15,
		// 										ANOS_NULL,
		// 										anos_test15_assert,
		// 										ANOS_NULL);

		// testTaskmd16_ptr = ANOS_Task_Reg_ItMask("TestTask16",
		// 										e_tType_resident,
		// 										e_tPriority_3,
		// 										anos_test16,
		// 										ANOS_NULL,
		// 										anos_test16_assert,
		// 										ANOS_NULL);

		// testTaskRPH_ptr = ANOS_Task_Reg_ItMask("TestTask17",
		// 									   e_tType_resident,
		// 									   e_tPriority_0,
		// 									   anos_testTaskRPH,
		// 									   ANOS_NULL,
		// 									   anos_testTaskRPH_assert,
		// 									   ANOS_NULL);

		// testTaskRPL_ptr = ANOS_Task_Reg_ItMask("TestTask18",
		// 									   e_tType_resident,
		// 									   e_tPriority_3,
		// 									   anos_testTaskRPL,
		// 									   ANOS_NULL,
		// 									   anos_testTaskRPL_assert,
		// 									   ANOS_NULL);

		// testTaskStar_ptr = ANOS_Task_Reg_ItMask("TestTask*",
		// 										e_tType_autoSuspend,
		// 										e_tPriority_0,
		// 										anos_testTaskStar,
		// 										ANOS_NULL,
		// 										anos_testTaskStar_assert,
		// 										ANOS_NULL);

		ISRtestTaskmd1_ptr = ANOS_Task_Reg_ItMask("TestTask1",
												  e_tType_resident,
												  e_tPriority_0,
												  anos_test1,
												  ANOS_NULL,
												  anos_test1_assert,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);

		ISRtestTaskmd2_ptr = ANOS_Task_Reg_ItMask("TestTask2",
												  e_tType_resident,
												  e_tPriority_0,
												  anos_test2,
												  ANOS_NULL,
												  anos_test2_assert,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);

		// ANOS_Task_Add_ItMask(testTaskmd1_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd2_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd3_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd4_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd5_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd6_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd7_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd8_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd9_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd10_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd11_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd12_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd13_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd14_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd15_ptr);
		// ANOS_Task_Add_ItMask(testTaskmd16_ptr);
		// ANOS_Task_Add_ItMask(testTaskRPH_ptr);
		// ANOS_Task_Add_ItMask(testTaskRPL_ptr);
		// ANOS_Task_Add_ItMask(testTaskStar_ptr);

		ANOS_Task_Add_ItMask(ISRtestTaskmd1_ptr);
		ANOS_Task_Add_ItMask(ISRtestTaskmd2_ptr);

		// ANOS_Task_Sample_Info_Dump_All();
		// ANOS_Task_Test_Del_Suspend_Resume();
		return ANOS_EOK;
	}

	void ANOS_Task_Test_Del_Suspend_Resume(void)
	{
		testTaskmd17_ptr = ANOS_Task_Reg_ItMask("TestTask17",
												e_tType_resident,
												e_tPriority_0,
												anos_test17,
												ANOS_NULL,
												anos_test17_assert,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL);
		testTaskmd18_ptr = ANOS_Task_Reg_ItMask("TestTask18",
												e_tType_resident,
												e_tPriority_0,
												anos_test18,
												ANOS_NULL,
												anos_test18_assert,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL);
		testTaskmd19_ptr = ANOS_Task_Reg_ItMask("TestTask19",
												e_tType_resident,
												e_tPriority_0,
												anos_test19,
												ANOS_NULL,
												anos_test19_assert,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL);
		testTaskmd20_ptr = ANOS_Task_Reg_ItMask("TestTask20",
												e_tType_resident,
												e_tPriority_0,
												anos_test20,
												ANOS_NULL,
												anos_test20_assert,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL,
												ANOS_NULL);
		ANOS_Task_Add_ItMask(testTaskmd17_ptr);
		ANOS_Task_Add_ItMask(testTaskmd18_ptr);
		ANOS_Task_Add_ItMask(testTaskmd19_ptr);
		ANOS_Task_Add_ItMask(testTaskmd20_ptr);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
