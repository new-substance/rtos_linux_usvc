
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

#ifndef _OLSR_PACKET
#define _OLSR_PACKET

#include "olsr_protocol.h"
#include "interfaces.h"
#include "mantissa.h"

// hello包中的邻居相关信息描述符
struct hello_neighbor
{
	// 该hello邻居的邻居类型
	uint8_t status;
	// 描述该hello造包节点与该hello邻居之间的链路状态
	uint8_t link;
	// 描述邻居节点的主地址ip
	union olsr_ip_addr main_address;
	// 描述该邻居节点与本地产生hello的结点相关联的接口ip地址
	union olsr_ip_addr address;
	struct hello_neighbor *next;
	olsr_linkcost cost;
	uint32_t linkquality[0];
};

struct hello_message
{
	// 20s
	olsr_reltime vtime;
	// 2s
	olsr_reltime htime;
	union olsr_ip_addr source_addr;
	uint16_t packet_seq_number;
	uint8_t hop_count;
	uint8_t ttl;
	uint8_t willingness;
	// hello消息中的邻居有关信息
	struct hello_neighbor *neighbors;
};

// 本地组tc包时用来存储tc包对端邻居地址相关的数据结构
struct tc_mpr_addr
{
	union olsr_ip_addr address;
	struct tc_mpr_addr *next;
	uint32_t linkquality[0];
};

// 本地组包发送tc包的格式(这和本地接收tc包逆序列化后的格式不一样,标准协议中是本地接收tc包逆序列化后的格式)
struct tc_message
{
	olsr_reltime vtime;
	// 为本地的olsr接口的主地址
	union olsr_ip_addr source_addr;
	// 为本地的olsr接口的主地址
	union olsr_ip_addr originator;
	// 该tc消息的序列号
	uint16_t packet_seq_number;
	// 该tc消息经过多少个节点,造包时给0
	uint8_t hop_count;
	// 该包的可跳数,给的是255
	uint8_t ttl;
	uint16_t ansn;
	// 根据olsr_cnf配置olsr_cnf->tc_redundancy的配置,可能会有三类邻居选择.
	// 1:将本地的对称邻居全网广播
	// 2:将本地的mprs和mpr节点全网广播
	// 3:仅将本地的mprs节点全网广播
	struct tc_mpr_addr *multipoint_relay_selector_address;
};

/*
 *MID messages - format:
 *
 *ADDR
 *ADDR
 *ADDR
 *.....
 */

struct mid_alias
{
	union olsr_ip_addr alias_addr;
	struct mid_alias *next;
};

struct mid_message
{
	olsr_reltime vtime;
	union olsr_ip_addr mid_origaddr; /* originator's address */
	uint8_t mid_hopcnt;				 /* number of hops to destination */
	uint8_t mid_ttl;				 /* ttl */
	uint16_t mid_seqno;				 /* sequence number */
	union olsr_ip_addr addr;		 /* main address */
	struct mid_alias *mid_addr;		 /* variable length */
};

struct unknown_message
{
	uint16_t seqno;
	union olsr_ip_addr originator;
	uint8_t type;
};

extern void olsr_free_hello_packet(struct hello_message *);

extern int olsr_build_hello_packet(struct hello_message *, struct interface_olsr *);

extern void olsr_free_tc_packet(struct tc_message *);

extern int olsr_build_tc_packet(struct tc_message *);

extern void olsr_free_mid_packet(struct mid_message *);

#endif /* _OLSR_PACKET */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
