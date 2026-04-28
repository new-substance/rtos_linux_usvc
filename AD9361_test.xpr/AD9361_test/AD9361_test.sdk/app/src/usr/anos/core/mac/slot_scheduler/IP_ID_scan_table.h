/*
 * @Organization: XDU
 * @Author: zelda
 * @Date: 2024-07-30 15:15:32
 * @LastEditors: Do not edit
 * @LastEditTime: 2024-07-30 15:37:32
 * @FilePath: \MixedAccess_STABLE\fpga.sdk\Mix_Access\src\core\mac\80211\IP_ID_scan_table.h
 * @Tool Versions: VScode
 * @Description: 
 */

#ifndef __IP_ID_SCAN_TABLE_H_PROTECT
#define __IP_ID_SCAN_TABLE_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"
#include "string.h"
#include "anosdef.h"
#include "ipv6.h"
#include "olsr_types.h"
#include "route/inet_nptopn.h"
#include "ipcalc.h"
	#ifdef __cplusplus
	extern "C"{
	#endif					//Compatible C++
	
/*-------------------------------------------------------*\
					  Reg Define
\*-------------------------------------------------------*/

/*-------------------------------------------------------*\
				   Enum/Union/Struct
\*-------------------------------------------------------*/

/*-------------------------------------------------------*\
			Referential function definition
\*-------------------------------------------------------*/
/**
 * @brief 根据IP查找ID
 * @param S_addr IP
 *        有效参数: 
 *        - \b uint32_t
 * @return 设备ID
 */
uint8_t IP_ID_scan_table(uint32_t S_addr);
uint8_t IPV6_ID_scan_table(union olsr_ip_addr *f_NetDev_Id_Addr_Ptr);

	#ifdef __cplusplus		//Compatible C++
	}
	#endif
#endif //endif __SLOT_SCHEDULER_H_PROTECT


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