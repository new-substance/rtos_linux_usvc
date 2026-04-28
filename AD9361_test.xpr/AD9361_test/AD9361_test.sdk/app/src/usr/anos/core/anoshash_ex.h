//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-11 10:40:07
 * File Name: anoshash_ex.h
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-11
 * ------------------
 * Description:
 * ANOS 简单哈希拓展
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSHASH_EX_H_PROTECT
#define __ANOSHASH_EX_H_PROTECT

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

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	// hash fun

	extern uint32_t anos_hash_ex_modular_u32(const void *f_key_ptr, uint32_t f_hashTableCap);
	extern uint32_t anos_hash_ex_modular_u16(const void *f_key_ptr, uint32_t f_hashTableCap);
	extern uint32_t anos_hash_ex_mac_addr(const void *f_key_ptr, uint32_t f_hashTableCap);

	// cmp fun
	extern anos_bool_t anos_hash_ex_mac_addr_cmp(const void *f_key1_ptr, const void *f_key2_ptr);
	extern anos_bool_t anos_hash_ex_keycmp_u16(const void *f_key1_ptr, const void *f_key2_ptr);


#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSHASH_EX_H_PROTECT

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