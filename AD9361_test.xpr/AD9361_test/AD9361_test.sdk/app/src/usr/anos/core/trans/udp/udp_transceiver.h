#ifndef __ANOS_UDP_TRANSCEIVER_H_PROTECT
#define __ANOS_UDP_TRANSCEIVER_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/

#include "udp.h"
#include "anospktd.h"
#include "ipv6.h"
#include "anospktgen.h"
#include "anossmm.h"
#include "anosnetdef.h"
#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/*-------------------------------------------------------*\
						 Define
	\*-------------------------------------------------------*/

	typedef void (*udp_recv_fn_ptr)(anos_pktd_t *f_pbuf_ptr, void *f_usrPara_ptr);

	struct udp_pcb
	{
		anos_list_t m_udp_pcb_node;

		ip_pcb_t m_ip_pcb;
		uint8_t m_flags;
		uint16_t m_local_port;
		uint16_t m_remote_port;
		udp_recv_fn_ptr m_recv_fn_ptr;
		void *m_fn_para_ptr;
	};
	typedef struct udp_pcb udp_pcb_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern void ANOS_Udp_Init();
	extern udp_pcb_t *Udp_Bind_Ipv4(ip_addr_t local_ip_addr,
									uint16_t local_port,
									udp_recv_fn_ptr recv_fn,
									void *fn_arg);
	extern anos_err_t Udp_Connect_Ipv4(udp_pcb_t *pcb_ptr,
									   ip_addr_t remote_ip_addr,
									   uint16_t remote_port);
	extern void Udp_Disconnect_Ipv4(udp_pcb_t *pcb_ptr);

	extern udp_pcb_t *Udp_Bind_Ipv6(ipv6_addr_t *local_ipv6_addr,
									uint16_t m_local_port,
									udp_recv_fn_ptr recv_fn,
									void *fn_arg);
	extern anos_err_t Udp_Connect_Ipv6(udp_pcb_t *pcb_ptr,
									   ipv6_addr_t *remote_ipv6_addr,
									   uint16_t m_remote_port);
	extern void Udp_Disconnect_Ipv6(udp_pcb_t *pcb_ptr);

	extern void Udp_Pcb_Free(udp_pcb_t *pcb_ptr);

	extern anos_err_t Udp_Send(udp_pcb_t *pcb_ptr,
							   anos_pktd_t *f_pbuf_ptr,
							   uint32_t ip_version);
	extern void Udp_Receive_Ipv4(anos_pktd_t *f_pbuf_ptr);
	extern void Udp_Receive_Ipv6(anos_pktd_t *f_pbuf_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_UDP_TRANSCEIVER_H_PROTECT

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