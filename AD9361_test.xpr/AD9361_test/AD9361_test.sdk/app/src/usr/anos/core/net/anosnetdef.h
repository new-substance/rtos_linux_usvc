//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-02 11:47:31
 * File Name: anosnetdef.h
 * Module Name: anos network
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-02
 * ------------------
 * Description:
 * 网络层相关宏定义和设置
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSNETDEF_H_PROTECT
#define __ANOSNETDEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anos_hmacdef.h"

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
	/* Standard well-defined IP protocols.  */
	enum
	{
		IPPROTO_IP = 0, /* Dummy protocol for TCP.  */
#define IPPROTO_IP IPPROTO_IP
		IPPROTO_ICMP = 1, /* Internet Control Message Protocol.  */
#define IPPROTO_ICMP IPPROTO_ICMP
		IPPROTO_IGMP = 2, /* Internet Group Management Protocol. */
#define IPPROTO_IGMP IPPROTO_IGMP
		IPPROTO_IPIP = 4, /* IPIP tunnels (older KA9Q tunnels use 94).  */
#define IPPROTO_IPIP IPPROTO_IPIP
		IPPROTO_TCP = 6, /* Transmission Control Protocol.  */
#define IPPROTO_TCP IPPROTO_TCP
		IPPROTO_EGP = 8, /* Exterior Gateway Protocol.  */
#define IPPROTO_EGP IPPROTO_EGP
		IPPROTO_PUP = 12, /* PUP protocol.  */
#define IPPROTO_PUP IPPROTO_PUP
		IPPROTO_UDP = 17, /* User Datagram Protocol.  */
#define IPPROTO_UDP IPPROTO_UDP
		IPPROTO_IDP = 22, /* XNS IDP protocol.  */
#define IPPROTO_IDP IPPROTO_IDP
		IPPROTO_TP = 29, /* SO Transport Protocol Class 4.  */
#define IPPROTO_TP IPPROTO_TP
		IPPROTO_DCCP = 33, /* Datagram Congestion Control Protocol.  */
#define IPPROTO_DCCP IPPROTO_DCCP
		IPPROTO_IPV6 = 41, /* IPv6 header.  */
#define IPPROTO_IPV6 IPPROTO_IPV6
		IPPROTO_RSVP = 46, /* Reservation Protocol.  */
#define IPPROTO_RSVP IPPROTO_RSVP
		IPPROTO_GRE = 47, /* General Routing Encapsulation.  */
#define IPPROTO_GRE IPPROTO_GRE
		IPPROTO_ESP = 50, /* encapsulating security payload.  */
#define IPPROTO_ESP IPPROTO_ESP
		IPPROTO_AH = 51, /* authentication header.  */
#define IPPROTO_AH IPPROTO_AH
		IPPROTO_MTP = 92, /* Multicast Transport Protocol.  */
#define IPPROTO_MTP IPPROTO_MTP
		IPPROTO_BEETPH = 94, /* IP option pseudo header for BEET.  */
#define IPPROTO_BEETPH IPPROTO_BEETPH
		IPPROTO_ENCAP = 98, /* Encapsulation Header.  */
#define IPPROTO_ENCAP IPPROTO_ENCAP
		IPPROTO_PIM = 103, /* Protocol Independent Multicast.  */
#define IPPROTO_PIM IPPROTO_PIM
		IPPROTO_COMP = 108, /* Compression Header Protocol.  */
#define IPPROTO_COMP IPPROTO_COMP
		IPPROTO_SCTP = 132, /* Stream Control Transmission Protocol.  */
#define IPPROTO_SCTP IPPROTO_SCTP
		IPPROTO_UDPLITE = 136, /* UDP-Lite protocol.  */
#define IPPROTO_UDPLITE IPPROTO_UDPLITE
		IPPROTO_MPLS = 137, /* MPLS in IP.  */
#define IPPROTO_MPLS IPPROTO_MPLS
		IPPROTO_ETHERNET = 143, /* Ethernet-within-IPv6 Encapsulation.  */
#define IPPROTO_ETHERNET IPPROTO_ETHERNET
		IPPROTO_RAW = 255, /* Raw IP packets.  */
#define IPPROTO_RAW IPPROTO_RAW
		IPPROTO_MPTCP = 262, /* Multipath TCP connection.  */
#define IPPROTO_MPTCP IPPROTO_MPTCP
		IPPROTO_MAX
	};

	/* Type to represent a port.  */
	typedef uint16_t in_port_t;

	/* Standard well-known ports.  */
	enum
	{
		IPPORT_ECHO = 7,		/* Echo service.  */
		IPPORT_DISCARD = 9,		/* Discard transmissions service.  */
		IPPORT_SYSTAT = 11,		/* System status service.  */
		IPPORT_DAYTIME = 13,	/* Time of day service.  */
		IPPORT_NETSTAT = 15,	/* Network status service.  */
		IPPORT_FTP = 21,		/* File Transfer Protocol.  */
		IPPORT_TELNET = 23,		/* Telnet protocol.  */
		IPPORT_SMTP = 25,		/* Simple Mail Transfer Protocol.  */
		IPPORT_TIMESERVER = 37, /* Timeserver service.  */
		IPPORT_NAMESERVER = 42, /* Domain Name Service.  */
		IPPORT_WHOIS = 43,		/* Internet Whois service.  */
		IPPORT_MTP = 57,

		IPPORT_TFTP = 69, /* Trivial File Transfer Protocol.  */
		IPPORT_RJE = 77,
		IPPORT_FINGER = 79, /* Finger service.  */
		IPPORT_TTYLINK = 87,
		IPPORT_SUPDUP = 95, /* SUPDUP protocol.  */

		IPPORT_EXECSERVER = 512,  /* execd service.  */
		IPPORT_LOGINSERVER = 513, /* rlogind service.  */
		IPPORT_CMDSERVER = 514,
		IPPORT_EFSSERVER = 520,

		/* UDP ports.  */
		IPPORT_BIFFUDP = 512,
		IPPORT_WHOSERVER = 513,
		IPPORT_ROUTESERVER = 520,

		/* Ports less than this value are reserved for privileged processes.  */
		IPPORT_RESERVED = 1024,

		/* Ports greater this value are reserved for (non-privileged) servers.  */
		IPPORT_USERRESERVED = 5000
	};

/**
 * @brief Definitions of the bits in an Internet address integer.
 *
 * On subnets, host and network parts are found according to
 * the subnet mask, not these masks.
 *
 * @note these are in little endien (host bytes order)
 *
 */
#define IP_IS_CLASSA(a) ((((ip_addr_t)(a)) & 0x80000000) == 0)
#define IN_CLASSA_NET_MASK 0xff000000
#define IN_CLASSA_NSHIFT 24
#define IN_CLASSA_HOST_MASK (0xffffffff & ~IN_CLASSA_NET_MASK)
#define IN_CLASSA_MAX 128

#define IP_IS_CLASSB(a) ((((ip_addr_t)(a)) & 0xc0000000) == 0x80000000)
#define IN_CLASSB_NET_MASK 0xffff0000
#define IN_CLASSB_NSHIFT 16
#define IN_CLASSB_HOST_MASK (0xffffffff & ~IN_CLASSB_NET_MASK)
#define IN_CLASSB_MAX 65536

#define IP_IS_CLASSC(a) ((((ip_addr_t)(a)) & 0xe0000000) == 0xc0000000)
#define IN_CLASSC_NET_MASK 0xffffff00
#define IN_CLASSC_NSHIFT 8
#define IN_CLASSC_HOST_MASK (0xffffffff & ~IN_CLASSC_NET_MASK)

#define IP_IS_CLASSD(a) ((((ip_addr_t)(a)) & 0xf0000000) == 0xe0000000)
#define IP_IS_MULTICAST(a) IP_IS_CLASSD(a)
#define IN_MULTICAST_NET 0xe0000000

	//* 网络设备基本参数
#define ANOS_IPV4_ADDR_MAXLEN (4U)
#define ANOS_IPV6_ADDR_MAXLEN (16U)

	typedef void (*anos_func_ptr)(void *params);
	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSNET_H_PROTECT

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
