/*---------------------------*\
			Include
\*---------------------------*/
#include <anostw.h>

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

	static anos_tw_taskmd_t *testTaskmd1_ptr;
	static anos_tw_taskmd_t *testTaskmd2_ptr;
	static anos_tw_taskmd_t *testTaskmd3_ptr;
	static anos_tw_taskmd_t *testTaskmd4_ptr;
	static anos_tw_taskmd_t *testTaskmd5_ptr;
	static anos_tw_taskmd_t *testTaskmd6_ptr;
	static anos_tw_taskmd_t *testTaskmd7_ptr;
	static anos_tw_taskmd_t *testTaskmd8_ptr;
	static anos_tw_taskmd_t *testTaskmd9_ptr;
	static anos_tw_taskmd_t *testTaskmd10_ptr;
	static anos_tw_taskmd_t *testTaskmd11_ptr;
	static anos_tw_taskmd_t *testTaskmd12_ptr;
	static anos_tw_taskmd_t *testTaskmd13_ptr;
	static anos_tw_taskmd_t *testTaskmd14_ptr;
	static anos_tw_taskmd_t *testTaskmd15_ptr;
	static anos_tw_taskmd_t *testTaskmd16_ptr;
	static anos_tw_taskmd_t *testTaskmd17_ptr;
	static anos_tw_taskmd_t *testTaskmd18_ptr;
	static anos_tw_taskmd_t *testTaskmd19_ptr;
	static anos_tw_taskmd_t *testTaskmd20_ptr;
	static anos_tw_taskmd_t *testTaskmd21_ptr;
	static anos_tw_taskmd_t *testTaskmd22_ptr;
	static anos_tw_taskmd_t *testTaskmd23_ptr;
	static anos_tw_taskmd_t *testTaskmd24_ptr;
	static anos_tw_taskmd_t *testTaskmd25_ptr;
	static anos_tw_taskmd_t *testTaskmd26_ptr;
	static anos_tw_taskmd_t *testTaskmd27_ptr;
	static anos_tw_taskmd_t *testTaskmd28_ptr;
	static anos_tw_taskmd_t *testTaskmd29_ptr;
	static anos_tw_taskmd_t *testTaskmd30_ptr;
	static anos_tw_taskmd_t *testTaskmd31_ptr;
	static anos_tw_taskmd_t *testTaskmd32_ptr;
	static anos_tw_taskmd_t *testTaskmd33_ptr;
	static anos_tw_taskmd_t *testTaskmd34_ptr;
	static anos_tw_taskmd_t *testTaskmd35_ptr;
	static anos_tw_taskmd_t *testTaskmd36_ptr;
	static anos_tw_taskmd_t *testTaskmd37_ptr;
	static anos_tw_taskmd_t *testTaskmd38_ptr;
	static anos_tw_taskmd_t *testTaskmd39_ptr;
	static anos_tw_taskmd_t *testTaskmd40_ptr;
	static anos_tw_taskmd_t *testTaskmd41_ptr;
	static anos_tw_taskmd_t *testTaskmd42_ptr;
	static anos_tw_taskmd_t *testTaskmd43_ptr;
	static anos_tw_taskmd_t *testTaskmd44_ptr;
	static anos_tw_taskmd_t *testTaskmd45_ptr;
	static anos_tw_taskmd_t *testTaskmd46_ptr;
	static anos_tw_taskmd_t *testTaskmd47_ptr;
	static anos_tw_taskmd_t *testTaskmd48_ptr;
	static anos_tw_taskmd_t *testTaskmd49_ptr;
	static anos_tw_taskmd_t *testTaskmd50_ptr;
	static anos_tw_taskmd_t *testTaskmd51_ptr;
	static anos_tw_taskmd_t *testTaskmd52_ptr;
	static anos_tw_taskmd_t *testTaskmd53_ptr;

	static void anos_Tw_test1(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task1\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test2(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task2\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test3(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task3\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test4(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task4\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test5(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task5\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test6(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task6\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test7(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task7\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test8(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task8\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test9(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task9\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test10(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task10\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test11(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task11\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test12(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task12\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test13(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task13\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 13)
		{
			ANOS_Tw_Task_Del_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Delete myself-->Test TW Task13,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test14(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task14\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 14)
		{
			ANOS_Tw_Task_Del_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Delete myself-->Test TW Task14,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test15(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task15\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 15)
		{
			ANOS_Tw_Task_Del_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Delete myself-->Test TW Task15,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test16(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task16\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 16)
		{
			ANOS_Tw_Task_Del_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Delete myself-->Test TW Task16,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test17(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task17\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 17)
		{
			ANOS_Tw_Task_Suspend_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Suspend myself-->Test TW Task17,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test18(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{

		LOCAL_PRINTF(" *** In Test TW Task18\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 18)
		{
			ANOS_Tw_Task_Suspend_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Suspend myself-->Test TW Task18,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test19(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task19\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 19)
		{
			ANOS_Tw_Task_Suspend_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Suspend myself-->Test TW Task19,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test20(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task20\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 20)
		{
			ANOS_Tw_Task_Suspend_ItMask(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I Suspend myself-->Test TW Task20,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test21(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task21\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd1_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task1",
													  anos_Tw_test1,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd1_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd1_ptr-->Test TW Task21,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test22(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task22\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd2_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task2",
													  anos_Tw_test2,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd2_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd2_ptr-->Test TW Task22,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test23(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task23\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd3_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task3",
													  anos_Tw_test3,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd3_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd3_ptr-->Test TW Task23,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test24(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task24\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd4_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task4",
													  anos_Tw_test4,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd4_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd4_ptr-->Test TW Task24,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test25(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task25\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 25)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd27_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd27_ptr-->Test TW Task25,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test26(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task26\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 26)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd28_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd28_ptr-->Test TW Task26,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test27(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task27\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test28(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task28\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test29(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task29\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 20)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd31_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd31_ptr-->Test TW Task29,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 25)
		{
			ANOS_Tw_Task_Resume_ItMask(testTaskmd31_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd31_ptr-->Test TW Task29,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test30(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task30\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 20)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd32_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd32_ptr-->Test TW Task30,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 25)
		{
			ANOS_Tw_Task_Resume_ItMask(testTaskmd32_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd32_ptr-->Test TW Task29,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test31(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task31\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test32(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task32\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
	}

	static void anos_Tw_test33(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task33\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 30)
		{
			ANOS_Tw_Task_Del(testTaskmd35_ptr);
			LOCAL_PRINTF(" *** I del testTaskmd35_ptr-->Test TW Task33,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test34(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task34\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 30)
		{
			ANOS_Tw_Task_Del(testTaskmd36_ptr);
			LOCAL_PRINTF(" *** I del testTaskmd36_ptr-->Test TW Task34,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test35(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task35\n\r");
	}

	static void anos_Tw_test36(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task36\n\r");
	}

	static void anos_Tw_test37(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task37\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd1_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task1",
													  anos_Tw_test1,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd1_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd1_ptr-->Test TW Task37,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 15)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd1_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd1_ptr-->Test TW Task37,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 20)
		{
			ANOS_Tw_Task_Resume_ItMask(testTaskmd1_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd1_ptr-->Test TW Task37,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 25)
		{
			ANOS_Tw_Task_Del(testTaskmd39_ptr);
			LOCAL_PRINTF(" *** I del testTaskmd39_ptr-->Test TW Task37,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test38(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task38\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 10)
		{
			testTaskmd2_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task2",
													  anos_Tw_test2,
													  ANOS_NULL,
													  200,
													  800,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL,
													  ANOS_NULL);

			ANOS_Tw_Task_Add_ItMask(testTaskmd2_ptr);
			LOCAL_PRINTF(" *** I add testTaskmd2_ptr-->Test TW Task38,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 15)
		{
			ANOS_Tw_Task_Suspend_ItMask(testTaskmd2_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd2_ptr-->Test TW Task38,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 20)
		{
			ANOS_Tw_Task_Resume_ItMask(testTaskmd2_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd2_ptr-->Test TW Task38,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 25)
		{
			ANOS_Tw_Task_Del(testTaskmd40_ptr);
			LOCAL_PRINTF(" *** I del testTaskmd40_ptr-->Test TW Task38,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test39(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task39\n\r");
	}

	static void anos_Tw_test40(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task40\n\r");
	}

	static void anos_Tw_test41(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task41\n\r");
	}

	static void anos_Tw_test42(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task42\n\r");
	}

	static void anos_Tw_test43(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task43\n\r");
	}

	static void anos_Tw_test44(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task44\n\r");
	}

	static void anos_Tw_test45(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task45\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Tw_Task_Del(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->Test TW Task45,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Suspend(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->Test TW Task45,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Resume(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->Test TW Task45,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test46(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task46\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Tw_Task_Del(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->Test TW Task46,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Suspend(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->Test TW Task46,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Resume(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->Test TW Task46,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test47(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task47\n\r");
		if (f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt == 5)
		{
			ANOS_Tw_Task_Del(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I del myself-->Test TW Task47,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Suspend(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I suspend myself but i have been done-->Test TW Task47,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			ANOS_Tw_Task_Resume(f_thisTwTaskmd_ptr);
			LOCAL_PRINTF(" *** I resume myself but i have been done-->Test TW Task47,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
	}

	static void anos_Tw_test48(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF(" *** In Test TW Task48\n\r");
	}

	static void anos_Tw_test49(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		uint32_t i;
		LOCAL_PRINTF(" *** In Test TW Task49\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
		LOCAL_PRINTF("Tw Slot Now:[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		}
		LOCAL_PRINTF("]\n\r");
	}

	static void anos_Tw_test50(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		uint32_t i;
		static uint32_t cnt = 0;
		LOCAL_PRINTF(" *** In Test TW Task50\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
		LOCAL_PRINTF("Tw Slot Now:[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		}
		LOCAL_PRINTF("]\n\r");
		cnt++;

		if (cnt == 20)
		{
			ANOS_Tw_Task_Suspend(testTaskmd51_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd51_ptr-->Test TW Task50,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (cnt == 40)
		{
			ANOS_Tw_Task_Resume(testTaskmd51_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd51_ptr-->Test TW Task50,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			cnt = 0;
		}
	}

	static void anos_Tw_test51(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		uint32_t i;
		LOCAL_PRINTF(" *** In Test TW Task51\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
		LOCAL_PRINTF("Tw Slot Now:[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		}
		LOCAL_PRINTF("]\n\r");
	}

	static void anos_Tw_test52(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		uint32_t i;
		static uint32_t cnt = 0;
		LOCAL_PRINTF(" *** In Test TW Task52\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
		LOCAL_PRINTF("Tw Slot Now:[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		}
		LOCAL_PRINTF("]\n\r");
		cnt++;

		if (cnt == 20)
		{
			ANOS_Tw_Task_Suspend(testTaskmd53_ptr);
			LOCAL_PRINTF(" *** I suspend testTaskmd53_ptr-->Test TW Task52,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
		}
		if (cnt == 40)
		{
			ANOS_Tw_Task_Resume(testTaskmd53_ptr);
			LOCAL_PRINTF(" *** I resume testTaskmd53_ptr -->Test TW Task52,cnt==%d\n\r", f_thisTwTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_runCnt);
			cnt = 0;
		}
	}

	static void anos_Tw_test53(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		uint32_t i;
		LOCAL_PRINTF(" *** In Test TW Task53\n\r");
		ANOS_Tw_Task_Full_Info_Dump(f_thisTwTaskmd_ptr->m_twTaskd_ptr);
		LOCAL_PRINTF("Tw Slot Now:[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		}
		LOCAL_PRINTF("]\n\r");
	}
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 时间轮任务测试函数
	 * @note 已测试
	 */
	anos_err_t ANOS_Tw_Task_Init_Test(void)
	{
		// anos_tw_slot_pos_t slotPosNow_arr;
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (15ULL), slotPosNow_arr);
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (20ULL + 64), slotPosNow_arr);
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (20ULL + 64 * 18), slotPosNow_arr);
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (64ULL * 64), slotPosNow_arr);
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (20ULL + 64 * 64), slotPosNow_arr);
		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (20ULL + 64 * 64 * 8), slotPosNow_arr);

		// anos_tw_tick_to_slot_accu(g_anos_sysTW_ptr, (64ULL * 64 * 64 * 64 * 64 * 64), slotPosNow_arr);

		// 每一个函数就代表一个测试场景
		ANOS_Tw_Task_Tesk_Add();
		// ANOS_Tw_Task_Tesk_Del_Self();
		// ANOS_Tw_Task_Tesk_Suspend_Self();
		// ANOS_Tw_Task_Tesk_Add_Another();
		// ANOS_Tw_Task_Tesk_Suspend_Another();
		// ANOS_Tw_Task_Tesk_Resume_Another();
		// ANOS_Tw_Task_Tesk_Del_Another();
		// ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_Another();
		// ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_others();
		// ANOS_Tw_Task_Tesk_Non_periodic();
		// ANOS_Tw_Task_Tesk_Del_Suspend_Resume();
		ANOS_Tw_Task_Tesk_Loop();
		ANOS_Tw_Task_Tesk_Repeat_Suspend_Resume();
		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务添加测试函数
	 * @note 已测试
	 */
	void ANOS_Tw_Task_Tesk_Add(void)
	{
		testTaskmd1_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task1",
												  anos_Tw_test1,
												  ANOS_NULL,
												  200,
												  800,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);

		testTaskmd2_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task2",
												  anos_Tw_test2,
												  ANOS_NULL,
												  200,
												  800,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd3_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task3",
												  anos_Tw_test3,
												  ANOS_NULL,
												  400,
												  1020,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd4_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task4",
												  anos_Tw_test4,
												  ANOS_NULL,
												  400,
												  1020,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd5_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task5",
												  anos_Tw_test5,
												  ANOS_NULL,
												  800,
												  600,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd6_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task6",
												  anos_Tw_test6,
												  ANOS_NULL,
												  800,
												  600,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd7_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task7",
												  anos_Tw_test7,
												  ANOS_NULL,
												  1020,
												  900,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd8_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task8",
												  anos_Tw_test8,
												  ANOS_NULL,
												  1020,
												  900,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd9_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task9",
												  anos_Tw_test9,
												  ANOS_NULL,
												  1020,
												  800,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);
		testTaskmd10_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task10",
												   anos_Tw_test10,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd11_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task11",
												   anos_Tw_test11,
												   ANOS_NULL,
												   1000,
												   1000,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd12_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task12",
												   anos_Tw_test12,
												   ANOS_NULL,
												   400,
												   400,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);

		ANOS_Tw_Task_Add_ItMask(testTaskmd1_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd2_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd3_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd4_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd5_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd6_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd7_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd8_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd9_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd10_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd11_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd12_ptr);
	}

	/**
	 * @brief 时间轮任务删除自己测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Del_Self(void)
	{
		testTaskmd13_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task13",
												   anos_Tw_test13,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd14_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task14",
												   anos_Tw_test14,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd15_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task15",
												   anos_Tw_test15,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd16_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task16",
												   anos_Tw_test16,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd13_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd14_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd15_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd16_ptr);
	}

	/**
	 * @brief 时间轮任务挂起自己测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Suspend_Self(void)
	{
		testTaskmd17_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task17",
												   anos_Tw_test17,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd18_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task18",
												   anos_Tw_test18,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd19_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task19",
												   anos_Tw_test19,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd20_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task20",
												   anos_Tw_test20,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd17_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd18_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd19_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd20_ptr);
	}

	/**
	 * @brief 时间轮任务添加别人测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Add_Another(void)
	{
		testTaskmd21_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task21",
												   anos_Tw_test21,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd22_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task22",
												   anos_Tw_test22,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd23_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task23",
												   anos_Tw_test23,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd24_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task24",
												   anos_Tw_test24,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd21_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd22_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd23_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd24_ptr);
	}

	/**
	 * @brief 时间轮任务挂起别人测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Suspend_Another(void)
	{
		testTaskmd25_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task25",
												   anos_Tw_test25,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd26_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task26",
												   anos_Tw_test26,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd27_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task27",
												   anos_Tw_test27,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd28_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task28",
												   anos_Tw_test28,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd25_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd26_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd27_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd28_ptr);
	}

	/**
	 * @brief 时间轮任务恢复别人测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Resume_Another(void)
	{
		testTaskmd29_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task29",
												   anos_Tw_test29,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd30_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task30",
												   anos_Tw_test30,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd31_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task31",
												   anos_Tw_test31,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd32_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task32",
												   anos_Tw_test32,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd29_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd30_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd31_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd32_ptr);
	}

	/**
	 * @brief 时间轮任务删除别人测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Del_Another(void)
	{
		testTaskmd33_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task33",
												   anos_Tw_test33,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd34_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task34",
												   anos_Tw_test34,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd35_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task35",
												   anos_Tw_test35,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd36_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task36",
												   anos_Tw_test36,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd33_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd34_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd35_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd36_ptr);
	}

	/**
	 * @brief 时间轮任务先添加再挂起再恢复再删除别人("别人"自始至终为同一个任务)测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_Another(void)
	{
		testTaskmd37_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task37",
												   anos_Tw_test37,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd38_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task38",
												   anos_Tw_test38,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd39_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task39",
												   anos_Tw_test39,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd40_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task40",
												   anos_Tw_test40,
												   ANOS_NULL,
												   1020,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd37_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd38_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd39_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd40_ptr);
	}

	/**
	 * @brief 时间轮任务先添加再挂起再恢复再删除别人(添加的为一批任务,挂起和恢复为另一批任务,删除又为另一批任务)测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_others(void)
	{
		ANOS_Tw_Task_Tesk_Add_Another();
		ANOS_Tw_Task_Tesk_Resume_Another();
		ANOS_Tw_Task_Tesk_Del_Another();
	}

	/**
	 * @brief 时间轮非周期任务测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Non_periodic(void)
	{
		testTaskmd41_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task41",
												   anos_Tw_test41,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd42_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task42",
												   anos_Tw_test42,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd43_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task43",
												   anos_Tw_test43,
												   ANOS_NULL,
												   1000,
												   0,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd44_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task44",
												   anos_Tw_test44,
												   ANOS_NULL,
												   1000,
												   0,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd41_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd42_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd43_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd44_ptr);
	}

	/**
	 * @brief 时间轮周期任务删除后再对已经删除的任务进行非添加操作测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 * 这个测试会打印ERR错误,不过没事,只是为了free掉存有已经释放了的任务管理描述符地址的待处理任务管理描述符
	 */
	void ANOS_Tw_Task_Tesk_Del_Suspend_Resume(void)
	{
		testTaskmd45_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task45",
												   anos_Tw_test45,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd46_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task46",
												   anos_Tw_test46,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd47_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task47",
												   anos_Tw_test47,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		testTaskmd48_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task48",
												   anos_Tw_test48,
												   ANOS_NULL,
												   1000,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd45_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd46_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd47_ptr);
		ANOS_Tw_Task_Add_ItMask(testTaskmd48_ptr);
	}

	/**
	 * @brief 时间轮周期任务套圈测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 * 这个测试会打印ERR错误,不过没事,只是为了free掉存有已经释放了的任务管理描述符地址的待处理任务管理描述符
	 */
	void ANOS_Tw_Task_Tesk_Loop(void)
	{
		testTaskmd49_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task49",
												   anos_Tw_test49,
												   ANOS_NULL,
												   100,
												   600,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd49_ptr);
	}

	/**
	 * @brief 时间轮周期任务反复挂起恢复测试函数
	 * @note 已测试,这里的任务都是周期执行的,注意有些接口不能周期执行,并不是函数功能的错误,而是你测试执行逻辑有问题
	 */
	void ANOS_Tw_Task_Tesk_Repeat_Suspend_Resume(void)
	{
		testTaskmd50_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task50",
												   anos_Tw_test50,
												   ANOS_NULL,
												   100,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd50_ptr);
		testTaskmd51_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task51",
												   anos_Tw_test51,
												   ANOS_NULL,
												   100,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd51_ptr);
		testTaskmd52_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task52",
												   anos_Tw_test52,
												   ANOS_NULL,
												   100,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd52_ptr);
		testTaskmd53_ptr = ANOS_Tw_Task_Reg_ItMask("Test TW Task53",
												   anos_Tw_test53,
												   ANOS_NULL,
												   100,
												   800,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL,
												   ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(testTaskmd53_ptr);
	}
#ifdef __cplusplus
}
#endif // Compatible C++
