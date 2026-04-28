#ifndef __TRANSPORT_UDP_H__
#define __TRANSPORT_UDP_H__

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"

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

#define anos_udp_pcb_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe(l_head_ptr, udp_pcb_t, m_udp_pcb_node, c_iterator_ptr, tmpC_ptr)
#define anos_udp_pcb_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry(l_head_ptr, anos_taskd_t, m_taskdNode, c_iterator_ptr)
#define anos_udp_pcb_list_add_head(f_l_head_ptr, f_newNode_ptr) anos_list_add_head(f_l_head_ptr, f_newNode_ptr)
#define anos_udp_pcb_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail(f_l_head_ptr, f_newNode_ptr)
#define anos_udp_pcb_list_pop_head(f_l_head_ptr) anos_list_pop_head(f_l_head_ptr)
#define anos_udp_pcb_list_pop_tail(f_l_head_ptr) anos_list_pop_tail(f_l_head_ptr)
#define anos_udp_pcb_list_del_all(f_l_head_ptr) anos_list_clear(f_l_head_ptr)
#define anos_udp_pcb_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del(f_l_head_ptr, f_delNode_ptr)
#define anos_udp_pcb_list_is_empty(f_l_head_ptr) anos_list_is_empty(f_l_head_ptr)
#define anos_udp_pcb_list_count(f_l_head_ptr) anos_list_count(f_l_head_ptr)

#define ANOS_IPV4 4U
#define ANOS_IPV6 6U

#define UDP_TTL 255
#define UDP_HDR_LEN sizeof(udp_hdr_t)
#define UDP_LOCAL_PORT_RANGE_START 0xc000
#define UDP_LOCAL_PORT_RANGE_END 0xffff
#define UDP_LOCAL_PORT_NUM_MAX 1024
#define udp_local_port_is_valid(lp) (((lp) - UDP_LOCAL_PORT_RANGE_START) < UDP_LOCAL_PORT_NUM_MAX)

#define UDP_FLAGS_CHKSUM ((1U) << (0))
#define UDP_FLAGS_BINDED ((1U) << (1))
#define UDP_FLAGS_CONNECTED ((1U) << (2))
#define UDP_FLAGS_MULTICAST_LOOP ((1U) << (3))

#define UDP_PCB_GET_FLAGS(pcb_ptr) ((pcb_ptr)->m_flags)
#define UDP_PCB_SET_FLAGS(pcb_ptr, flag) ((pcb_ptr)->m_flags |= (flag))
#define UDP_PCB_CLEAR_FLAG(pcb_ptr, flag) ((pcb_ptr)->m_flags &= (uint8_t)(~(flag) & 0xff))
#define UDP_IS_BINDED(pcb_ptr) ((pcb_ptr)->m_flags & UDP_FLAGS_BINDED)
#define UDP_IS_CONNECTED(pcb_ptr) ((pcb_ptr)->m_flags & UDP_FLAGS_CONNECTED)

#define LOCAL_PORT_TO_INDEX(port) ((port) - UDP_LOCAL_PORT_RANGE_START)
#define INDEX_TO_LOCAL_PORT(index) ((index) + UDP_LOCAL_PORT_RANGE_START)

	/*-------------------------------------------------------*\
						   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief udp头
	 * @param src_port 源端口号
	 * @param dest_port 目的端口号
	 * @param len 长度字段,包括udp头长度和appload长度
	 * @param chksum 校验和字段,为0表示默认正确
	 */
	struct udp_hdr
	{
		uint16_t src_port;
		uint16_t dest_port;
		uint16_t len;
		uint16_t chksum;
	} __anos_packed;
	typedef struct udp_hdr udp_hdr_t;

	/*-------------------------------------------------------*\
				 Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif /* __TRANSPORT_UDP_H__ */

// /*-------------------------------------------------------*\
//                        Example Helper
// \*-------------------------------------------------------*/

// /* Documents for direct replication */

// /*
//  * name:/
//  * des:/
//  * how2use:/
//  * other:/
//  */
// /*
// ...
// */