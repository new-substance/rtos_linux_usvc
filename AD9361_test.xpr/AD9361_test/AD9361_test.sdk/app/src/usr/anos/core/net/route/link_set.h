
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

/*
 * Link sensing database for the OLSR routing daemon
 */

#ifndef _LINK_SET_H
#define _LINK_SET_H

#include "lq_plugin.h"
#include "packet.h"
#include "common/list.h"
#include "mantissa.h"

#include "anostime.h"
// #include "../../anostime.h"

#define MID_ALIAS_HACK_VTIME 10.0

#define LINK_LOSS_MULTIPLIER (1 << 16)

// 描述一条链路的相关信息
struct link_entry
{
	// 本地接口地址:interface_olsr inter的ip_addr
	union olsr_ip_addr local_iface_addr;
	// 远端接口地址
	union olsr_ip_addr neighbor_iface_addr;
	// 指向本地存储的链路条目中本地端的链路接口描述符
	const struct interface_olsr *inter;
	char *if_name;

	// 该链路条目的定时器
	// anos_tw_taskd_t *link_timer;
	anos_twtim_t *link_timer;
	// 该链路条目的对称链路定时器
	// anos_tw_taskd_t *link_sym_timer;
	anos_twtim_t *link_sym_timer;

	// 绝对时间:表示该链路非对称状态到期时间
	uint32_t ASYM_time;
	olsr_reltime vtime;
	// 一条链路条目就相当于一个邻居信息,所以会存有邻居条目的指针
	struct neighbor_entry *neighbor;
	// 描述该链路在收到hello包时,之前描述这条链路的状态
	uint8_t prev_status;

	/*
	 * Hysteresis
	 */
	float L_link_quality;
	int L_link_pending;
	// 链路的丢失状态到期时间
	uint32_t L_LOST_LINK_time;
	// anos_tw_taskd_t *link_hello_timer; /* When we should receive a new HELLO */
	anos_twtim_t *link_hello_timer;
	olsr_reltime last_htime;
	bool olsr_seqno_valid;
	uint16_t olsr_seqno;

	/*
	 * packet loss
	 */
	olsr_reltime loss_helloint;

	// anos_tw_taskd_t *link_loss_timer;
	// anos_tw_taskd_t *link_loss_timer;
	anos_twtim_t *link_loss_timer;

	/* user defined multiplies for link quality, multiplied with 65536 */
	uint32_t loss_link_multiplier;

	/* cost of this link */
	olsr_linkcost linkcost;

	struct list_node link_list; /* double linked list of all link entries */
	uint32_t linkquality[0];
	uint8_t timer_count;
};

/* inline to recast from link_list back to link_entry */
LISTNODE2STRUCT(list2link, struct link_entry, link_list);

#define OLSR_LINK_JITTER 5		 /* percent */
#define OLSR_LINK_HELLO_JITTER 0 /* percent jitter */
#define OLSR_LINK_SYM_JITTER 0	 /* percent jitter */
#define OLSR_LINK_LOSS_JITTER 0	 /* percent jitter */

/* deletion safe macro for link entry traversal */
///* 链表条目遍历的安全删除宏 */
// 遍历本地link_entry条目链表,并通过list2link即通过结构体局部链表节点返回整体结构体信息,这里返回的就是每个link_node所在的link_entry结构体条目
#define OLSR_FOR_ALL_LINK_ENTRIES(link)                                \
	{                                                                  \
		struct list_node *link_head_node, *link_node, *next_link_node; \
		link_head_node = &link_entry_head;                             \
		for (link_node = link_head_node->next;                         \
			 link_node != link_head_node; link_node = next_link_node)  \
		{                                                              \
			next_link_node = link_node->next;                          \
			link = list2link(link_node);
#define OLSR_FOR_ALL_LINK_ENTRIES_END(link) \
	}                                       \
	}

/* Externals */
extern struct list_node link_entry_head;
extern bool link_changes;

/* Function prototypes */

void anos_set_link_timer(struct link_entry *, unsigned int);
void olsr_init_link_set(void);
void olsr_reset_all_links(void);
void olsr_delete_link_entry_by_ip(const union olsr_ip_addr *);
void olsr_expire_link_hello_timer(anos_twtim_t *f_thisOlsrTimerd_ptr, void *);
void signal_link_changes(bool); /* XXX ugly */

struct link_entry *get_best_link_to_neighbor(const union olsr_ip_addr *);
struct link_entry *lookup_link_entry(const union olsr_ip_addr *, const union olsr_ip_addr *remote_main, const struct interface_olsr *);
struct link_entry *update_link_entry(const union olsr_ip_addr *, const union olsr_ip_addr *, const struct hello_message *,
									 const struct interface_olsr *);

int check_neighbor_link(const union olsr_ip_addr *);
int replace_neighbor_link_set(const struct neighbor_entry *, struct neighbor_entry *);
int lookup_link_status(const struct link_entry *);
void olsr_update_packet_loss_hello_int(struct link_entry *, olsr_reltime);
void olsr_received_hello_handler(struct link_entry *entry);
#ifndef NODEBUG
void olsr_print_link_set(void);
#else
#define olsr_print_link_set() \
	do                        \
	{                         \
	} while (0)
#endif

#endif /* _LINK_SET_H */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
