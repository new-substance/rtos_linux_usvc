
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

#include "parser.h"
#include "ipcalc.h"
#include "defs.h"
#include "process_package.h"
#include "mantissa.h"
#include "hysteresis.h"
#include "duplicate_set.h"
#include "mid_set.h"
#include "olsr.h"
#include "rebuild_packet.h"
#include "net_os.h"
// #include "log.h"
#include "net_olsr.h"
#include "duplicate_handler.h"
#include "anosdef.h"
#include "anospktd.h"
// #include "interfacenet.h"

#ifdef _WIN32
#undef EWOULDBLOCK
#define EWOULDBLOCK WSAEWOULDBLOCK
#undef errno
#define errno WSAGetLastError()
char *StrError(unsigned int ErrNo);
#undef strerror
#define strerror(x) StrError(x)
#endif /* _WIN32 */

/* Sven-Ola: On very slow devices used in huge networks
 * the amount of lq_tc messages is so high, that the
 * recv() loop never ends. This is a small hack to end
 * the loop in this cases
 */

unsigned int cpu_overload_exit = 0;

struct parse_function_entry *parse_functions;
// 预处理函数头指针,指向当前最头部的结点
struct preprocessor_function_entry *preprocessor_functions;
struct packetparser_function_entry *packetparser_functions;

static uint32_t inbuf_aligned[MAXMESSAGESIZE / sizeof(uint32_t) + 1];
static char *inbuf = (char *)inbuf_aligned;

/**
 *Initialize the parser.
 *
 *@return nada
 */
void olsr_init_parser(void)
{
	OLSR_PRINTF(3, "Initializing parser...\n\r");

	/* Initialize the packet functions */
	olsr_init_package_process();
}

void olsr_destroy_parser(void)
{
	struct parse_function_entry *pe, *pe_next;
	struct preprocessor_function_entry *ppe, *ppe_next;
	struct packetparser_function_entry *pae, *pae_next;

	for (pe = parse_functions; pe; pe = pe_next)
	{
		pe_next = pe->next;
		free(pe);
	}
	for (ppe = preprocessor_functions; ppe; ppe = ppe_next)
	{
		ppe_next = ppe->next;
		free(ppe);
	}
	for (pae = packetparser_functions; pae; pae = pae_next)
	{
		pae_next = pae->next;
		free(pae);
	}
}

// 将各种olsr包的输入处理函数加入处理函数链表中
void olsr_parser_add_function(parse_function *function, uint32_t type)
{
	struct parse_function_entry *new_entry;

	OLSR_PRINTF(3, "Parser: registering event for type %d\n\r", type);

	new_entry = olsr_malloc(sizeof(struct parse_function_entry), "Register parse function");

	new_entry->function = function;
	new_entry->type = type;

	/* Queue */
	// 输入处理函数链表,相当于队列,parse_functions在这里就是存储队尾的处理函数成员,当下一个add进来的时候,相当于头插
	new_entry->next = parse_functions;
	parse_functions = new_entry;

	OLSR_PRINTF(3, "Register parse function: Added function for type %d\n\r", type);
}

int olsr_parser_remove_function(parse_function *function, uint32_t type)
{
	struct parse_function_entry *entry, *prev;

	entry = parse_functions;
	prev = NULL;

	while (entry)
	{
		if ((entry->function == function) && (entry->type == type))
		{
			if (entry == parse_functions)
			{
				parse_functions = entry->next;
			}
			else
			{
				prev->next = entry->next;
			}
			free(entry);
			return 1;
		}

		prev = entry;
		entry = entry->next;
	}

	return 0;
}

// 预处理函数链表添加函数,暂时没用到
void olsr_preprocessor_add_function(preprocessor_function *function)
{
	struct preprocessor_function_entry *new_entry;

	OLSR_PRINTF(3, "Parser: registering preprocessor\n\r");

	// alloc待添加的处理函数描述符指针
	new_entry = olsr_malloc(sizeof(struct preprocessor_function_entry), "Register preprocessor function");
	// 填充预处理函数描述符指针
	new_entry->function = function;

	/* Queue */
	// 头插,每次新加入的函数条目都会成为新的头部,最后的结点的next为nullptr
	new_entry->next = preprocessor_functions;
	preprocessor_functions = new_entry;

	OLSR_PRINTF(3, "Registered preprocessor function\n\r");
}

// 预处理函数链表删除函数,暂时没用到
int olsr_preprocessor_remove_function(preprocessor_function *function)
{
	struct preprocessor_function_entry *entry, *prev;

	entry = preprocessor_functions;
	prev = NULL;

	while (entry)
	{
		if (entry->function == function)
		{
			if (entry == preprocessor_functions)
			{
				preprocessor_functions = entry->next;
			}
			else
			{
				prev->next = entry->next;
			}
			free(entry);
			return 1;
		}

		prev = entry;
		entry = entry->next;
	}

	return 0;
}

// 预处理函数链表删除函数,暂时没用到
void olsr_packetparser_add_function(packetparser_function *function)
{
	struct packetparser_function_entry *new_entry;

	OLSR_PRINTF(3, "Parser: registering packetparser\n\r");

	new_entry = olsr_malloc(sizeof(struct packetparser_function_entry), "Register packetparser function");

	new_entry->function = function;

	/* Queue */
	new_entry->next = packetparser_functions;
	packetparser_functions = new_entry;

	OLSR_PRINTF(3, "Registered packetparser  function\n\r");
}

int olsr_packetparser_remove_function(packetparser_function *function)
{
	struct packetparser_function_entry *entry, *prev;

	entry = packetparser_functions;
	prev = NULL;

	while (entry)
	{
		if (entry->function == function)
		{
			if (entry == packetparser_functions)
			{
				packetparser_functions = entry->next;
			}
			else
			{
				prev->next = entry->next;
			}
			free(entry);
			return 1;
		}

		prev = entry;
		entry = entry->next;
	}

	return 0;
}

/**
 *Process a newly received OLSR packet. Checks the type
 *and to the neccessary convertions and call the
 *corresponding functions to handle the information.
 *@param olsr6 the olsr6 struct containing the message
 *@param size the size of the message
 *@param in_if the incoming interface
 *@param from_addr the sockaddrs struct describing the sender
 */

void parse_packet(struct olsr6 *olsr6, int size, struct interface_olsr *in_if, union olsr_ip_addr *from_addr)
{
	union olsr_message *m = (union olsr_message *)olsr6->olsr_msg;
	uint32_t count;
	uint32_t msgsize;
	uint16_t seqno;
	struct parse_function_entry *entry;
	struct packetparser_function_entry *packetparser;

	count = size - ((char *)m - (char *)olsr6); // 纯olsrmsg长度(注意:一个olsr包可能会有多个纯olsrmsg部分),去了包序列和包长度字段共4字节

	/* minimum packet size is 4 */
	// 如果只有olsr包长度和序列号即没有包内容,丢弃不处理
	if (count < 4)
		return;

	if (anos_ntohs(olsr6->olsr_packlen) != (uint16_t)size)
	{
		struct ipaddr_str buf;
		OLSR_PRINTF(1, "Size error detected in received packet.\nReceived %d, in packet %d\n\r", size, anos_ntohs(olsr6->olsr_packlen));

		// olsr_syslog(OLSR_LOG_ERR, " packet length error in  packet received from %s!", olsr_ip_to_string(&buf, from_addr));
		return;
	}

	// translate sequence number to host order
	// 将olsr6包的网络字节序的序列号转化为主机字节序存储
	olsr6->olsr_seqno = anos_ntohs(olsr6->olsr_seqno);

	// call packetparser
	// 获取包处理函数链表头
	packetparser = packetparser_functions;
	while (packetparser)
	{
		// 包处理函数链表中的每个函数条目节点对olsr6包进行包处理
		packetparser->function(olsr6, in_if, from_addr);
		packetparser = packetparser->next;
	}

	// printf("Message from %s\n\r\n\r", olsr_ip_to_string(&buf, from_addr));

	/*
	 * Hysteresis update - for every olsr6 package
	 */
	// 目前没有开启这个
	if (olsr_cnf->use_hysteresis)
	{
		if (olsr_cnf->ip_version == AF_INET)
		{
			/* IPv4 */
			update_hysteresis_incoming(from_addr, in_if, olsr6->olsr_seqno);
		}
		else
		{
			/* IPv6 */
			update_hysteresis_incoming(from_addr, in_if, olsr6->olsr_seqno);
		}
	}

	// 第二个;后表示跳到olsr6包的下一个纯msg部分
	for (; count > 0; m = (union olsr_message *)((char *)m + (msgsize)))
	{
		bool forward = true;
		bool validated;

		/* minimum message size is 8 + ipsize */
		if (count < 8 + olsr_cnf->ipsize)
			break;

		if (olsr_cnf->ip_version == AF_INET)
		{
			msgsize = anos_ntohs(m->v4.olsr_msgsize);
			seqno = anos_ntohs(m->v4.seqno);
		}
		else
		{
			msgsize = anos_ntohs(m->v6.olsr_msgsize);
			seqno = anos_ntohs(m->v6.seqno);
		}

		/* sanity check for msgsize */
		// 检查olsrmsg中的宝大小字段是否合法
		if (msgsize < 8 + olsr_cnf->ipsize)
		{
			struct ipaddr_str buf;
			union olsr_ip_addr *msgorig = (union olsr_ip_addr *)&m->v6.originator;
			OLSR_PRINTF(1, "Error, olsr6 message from %s (type %d) is to small (%d bytes)"
						   ", ignoring all further content of the packet\n\r",
						olsr_ip_to_string(&buf, msgorig), m->v6.olsr_msgtype, msgsize);
			// olsr_syslog(OLSR_LOG_ERR, "Error, OLSR message from %s (type %d) is too small (%d bytes)"
			//     ", ignoring all further content of the packet\n\r",
			//     olsr_ip_to_string(&buf, msgorig), m->v4.olsr_msgtype, msgsize);
			break;
		}

		// 检查olsrmsg是否是4字节对齐
		if ((msgsize % 4) != 0)
		{
			struct ipaddr_str buf;
			union olsr_ip_addr *msgorig = (union olsr_ip_addr *)&m->v6.originator;
			OLSR_PRINTF(1, "Error, OLSR message from %s (type %d) must be"
						   " longword aligned, but has a length of %d bytes\n\r",
						olsr_ip_to_string(&buf, msgorig), m->v6.olsr_msgtype, msgsize);
			// olsr_syslog(OLSR_LOG_ERR, "Error, OLSR message from %s (type %d) must be"
			//     " longword aligned, but has a length of %d bytes",
			//     olsr_ip_to_string(&buf, msgorig), m->v4.olsr_msgtype, msgsize);
			break;
		}

		// 检查olsrmsg的包大小字段是否合法,如果大于实际算出来的大小count,则不合法
		if (msgsize > count)
		{
			struct ipaddr_str buf;
			union olsr_ip_addr *msgorig = (union olsr_ip_addr *)&m->v6.originator;
			OLSR_PRINTF(1, "Error, OLSR message from %s (type %d) says"
						   " length=%d, but only %d bytes left\n\r",
						olsr_ip_to_string(&buf, msgorig), m->v6.olsr_msgtype, msgsize, count);
			// olsr_syslog(OLSR_LOG_ERR, "Error, OLSR message from %s (type %d) says"
			//     " length=%d, but only %d bytes left",
			//     olsr_ip_to_string(&buf, msgorig), m->v4.olsr_msgtype, msgsize, count);
			break;
		}

		// 检查完该纯olsrmsg部分,减去该部分
		count -= msgsize;

		/*RFC 3626 section 3.4:
		 *  2    If the time to live of the message is less than or equal to
		 *  '0' (zero), or if the message was sent by the receiving node
		 *  (i.e., the Originator Address of the message is the main
		 *  address of the receiving node): the message MUST silently be
		 *  dropped.
		 */

		/* Should be the same for IPv4 and IPv6 */
		validated = olsr_validate_address((union olsr_ip_addr *)&m->v6.originator);
		if (ipequal((union olsr_ip_addr *)&m->v6.originator, &olsr_cnf->main_addr) || !validated)
		{
#ifdef DEBUG
			struct ipaddr_str buf;
			OLSR_PRINTF(3, "Not processing message originating from %s!\n\r",
						olsr_ip_to_string(&buf, (union olsr_ip_addr *)&m->v4.originator));
#endif /* DEBUG */
#ifndef NO_DUPLICATE_DETECTION_HANDLER
			if (validated)
			{
				olsr_test_originator_collision(m->v6.olsr_msgtype, seqno);
			}
#endif /* NO_DUPLICATE_DETECTION_HANDLER */
			continue;
		}

		// 找到输入处理函数链表头
		entry = parse_functions; // 进olsr输入处理函数
		while (entry)
		{
			/* Should be the same for IPv4 and IPv6 */

			/* Promiscuous or exact match */
			// 将本地输入处理函数链表中的函数类型与收到的olsr消息的类型相匹配,即相应类型的olsr包送到相应的处理函数处理
			if ((entry->type == PROMISCUOUS) || (entry->type == m->v6.olsr_msgtype))
			{
				if (!entry->function(m, in_if, from_addr))
					forward = false;
			}
			entry = entry->next;
		}

		if (forward)
		{
			olsr_forward_message(m, in_if, from_addr);
		}
	} /* for olsr_msg */
}

void test_olsr_input_v6(anos_pktd_t *f_pbuf_ptr, ipv6_addr_t *f_src_addr_ptr)
{
	struct interface_olsr *olsr_in_if;
	union olsr_ip_addr from_addr;
	struct preprocessor_function_entry *entry;
	char *packet;
	int fd;
	ipv6_addr_t ip_addr_from;
	ipv6_hdr_t *ip_hdr_ptr;

	udp_hdr_t *udp_hdr_ptr;

	if (__anos_unlikely(f_pbuf_ptr == ANOS_NULL))
	{
		return;
	}

	if (f_pbuf_ptr == ANOS_NULL || f_src_addr_ptr == ANOS_NULL)
	{
		LOCAL_PRINTF("ERR:test_olsr_input_v6:f_pbuf_ptr is nullptr.\n\r");
		return;
	}

	olsr_in_if = olsr_trans_ifs(f_pbuf_ptr);

	memcpy(&from_addr.v6, f_src_addr_ptr, sizeof(struct in6_addr));

	int cc = 1;
	inbuf = (char *)f_pbuf_ptr;

	// 进行预处理函数,目前没有使用
	entry = preprocessor_functions;

	packet = &inbuf[0];

	while (entry)
	{
		packet = entry->function(packet, olsr_in_if, &from_addr, &cc);
		// discard package ?
		if (packet == NULL)
		{
			return;
		}
		entry = entry->next;
	}
	// 进行预处理函数,目前没有使用
	/*
	 * &from - sender
	 * &inbuf.olsr
	 * cc - bytes read
	 */

	// 处理函数:from_addr为接收到的olsr包的源地址,olsr_in_if为本地节点收到olsr包的interface
	parse_packet(f_pbuf_ptr->m_appload_start_ptr, f_pbuf_ptr->m_apploadLen, olsr_in_if, &from_addr);

	// 每当处理完一种类型的olsr包,就调用函数检查是否需要更新mpr和路由表
	olsr_process_changes(ANOS_NULL, ANOS_NULL);
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
