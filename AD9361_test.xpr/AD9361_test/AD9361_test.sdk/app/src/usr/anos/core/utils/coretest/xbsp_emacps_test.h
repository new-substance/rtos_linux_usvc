

#ifndef __XBSP_EMACPS_TEST_H_PROTECT
#define __XBSP_EMACPS_TEST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/

#include "xbsp_emacps.h"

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
#define TEST_ETH_DEST_MAC_OFFSET (0U)
#define TEST_ETH_SRC_MAC_OFFSET (6U + TEST_ETH_DEST_MAC_OFFSET)
#define TEST_ETH_MAC_TYPE_OFFSET (6U + TEST_ETH_SRC_MAC_OFFSET)
#define TEST_ETH_MAC_DATA_OFFSET (2U + TEST_ETH_MAC_TYPE_OFFSET)
#define TEST_PC_MAC_ADDR {0x00, 0xE0, 0x70, 0xEB, 0x3D, 0x46} //{0x58, 0x11, 0x22, 0x81, 0x7d, 0x18,}//
#define TEST_ETH_BROADCAST_ADDR {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}
#define TEST_ETH_MAC_TYPE 0x0806
#define ANOS_ETH_PKT_LENGTH (512U)
#define TEST_ANOS_ETH_PKT_SEND_NUM (16U)
	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/
	extern anos_err_t ANOS_EMAC_test();
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __XBSP_EMACPS_TEST_H_PROTECT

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