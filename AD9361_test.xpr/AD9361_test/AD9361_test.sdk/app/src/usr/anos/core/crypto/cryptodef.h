//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-19 14:20:04
 * File Name: cryptodef.h
 * Module Name: crypto define
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-19
 * ------------------
 * Description:
 * 加密相关宏定义
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __CRYPTODEF_H_PROTECT
#define __CRYPTODEF_H_PROTECT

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

#define ANOS_CRYPTO_KEY_MAXLEN (16U)

#define WPA_KEY_MGMT_IEEE8021X ANOS_BIT0
#define WPA_KEY_MGMT_PSK ANOS_BIT1
#define WPA_KEY_MGMT_NONE ANOS_BIT2
#define WPA_KEY_MGMT_IEEE8021X_NO_WPA ANOS_BIT3
#define WPA_KEY_MGMT_WPA_NONE ANOS_BIT4
#define WPA_KEY_MGMT_FT_IEEE8021X ANOS_BIT5
#define WPA_KEY_MGMT_FT_PSK ANOS_BIT6
#define WPA_KEY_MGMT_IEEE8021X_SHA256 ANOS_BIT7
#define WPA_KEY_MGMT_PSK_SHA256 ANOS_BIT8
#define WPA_KEY_MGMT_WPS ANOS_BIT9
#define WPA_KEY_MGMT_SAE ANOS_BIT10
#define WPA_KEY_MGMT_FT_SAE ANOS_BIT11
#define WPA_KEY_MGMT_WAPI_PSK ANOS_BIT12
#define WPA_KEY_MGMT_WAPI_CERT ANOS_BIT13
#define WPA_KEY_MGMT_CCKM ANOS_BIT14
#define WPA_KEY_MGMT_OSEN ANOS_BIT15
#define WPA_KEY_MGMT_IEEE8021X_SUITE_B ANOS_BIT16
#define WPA_KEY_MGMT_IEEE8021X_SUITE_B_192 ANOS_BIT17
#define WPA_KEY_MGMT_FILS_SHA256 ANOS_BIT18
#define WPA_KEY_MGMT_FILS_SHA384 ANOS_BIT19
#define WPA_KEY_MGMT_FT_FILS_SHA256 ANOS_BIT20
#define WPA_KEY_MGMT_FT_FILS_SHA384 ANOS_BIT21
#define WPA_KEY_MGMT_OWE ANOS_BIT22
#define WPA_KEY_MGMT_DPP ANOS_BIT23
#define WPA_KEY_MGMT_FT_IEEE8021X_SHA384 ANOS_BIT24
#define WPA_KEY_MGMT_PASN ANOS_BIT25
#define WPA_KEY_MGMT_SAE_EXT_KEY ANOS_BIT26
#define WPA_KEY_MGMT_FT_SAE_EXT_KEY ANOS_BIT27

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __CRYPTODEF_H_PROTECT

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