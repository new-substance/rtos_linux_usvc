#ifndef __ANOSTW_TEST_H_PROTECT
#define __ANOSTW_TEST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t ANOS_Tw_Task_Init_Test(void);
	extern void ANOS_Tw_Task_Tesk_Add(void);
	extern void ANOS_Tw_Task_Tesk_Del_Self(void);
	extern void ANOS_Tw_Task_Tesk_Suspend_Self(void);
	extern void ANOS_Tw_Task_Tesk_Add_Another(void);
	extern void ANOS_Tw_Task_Tesk_Suspend_Another(void);
	extern void ANOS_Tw_Task_Tesk_Resume_Another(void);
	extern void ANOS_Tw_Task_Tesk_Del_Another(void);
	extern void ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_Another(void);
	extern void ANOS_Tw_Task_Tesk_Add_Suspend_Resume_Del_others(void);
	extern void ANOS_Tw_Task_Tesk_Non_periodic(void);
	extern void ANOS_Tw_Task_Tesk_Del_Suspend_Resume(void);
	extern void ANOS_Tw_Task_Tesk_Loop(void);
	extern void ANOS_Tw_Task_Tesk_Repeat_Suspend_Resume(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTASK_TEST_H_PROTECT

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