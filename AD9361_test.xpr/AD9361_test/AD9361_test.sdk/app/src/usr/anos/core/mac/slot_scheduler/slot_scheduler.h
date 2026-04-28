/*
 * @Organization: XDU
 * @Author: zelda
 * @Date: 2024-06-15 18:31:56
 * @LastEditors: Do not edit
 * @LastEditTime: 2024-08-14 10:35:27
 * @FilePath: \Mix_Access\src\core\mac\slot_scheduler\slot_scheduler.h
 * @Tool Versions: VScode
 * @Description: 为节点分配时隙
 */

#ifndef __SLOT_SCHEDULER_H_PROTECT
#define __SLOT_SCHEDULER_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"
#include "route/tc_set.h"
#include "route/olsr_types.h"
#include "IP_ID_scan_table.h"
#include "anosdef.h"
#include "anostime_ex.h"
#include "anostw.h"
#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

#define anos_slot_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), NetDev_slot_list_t, slot_node, (c_iterator_ptr), (tmpC_ptr))
/*-------------------------------------------------------*\
					  Reg Define
\*-------------------------------------------------------*/
#define LOWEST_BIT_MASK 0x00000001
#define DEVICE_NUM_MAX (32)
	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/
	extern anos_bool_t g_routeUpdate_sem;
	typedef struct NetDev_IP_struct
	{
		uint8_t NetDev_seriNum;		  // IP 对应的 serialNum
		uint8_t available_slot_num;	  // 申请的可用时隙数
		uint32_t slot;				  // 该 NetDev 分配的时隙
		uint8_t NetDev_ID;			  // 设备ID
		union olsr_ip_addr NetDev_IP; // NetDev IP
	} NetDev_IP_st;

	typedef struct topology_information
	{
		uint8_t NetDev_num;			 // 节点总数
		uint8_t NetDev_num_max;		 // 最大节点数
		uint8_t slot_num;			 // 时隙总数
		uint32_t *NetDev_link;		 // 连接拓扑矩阵
		NetDev_IP_st *NetDev_IP_set; // 节点组

	} topology_inf;

	typedef struct NetDev_slot_list
	{
		anos_list_t slot_node;
		NetDev_IP_st NetDev_IP_set; // 节点组
	} NetDev_slot_list_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/
	extern NetDev_slot_list_t *gl_slot_table_head;

	/**
	 * @brief 时隙分配函数
	 */
	extern 	anos_err_t slot_scheduler(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);
	extern anos_err_t Slot_Scheduler_Init();
	void Slot_list_init();
#ifdef __cplusplus // Compatible C++
}
#endif
#endif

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