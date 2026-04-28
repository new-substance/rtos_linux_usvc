
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org)
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in
 *   the documentation and/or other materials provided with the
 *   distribution.
 * * Neither the name of olsr.org, olsrd nor the names of its
 *   contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * Visit http://www.olsr.org for more information.
 *
 * If you find this software useful feel free to make a donation
 * to the project. For more information see the website or contact
 * the copyright holders.
 *
 */

#include "net_olsr.h"
#include "ipcalc.h"
// #include "log.h"
#include "olsr.h"
#include "net_os.h"
#include "link_set.h"
#include "lq_packet.h"

#include <stdlib.h>
#include <assert.h>
#include <limits.h>
#include "anosdef.h"
#include "udp_transceiver.h"
#include "parser.h"

#ifdef _WIN32
#define perror(x) WinSockPError(x)
void WinSockPError(const char *);
#endif /* _WIN32 */

struct deny_address_entry
{
	union olsr_ip_addr addr;
	struct deny_address_entry *next;
};

/* Packet transform functions */

struct ptf
{
	packet_transform_function function;
	struct ptf *next;
};

static struct ptf *ptf_list;

static struct deny_address_entry *deny_entries;

static const char *const deny_ipv4_defaults[] = {
	"0.0.0.0",
	"127.0.0.1",
	NULL};

static const char *const deny_ipv6_defaults[] = {
	"0::0",
	"0::1",
	NULL};

/*
 * Converts each invalid IP-address from string to network byte order
 * and adds it to the invalid list.
 *
 * TODO: rename function
 */
void init_net(void)
{
	const char *const *defaults = (olsr_cnf->ip_version == AF_INET) ? deny_ipv4_defaults : deny_ipv6_defaults;

	for (; *defaults != NULL; defaults++)
	{
		union olsr_ip_addr addr;
		if (inet_pton(olsr_cnf->ip_version, *defaults, &addr) <= 0)
		{
			fprintf(stderr, "Error converting fixed IP %s for deny rule!!\n\r", *defaults);
			continue;
		}
		olsr_add_invalid_address(&addr);
	}
}

/**
 * Create an outputbuffer for the given interface. This
 * function will allocate the needed storage according
 * to the MTU of the interface.
 *
 * @param ifp the interface to create a buffer for
 *
 * @return 0 on success, negative if a buffer already existed
 *  for the given interface
 */
// 给每个olsr接口创建输出缓冲区
int net_add_buffer(struct interface_olsr *ifp)
{
	/* Can the interfaces MTU actually change? If not, we can elimiate
	 * the "bufsize" field in "struct olsr_netbuf".
	 */
	if (ifp->netbuf.bufsize != ifp->int_mtu && ifp->netbuf.buff != NULL)
	{
		free(ifp->netbuf.buff);
		ifp->netbuf.buff = NULL;
	}

	if (ifp->netbuf.buff == NULL)
	{
		ifp->netbuf.buff = olsr_malloc(ifp->int_mtu, "add_netbuff");
		// ifp->netbuf.buff = pkt_buf_pool_alloc(PBUF_ALLOC_TRANSPORT, PBUF_TRANSPROT_MAX_LEN);
	}

	/* Fill struct */
	ifp->netbuf.bufsize = ifp->int_mtu;
	ifp->netbuf.maxsize = ifp->int_mtu - OLSR_HEADERSIZE;

	//  ifp->netbuf.bufsize = PBUF_TRANSPROT_MAX_LEN;
	//  ifp->netbuf.maxsize = PBUF_TRANSPROT_MAX_LEN - OLSR_HEADERSIZE;

	ifp->netbuf.pending = 0;
	ifp->netbuf.reserved = 0;

	return 0;
}

/**
 * Remove a outputbuffer. Frees the allocated memory.
 *
 * @param ifp the interface corresponding to the buffer
 * to remove
 *
 * @return 0 on success, negative if no buffer is found
 */
int net_remove_buffer(struct interface_olsr *ifp)
{
	/* Flush pending data */
	if (ifp->netbuf.pending)
		net_output(ifp);

	free(ifp->netbuf.buff);
	ifp->netbuf.buff = NULL;

	return 0;
}

/**
 * Reserve space in a outputbuffer. This should only be needed
 * in very special cases. This will decrease the reported size
 * of the buffer so that there is always <i>size</i> bytes
 * of data available in the buffer. To add data in the reserved
 * area one must use the net_outbuffer_push_reserved function.
 *
 * @param ifp the interface corresponding to the buffer
 * to reserve space on
 * @param size the number of bytes to reserve
 *
 * @return 0 on success, negative if there was not enough
 *  bytes to reserve
 */
int net_reserve_bufspace(struct interface_olsr *ifp, int size)
{
	if (size > ifp->netbuf.maxsize)
		return -1;

	ifp->netbuf.reserved = size;
	ifp->netbuf.maxsize -= size;

	return 0;
}

/**
 * Returns the number of bytes pending in the buffer. That
 * is the number of bytes added but not sent.
 *
 * @param ifp the interface corresponding to the buffer
 *
 * @return the number of bytes currently pending
 */
uint16_t
net_output_pending(const struct interface_olsr *ifp)
{
	return ifp->netbuf.pending;
}

/**
 * Add data to a buffer.
 *
 * @param ifp the interface corresponding to the buffer
 * @param data a pointer to the data to add
 * @param size the number of byte to copy from data
 *
 * @return -1 if no buffer was found, 0 if there was not
 *  enough room in buffer or the number of bytes added on
 *  success
 */
// 将数据指针data,大小为size的数据推送(copy)到相对应的olsr接口的输出缓冲区中
int net_outbuffer_push(struct interface_olsr *ifp, const void *data, const uint16_t size)
{
	if ((ifp->netbuf.pending + size) > ifp->netbuf.maxsize)
		return 0;

	memcpy(&ifp->netbuf.buff[ifp->netbuf.pending + OLSR_HEADERSIZE], data, size);
	ifp->netbuf.pending += size;

	return size;
}

int net_inbuffer_push(void *buf, const void *data, size_t len)
{
	memcpy(buf, data, len);

	return len;
}

/**
 * Add data to the reserved part of a buffer
 *
 * @param ifp the interface corresponding to the buffer
 * @param data a pointer to the data to add
 * @param size the number of byte to copy from data
 *
 * @return -1 if no buffer was found, 0 if there was not
 *  enough room in buffer or the number of bytes added on
 *  success
 */
int net_outbuffer_push_reserved(struct interface_olsr *ifp, const void *data, const uint16_t size)
{
	if ((ifp->netbuf.pending + size) > (ifp->netbuf.maxsize + ifp->netbuf.reserved))
		return 0;

	memcpy(&ifp->netbuf.buff[ifp->netbuf.pending + OLSR_HEADERSIZE], data, size);
	ifp->netbuf.pending += size;

	return size;
}

/**
 * Report the number of bytes currently available in the buffer
 * (not including possible reserved bytes)
 *
 * @param ifp the interface corresponding to the buffer
 *
 * @return the number of bytes available in the buffer or
 */
// 计算当前的olsr接口的输出缓冲区还剩余多少字节空间
int net_outbuffer_bytes_left(const struct interface_olsr *ifp)
{
	return ifp->netbuf.maxsize - ifp->netbuf.pending;
}

/**
 * Add a packet transform function. Theese are functions
 * called just prior to sending data in a buffer.
 *
 * @param f the function pointer
 *
 * @returns 1
 */
int add_ptf(packet_transform_function f)
{

	struct ptf *new_ptf;

	new_ptf = olsr_malloc(sizeof(struct ptf), "Add PTF");

	new_ptf->next = ptf_list;
	new_ptf->function = f;

	ptf_list = new_ptf;

	return 1;
}

/**
 * Remove a packet transform function
 *
 * @param f the function pointer
 *
 * @returns 1 if a functionpointer was removed
 *  0 if not
 */
int del_ptf(packet_transform_function f)
{
	struct ptf *prev = NULL;
	struct ptf *tmp_ptf = ptf_list;
	while (tmp_ptf)
	{
		if (tmp_ptf->function == f)
		{
			/* Remove entry */
			if (prev == NULL)
				ptf_list = tmp_ptf->next;
			else
				prev->next = tmp_ptf->next;
			free(tmp_ptf);
			return 1;
		}
		prev = tmp_ptf;
		tmp_ptf = tmp_ptf->next;
	}

	return 0;
}

/**
 *Sends a packet on a given interface.
 *
 *@param ifp the interface to send on.
 *
 *@return negative on error
 */

#define IEEE8023_NETDEV_SRC_IPV6_1 "2001:4567:1111:2000::9999"
// 这是以太网的输出
int net_output(struct interface_olsr *ifp)
{
	static anos_bool_t if_alloc_pcb_eth0 = ANOS_TRUE;
	static anos_bool_t if_alloc_pcb_eth1 = ANOS_TRUE;
	static anos_bool_t if_alloc_pcb_hybrid = ANOS_TRUE;

	static udp_pcb_t *olsr_Udp_Pcb_ptr_eth0;
	static udp_pcb_t *olsr_Udp_Pcb_ptr_eth1;
	static udp_pcb_t *olsr_Udp_Pcb_ptr_hybrid;

	struct sockaddrs_in *sin, *loc = NULL;
	struct sockaddrs_in6 *sin6, *loc6 = NULL;
	struct sockaddrs_in dst, src;
	struct sockaddrs_in6 dst6, src6;
	struct ptf *tmp_ptf_list;
	union olsr_packet *outmsg;
	// anos_netdevd_t *netdev_ptr;
	anos_pktd_t *rt_pbuf_ptr;
	uint8_t *rt_data_ptr;

	ip_addr_t src_ip;
	ip_addr_t dest_ip;
	ipv6_addr_t src_ip6, dest_ip6, test_src_ip6, test_dest_ip6;
	ipv6_addr_t *src_ip6_ptr;
	anos_netdevd_t *tmpCNetDevd_ptr;
	anos_netdevd_t *itNetDevd_ptr;

	int retval;

	if (!ifp->netbuf.pending)
		return 0;

	//+上olsr_packlen和+上olsr_seqno
	ifp->netbuf.pending += OLSR_HEADERSIZE;

	// 待发送数据字节数
	retval = ifp->netbuf.pending;

	// 将待发送的数据地址及类型赋给outmsg指针
	outmsg = (union olsr_packet *)ifp->netbuf.buff;

	// 这里用v4或者v6都行,因为在内存中都是同一块空间
	/* Add the Packet seqno */
	// 转为网络序并添加包的序列号
	outmsg->v4.olsr_seqno = anos_htons(ifp->olsr_seqnum++);
	/* Set the packetlength */
	// 转为网络序并添加包的长度
	outmsg->v4.olsr_packlen = anos_htons(ifp->netbuf.pending);

	if (olsr_cnf->ip_version == AF_INET)
	{
		/* IP version 4 */
		sin = (struct sockaddrs_in *)&ifp->int_broadaddr;
		loc = (struct sockaddrs_in *)&ifp->int_addr;

		/* Copy sin and loc */
		dst = *sin;
		sin = &dst;

		src = *loc;
		loc = &src;

		// memcpy(&src_ip, &loc->sin_addr.S_un, sizeof(uint32_t));
		// memcpy(&dest_ip, &sin->sin_addr.S_un, sizeof(uint32_t));

		if (sin->sin_port == 0)
			sin->sin_port = anos_htons(olsr_cnf->olsrport);
	}
	else
	{
		/* IP version 6 */
		sin6 = (struct sockaddrs_in6 *)&ifp->int6_broadaddr;
		loc6 = (struct sockaddrs_in6 *)&ifp->int6_addr;
		/* Copy sin */
		dst6 = *sin6;
		sin6 = &dst6;

		src6 = *loc6;
		loc6 = &src6;
	}

	/*
	 *Call possible packet transform functions registered by plugins
	 */
	for (tmp_ptf_list = ptf_list; tmp_ptf_list != NULL; tmp_ptf_list = tmp_ptf_list->next)
	{
		tmp_ptf_list->function(ifp->netbuf.buff, &ifp->netbuf.pending);
	}

	anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
	{
		if (strcmp(ifp->int_name, itNetDevd_ptr->m_devName) == 0)
		{
			memcpy(&src_ip6, &itNetDevd_ptr->m_in6Config.m_in6_addr, sizeof(struct in6_addr));
			memcpy(&dest_ip6, &ifp->int6_broadaddr.sin6_addr, sizeof(struct in6_addr));
		}
	}

	if (strcmp(ifp->int_name, g_eth0_nic_ptr->m_devName) == 0)
	{
		if (if_alloc_pcb_eth0 == ANOS_TRUE)
		{
			if_alloc_pcb_eth0 = ANOS_FALSE;
			olsr_Udp_Pcb_ptr_eth0 = Udp_Bind_Ipv6(&src_ip6, olsr_cnf->olsrport, test_olsr_input_v6, ANOS_NULL);
			Udp_Connect_Ipv6(olsr_Udp_Pcb_ptr_eth0, &dest_ip6, olsr_cnf->olsrport);
		}

		rt_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, retval);
		rt_data_ptr = rt_pbuf_ptr->m_appload_start_ptr;
		memcpy(rt_data_ptr, ifp->netbuf.buff, retval);
		Udp_Send(olsr_Udp_Pcb_ptr_eth0, rt_pbuf_ptr, 6);
		ifp->netbuf.pending = 0;

		/*
		 * if we've just transmitted a TC message, let Dijkstra use the current
		 * link qualities for the links to our neighbours
		 */

		lq_tc_pending = false;

		return retval;
	}
	else if (strcmp(ifp->int_name, g_hybrid_nic_ptr->m_devName) == 0)
	{
		if (if_alloc_pcb_hybrid == ANOS_TRUE)
		{
			if_alloc_pcb_hybrid = ANOS_FALSE;
			olsr_Udp_Pcb_ptr_hybrid = Udp_Bind_Ipv6(&src_ip6, olsr_cnf->olsrport, test_olsr_input_v6, ANOS_NULL);
			Udp_Connect_Ipv6(olsr_Udp_Pcb_ptr_hybrid, &dest_ip6, olsr_cnf->olsrport);
		}

		rt_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, retval);
		rt_data_ptr = rt_pbuf_ptr->m_appload_start_ptr;
		memcpy(rt_data_ptr, ifp->netbuf.buff, retval);
		Udp_Send(olsr_Udp_Pcb_ptr_hybrid, rt_pbuf_ptr, 6);
		ifp->netbuf.pending = 0;

		/*
		 * if we've just transmitted a TC message, let Dijkstra use the current
		 * link qualities for the links to our neighbours
		 */

		lq_tc_pending = false;

		return retval;
	}
	else if (strcmp(ifp->int_name, g_eth1_nic_ptr->m_devName) == 0)
	{
		if (if_alloc_pcb_eth1 == ANOS_TRUE)
		{
			if_alloc_pcb_eth1 = ANOS_FALSE;
			olsr_Udp_Pcb_ptr_eth1 = Udp_Bind_Ipv6(&src_ip6, olsr_cnf->olsrport, test_olsr_input_v6, ANOS_NULL);
			Udp_Connect_Ipv6(olsr_Udp_Pcb_ptr_eth1, &dest_ip6, olsr_cnf->olsrport);
		}

		rt_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, retval);
		rt_data_ptr = rt_pbuf_ptr->m_appload_start_ptr;
		memcpy(rt_data_ptr, ifp->netbuf.buff, retval);
		Udp_Send(olsr_Udp_Pcb_ptr_eth1, rt_pbuf_ptr, 6);
		ifp->netbuf.pending = 0;

		/*
		 * if we've just transmitted a TC message, let Dijkstra use the current
		 * link qualities for the links to our neighbours
		 */

		lq_tc_pending = false;

		return retval;
	}
}

// 这是无线的输出
int test_80211_net_output(struct interface_olsr *ifp)
{
	static anos_bool_t if_alloc_pcb = ANOS_TRUE;
	static udp_pcb_t *olsr_Udp_Pcb_ptr;
	struct sockaddrs_in *sin, *loc = NULL;
	struct sockaddrs_in6 *sin6, *loc6 = NULL;
	struct sockaddrs_in dst, src;
	struct sockaddrs_in6 dst6, src6;
	struct ptf *tmp_ptf_list;
	union olsr_packet *outmsg;
	// anos_netdevd_t *netdev_ptr;
	anos_pktd_t *rt_pbuf_ptr;
	uint8_t *rt_data_ptr;
	ipv6_addr_t *src_ip6_ptr;

	ip_addr_t src_ip;
	ip_addr_t dest_ip;
	ipv6_addr_t src_ip6, dest_ip6;

	int retval;

	if (!ifp->netbuf.pending)
		return 0;

	ifp->netbuf.pending += OLSR_HEADERSIZE;

	retval = ifp->netbuf.pending;

	outmsg = (union olsr_packet *)ifp->netbuf.buff;

	/* Add the Packet seqno */
	outmsg->v4.olsr_seqno = anos_htons(ifp->olsr_seqnum++);
	/* Set the packetlength */
	outmsg->v4.olsr_packlen = anos_htons(ifp->netbuf.pending);

	if (olsr_cnf->ip_version == AF_INET)
	{
		/* IP version 4 */
		sin = (struct sockaddrs_in *)&ifp->int_broadaddr;
		loc = (struct sockaddrs_in *)&ifp->int_addr;

		/* Copy sin and loc */
		dst = *sin;
		sin = &dst;

		src = *loc;
		loc = &src;

		// memcpy(&src_ip, &loc->sin_addr.S_un, sizeof(uint32_t));
		// memcpy(&dest_ip, &sin->sin_addr.S_un, sizeof(uint32_t));

		if (sin->sin_port == 0)
			sin->sin_port = anos_htons(olsr_cnf->olsrport);
	}
	else
	{
		/* IP version 6 */
		sin6 = (struct sockaddrs_in6 *)&ifp->int6_broadaddr;
		loc6 = (struct sockaddrs_in6 *)&ifp->int6_addr;
		/* Copy sin */
		dst6 = *sin6;
		sin6 = &dst6;

		src6 = *loc6;
		loc6 = &src6;
	}

	/*
	 *Call possible packet transform functions registered by plugins
	 */
	for (tmp_ptf_list = ptf_list; tmp_ptf_list != NULL; tmp_ptf_list = tmp_ptf_list->next)
	{
		tmp_ptf_list->function(ifp->netbuf.buff, &ifp->netbuf.pending);
	}

	// if (olsr_sendto(ifp->send_socket, ifp->netbuf.buff, ifp->netbuf.pending, MSG_DONTROUTE, (struct sockaddrs *)sin, sizeof(*sin)) <
	//     0) {
	//   perror("sendto(v4)");
	//   retval = -1;
	// }
	// netdev_for_each(netdev_ptr)
	// {
	//   if ((netdev_ptr->flags & NETDEV_TYPE_MASK) == NETDEV_TYPE_80211)
	//   {
	//     // memcpy(&src_ip, &netdev_ptr->ip_addr, sizeof(uint32_t));
	//     // memcpy(&dest_ip, &ifp->int_broadaddr.sin_addr, sizeof(uint32_t));
	//     ipv6_addr_copy(src_ip6, netdev_ptr->ipv6_addr);
	//     // ipv6_addr_copy(dest_ip6,ifp->int6_broadaddr.sin6_addr);
	//     memcpy(&dest_ip6, &ifp->int6_broadaddr.sin6_addr, sizeof(struct in6_addr));
	//   }
	//   // if((netdev_ptr->flags & NETDEV_TYPE_MASK) == NETDEV_TYPE_ETHERNET)
	//   // {
	//   //   // memcpy(&src_ip, &netdev_ptr->ip_addr, sizeof(uint32_t));
	//   //   // memcpy(&dest_ip, &ifp->int_broadaddr.sin_addr, sizeof(uint32_t));
	//   //   ipv6_addr_copy(src_ip6,netdev_ptr->ipv6_addr);
	//   //   // ipv6_addr_copy(dest_ip6,ifp->int6_broadaddr.sin6_addr);
	//   //   memcpy(&dest_ip6, &ifp->int6_broadaddr.sin6_addr, sizeof(struct in6_addr));
	//   // }
	// }

	if (if_alloc_pcb == ANOS_TRUE)
	{
		if_alloc_pcb = ANOS_FALSE;
		src_ip6_ptr = (ipv6_addr_t *)malloc(sizeof(ipv6_addr_t));
		olsr_Udp_Pcb_ptr = Udp_Bind_Ipv6(&src_ip6, olsr_cnf->olsrport, test_olsr_input_v6, src_ip6_ptr);
		Udp_Connect_Ipv6(olsr_Udp_Pcb_ptr, &dest_ip6, olsr_cnf->olsrport);
	}
	rt_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, retval);
	rt_data_ptr = rt_pbuf_ptr->m_appload_start_ptr;
	memcpy(rt_data_ptr, ifp->netbuf.buff, retval);
	Udp_Send(olsr_Udp_Pcb_ptr, rt_pbuf_ptr, 6);
	ifp->netbuf.pending = 0;

	/*
	 * if we've just transmitted a TC message, let Dijkstra use the current
	 * link qualities for the links to our neighbours
	 */

	lq_tc_pending = false;

	return retval;
}

/*
 * Adds the given IP-address to the invalid list.
 */
void olsr_add_invalid_address(const union olsr_ip_addr *adr)
{
	struct ipaddr_str buf;
	struct deny_address_entry *new_entry = olsr_malloc(sizeof(struct deny_address_entry), "Add deny address");

	new_entry->addr = *adr;
	new_entry->next = deny_entries;
	deny_entries = new_entry;
	OLSR_PRINTF(1, "Added %s to IP deny set\n\r", olsr_ip_to_string(&buf, &new_entry->addr));
}

bool olsr_validate_address(const union olsr_ip_addr *adr)
{
	const struct deny_address_entry *deny_entry;

	for (deny_entry = deny_entries; deny_entry != NULL; deny_entry = deny_entry->next)
	{
		if (ipequal(adr, &deny_entry->addr))
		{
			struct ipaddr_str buf;
			OLSR_PRINTF(1, "Validation of address %s failed!\n\r", olsr_ip_to_string(&buf, adr));
			return false;
		}
		if (deny_entry == (struct deny_address_entry *)&olsr_cnf->main_addr)
			break;
	}
	return true;
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
