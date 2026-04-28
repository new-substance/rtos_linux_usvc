#ifndef __HA_TRX_TEST_H_PROTECT
#define __HA_TRX_TEST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anostask.h"
#include "anosusvc.h"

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
#define PKT_LEN_0 (90) // cat
#define PKT_LEN_1 (80) // rat
#define ONCE_TRANS_PKT_NUM (1)
#define HA_TRX_TEST_MODE_SEL (1) // other: CAT+RAT 1:RAT 2:CAT

#define PKT_TYPE_TEST 0x0C
#define PKT_FLAG_TEST 0x00
#define PKT_MCS_TEST 0xB
#define PKT_MAC_ADDR_WIDTH_TEST (6U)
#define PKT_DEST_MAC_ADDR_TEST {0x00, 0x01, 0x02, 0x03, 0x04, 0x05}
#define PKT_BSSID_TEST {0xa1, 0xa2, 0xa3, 0xa3, 0xa5, 0xa6}
#define PKT_BEACON_TEST {0xff, 0xff, 0xff, 0xff, 0xff, 0xff}
#define PKT_BEACON_LEVEL_TEST (0x06)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_taskmd_t *Ha_TRX_Test_Task_Get_Taskmd(void);
	extern anos_err_t Ha_TRX_Test_Task_Add_To(anos_usvcd_t *thisSvc_ptr);
	extern anos_err_t Ha_TRX_Test_Task_Delete_From(anos_usvcd_t *thisSvc_ptr);
	extern anos_err_t Ha_TRX_Test_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr);
	extern anos_err_t Ha_TRX_Test_Task_Resum_From(anos_usvcd_t *thisSvc_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_TRX_TEST_H_PROTECT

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