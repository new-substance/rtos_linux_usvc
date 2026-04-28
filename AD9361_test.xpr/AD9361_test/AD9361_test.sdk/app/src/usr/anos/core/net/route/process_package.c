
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

#include "process_package.h"
#include "ipcalc.h"
#include "defs.h"
#include "lq_packet.h"
#include "hysteresis.h"
#include "two_hop_neighbor_table.h"
#include "tc_set.h"
#include "mpr_selector_set.h"
#include "mid_set.h"
#include "olsr.h"
#include "parser.h"
#include "duplicate_set.h"
#include "scheduler.h"
#include "net_olsr.h"
#include "lq_plugin.h"
// #include "log.h"

#include <stddef.h>

static void process_message_neighbors(struct neighbor_entry *, const struct hello_message *);

static void linking_this_2_entries(struct neighbor_entry *, struct neighbor_2_entry *, olsr_reltime);

static bool lookup_mpr_status(const struct hello_message *, const struct interface_olsr *);

/**
 *Processes an list of neighbors from an incoming HELLO message.
 *@param neighbor the neighbor who sent the message.
 *@param message the HELLO message
 *@return nada
 */
// 处理hello消息中邻居字段,在这个函数中相当于处理本节点的对称或者MPR类型的二跳邻居相关数据结构
static void
process_message_neighbors(struct neighbor_entry *neighbor, const struct hello_message *message)
{
	struct hello_neighbor *message_neighbors;

	// 遍历hello消息中的邻居字段链表,重复下面的操作:
	// 1.跳过hello消息中邻居链表中是本节点的邻居
	// 2.选出hello消息中邻居链表中是对称或者MPR邻居节点
	// 3.在该neighbor一跳邻居条目中的管理二跳邻居描述符链表中查找是否存在该对称或者MPR类型的二跳邻居
	// 4.如果存在,说明本地的相关邻居数据结构已经存在,只需要刷新该管理二跳邻居描述符节点的定时器
	// 5.如果不存在,先查看该二跳邻居是否存在于本地二跳邻居哈希表中,如果不存在,先创建二跳邻居条目并插入到本地二跳邻居哈希表中,并创建管理一跳 二跳邻居描述符数据结构
	// 如果该二跳邻居条目存在于本地二条邻居哈希表中,只需创建管理一跳 二跳邻居描述符数据结构
	for (message_neighbors = message->neighbors; message_neighbors != NULL; message_neighbors = message_neighbors->next)
	{
		union olsr_ip_addr *neigh_addr;
		struct neighbor_2_entry *two_hop_neighbor;

		/*
		 *check all interfaces
		 *so that we don't add ourselves to the
		 *2 hop list
		 *IMPORTANT!
		 */
		// 跳过hello邻居是本节点的hello邻居节点
		if (if_ifwithaddr(&message_neighbors->address) != NULL)
			continue;

		// /* Get the main address */
		// 查找主地址ip
		neigh_addr = mid_lookup_main_addr(&message_neighbors->address);

		if (neigh_addr != NULL)
		{
			// 没有主地址,则将接口地址赋过去
			message_neighbors->address = *neigh_addr;
		}

		// 若该hello邻居节点是对称邻居或者是MPR邻居,说明这个hello邻居节点是本节点的二跳对称邻居
		if (((message_neighbors->status == SYM_NEIGH) || (message_neighbors->status == MPR_NEIGH)))
		{
			struct neighbor_2_list_entry *two_hop_neighbor_yet = olsr_lookup_my_neighbors(neighbor, &message_neighbors->address);

			// 如果不等于空指针,则说明在该neighbor一跳邻居条目中的管理二跳邻居描述符链表中有该二跳邻居条目
			if (two_hop_neighbor_yet != NULL)
			{
				/* Updating the holding time for this neighbor */
				// 刷新该管理二跳邻居描述符的定时器

				// anos_set_timer(&two_hop_neighbor_yet->nbr2_list_timer, message->vtime / 10, OLSR_NBR2_LIST_JITTER, OLSR_TIMER_ONESHOT,
				//                olsr_expire_nbr2_list, two_hop_neighbor_yet, two_hop_neighbor_yet, e_twtim_ctype_olsrNeighbor2ListEntry, ANOS_NULL);
				anos_set_timer(&two_hop_neighbor_yet->nbr2_list_timer, message->vtime, OLSR_NBR2_LIST_JITTER, OLSR_TIMER_ONESHOT,
							   (anos_twtim_callback_fun_ptr_t)olsr_expire_nbr2_list, two_hop_neighbor_yet, two_hop_neighbor_yet, e_twtim_ctype_olsrNeighbor2ListEntry, ANOS_NULL);
				// LOCAL_PRINTF("WAR:process_package line 123---------\n\r");
				// 将该管理二跳邻居描述符的二跳邻居条目赋值给two_hop_neighbor,这个二跳邻居条目变量是后面的if语句中用到的,但现在暂时不用
				two_hop_neighbor = two_hop_neighbor_yet->neighbor_2;

				/*
				 * For link quality OLSR, reset the path link quality here.
				 * The path link quality will be calculated in the second pass, below.
				 * Keep the saved_path_link_quality for reference.
				 */
				// 暂时不用
				if (olsr_cnf->lq_level > 0)
				{
					/*
					 * loop through the one-hop neighbors that see this
					 * 'two_hop_neighbor'
					 */

					struct neighbor_list_entry *walker;

					for (walker = two_hop_neighbor->neighbor_2_nblist.next; walker != &two_hop_neighbor->neighbor_2_nblist;
						 walker = walker->next)
					{
						/*
						 * have we found the one-hop neighbor that sent the
						 * HELLO message that we're current processing?
						 */

						if (walker->neighbor == neighbor)
						{
							walker->path_linkcost = LINK_COST_BROKEN;
						}
					}
				}
			}
			// 等于空指针, 则说明在该neighbor一跳邻居条目中的管理二跳邻居描述符链表中没有该二跳邻居条目
			else
			{
				// 查找该邻居(hello包的发送节点)的邻居条目(相当于本节点的二跳邻居)是否在本地二跳邻居哈希表中
				two_hop_neighbor = olsr_lookup_two_hop_neighbor_table(&message_neighbors->address);
				// 不存在,则本地要创建一个这样的二跳邻居条目
				if (two_hop_neighbor == NULL)
				{
					changes_neighborhood = true;
					changes_topology = true;

					two_hop_neighbor = olsr_malloc(sizeof(struct neighbor_2_entry), "Process HELLO");

					// 初始化该二跳邻居条目的管理一跳邻居描述符节点
					two_hop_neighbor->neighbor_2_nblist.next = &two_hop_neighbor->neighbor_2_nblist;
					two_hop_neighbor->neighbor_2_nblist.prev = &two_hop_neighbor->neighbor_2_nblist;

					two_hop_neighbor->neighbor_2_pointer = 0;

					two_hop_neighbor->neighbor_2_addr = message_neighbors->address;

					// 填充好该二跳邻居条目后,插入到本地二跳邻居哈希表中
					olsr_insert_two_hop_neighbor_table(two_hop_neighbor);

					// 本地二跳邻居哈希表中不存在该二跳邻居条目,肯定更不会存在管理一跳 二跳邻居描述符,创建它们
					linking_this_2_entries(neighbor, two_hop_neighbor, message->vtime);
				}
				else
				{
					/*
					   linking to this two_hop_neighbor entry
					 */
					changes_neighborhood = true;
					changes_topology = true;

					// 不存在管理一跳 二跳邻居描述符,创建它们
					linking_this_2_entries(neighbor, two_hop_neighbor, message->vtime);
				}
			}
		}
	}

	/* Separate, second pass for link quality OLSR */
	/* Separate, second and third pass for link quality OLSR */

	// 暂时不用
	if (olsr_cnf->lq_level > 0)
	{
		olsr_linkcost first_hop_pathcost;
		struct link_entry *lnk = get_best_link_to_neighbor(&neighbor->neighbor_main_addr);

		if (!lnk)
			return;

		/* calculate first hop path quality */
		first_hop_pathcost = lnk->linkcost;
		/*
		 *  Second pass for link quality OLSR: calculate the best 2-hop
		 * path costs to all the 2-hop neighbors indicated in the
		 * HELLO message. Since the same 2-hop neighbor may be listed
		 * more than once in the same HELLO message (each at a possibly
		 * different quality) we want to select only the best one, not just
		 * the last one listed in the HELLO message.
		 */

		for (message_neighbors = message->neighbors; message_neighbors != NULL; message_neighbors = message_neighbors->next)
		{
			if (if_ifwithaddr(&message_neighbors->address) != NULL)
				continue;

			if (((message_neighbors->status == SYM_NEIGH) || (message_neighbors->status == MPR_NEIGH)))
			{
				struct neighbor_list_entry *walker;
				struct neighbor_2_entry *two_hop_neighbor;
				struct neighbor_2_list_entry *two_hop_neighbor_yet = olsr_lookup_my_neighbors(neighbor,
																							  &message_neighbors->address);

				if (!two_hop_neighbor_yet)
					continue;

				two_hop_neighbor = two_hop_neighbor_yet->neighbor_2;

				/*
				 *  loop through the one-hop neighbors that see this
				 * 'two_hop_neighbor'
				 */

				for (walker = two_hop_neighbor->neighbor_2_nblist.next; walker != &two_hop_neighbor->neighbor_2_nblist;
					 walker = walker->next)
				{
					/*
					 * have we found the one-hop neighbor that sent the
					 * HELLO message that we're current processing?
					 */

					if (walker->neighbor == neighbor)
					{
						olsr_linkcost new_second_hop_linkcost, new_path_linkcost;

						// the link cost between the 1-hop neighbour and the
						// 2-hop neighbour

						new_second_hop_linkcost = message_neighbors->cost;

						// the total cost for the route
						// "us --- 1-hop --- 2-hop"

						new_path_linkcost = first_hop_pathcost + new_second_hop_linkcost;

						// Only copy the link quality if it is better than what we have
						// for this 2-hop neighbor
						if (new_path_linkcost < walker->path_linkcost)
						{
							walker->second_hop_linkcost = new_second_hop_linkcost;
							walker->path_linkcost = new_path_linkcost;

							walker->saved_path_linkcost = new_path_linkcost;

							changes_neighborhood = true;
							changes_topology = true;
						}
					}
				}
			}
		}
	}
}

/**
 *Links a one-hop neighbor with a 2-hop neighbor.
 *
 *@param neighbor the 1-hop neighbor
 *@param two_hop_neighbor the 2-hop neighbor
 *@param vtime the validity time
 */
// 创建管理一跳 二跳邻居描述符,填充相应字段,并链接
static void
linking_this_2_entries(struct neighbor_entry *neighbor, struct neighbor_2_entry *two_hop_neighbor, olsr_reltime vtime)
{
	// 本地创建管理一跳邻居描述符
	struct neighbor_list_entry *list_of_1_neighbors = olsr_malloc(sizeof(struct neighbor_list_entry), "Link entries 1");
	// 本地创建管理二跳邻居描述符
	struct neighbor_2_list_entry *list_of_2_neighbors = olsr_malloc(sizeof(struct neighbor_2_list_entry), "Link entries 2");

	// 填充该管理一跳邻居描述符的一跳邻居条目字段
	list_of_1_neighbors->neighbor = neighbor;

	// 初始化该一跳邻居描述符的其他字段
	list_of_1_neighbors->path_linkcost = LINK_COST_BROKEN;
	list_of_1_neighbors->saved_path_linkcost = LINK_COST_BROKEN;
	list_of_1_neighbors->second_hop_linkcost = LINK_COST_BROKEN;

	/* Queue */
	// 将新创建的管理一跳邻居描述符链接到该二跳邻居条目的管理一跳邻居描述符链表中,头插
	two_hop_neighbor->neighbor_2_nblist.next->prev = list_of_1_neighbors;
	list_of_1_neighbors->next = two_hop_neighbor->neighbor_2_nblist.next;

	two_hop_neighbor->neighbor_2_nblist.next = list_of_1_neighbors;
	list_of_1_neighbors->prev = &two_hop_neighbor->neighbor_2_nblist;

	/*increment the pointer counter */
	two_hop_neighbor->neighbor_2_pointer++;

	// 填充该管理二跳邻居描述符的二跳邻居条目字段
	list_of_2_neighbors->neighbor_2 = two_hop_neighbor;
	// 填充该管理二跳邻居描述符的回指一跳邻居条目指针
	list_of_2_neighbors->nbr2_nbr = neighbor; /* XXX refcount */

	/* Queue */
	// 将新创建的管理二跳邻居描述符链接到该一跳邻居条目的管理二跳邻居描述符链表中
	neighbor->neighbor_2_list.next->prev = list_of_2_neighbors;
	list_of_2_neighbors->next = neighbor->neighbor_2_list.next;

	neighbor->neighbor_2_list.next = list_of_2_neighbors;
	list_of_2_neighbors->prev = &neighbor->neighbor_2_list;

	// anos_olsr_change_timer(&list_of_2_neighbors->nbr2_list_timer, vtime, OLSR_TIMER_ONESHOT);
	// anos_set_timer(&list_of_2_neighbors->nbr2_list_timer,vtime,0,OLSR_TIMER_ONESHOT);
}

/**
 * Check if a hello message states this node as a MPR.
 *
 * @param message the message to check
 * @param in_if the incoming interface
 *
 *@return 1 if we are selected as MPR 0 if not
 */
// 查找该hello包的源节点是否把本地节点选为MPR节点
static bool
lookup_mpr_status(const struct hello_message *message, const struct interface_olsr *in_if)
{
	struct hello_neighbor *neighbors;

	// 遍历hello包中的邻居链表
	for (neighbors = message->neighbors; neighbors; neighbors = neighbors->next)
	{
		// 找到该邻居链表中邻居节点是本地节点
		if (neighbors->link != UNSPEC_LINK && (olsr_cnf->ip_version == AF_INET
												   ? ip4equal(&neighbors->address.v4, &in_if->ip_addr.v4)
												   : ip6equal(&neighbors->address.v6, &in_if->int6_addr.sin6_addr)))
		{
			// 如果该邻居是对称且被标记为MPR邻居,则说明本地节点被该hello造包节点选为mpr
			if (neighbors->link == SYM_LINK && neighbors->status == MPR_NEIGH)
			{
				return true;
			}
			break;
		}
	}
	/* Not found */
	return false;
}

static int
deserialize_hello(struct hello_message *hello, const void *ser)
{
	const unsigned char *curr, *limit;
	uint8_t type;
	uint16_t size;
	struct ipaddr_str buf;

	memset(hello, 0, sizeof(*hello));

	curr = ser;
	// 读取hello包即ser的各个字段,填充hello消息
	pkt_get_u8(&curr, &type);
	if (type != HELLO_MESSAGE && type != LQ_HELLO_MESSAGE)
	{
		/* No need to do anything more */
		return 1;
	}
	pkt_get_reltime(&curr, &hello->vtime);
	pkt_get_u16(&curr, &size);
	pkt_get_ipaddress(&curr, &hello->source_addr);

	pkt_get_u8(&curr, &hello->ttl);
	pkt_get_u8(&curr, &hello->hop_count);
	pkt_get_u16(&curr, &hello->packet_seq_number);
	pkt_ignore_u16(&curr);

	pkt_get_reltime(&curr, &hello->htime);
	pkt_get_u8(&curr, &hello->willingness);

	hello->neighbors = NULL;

	limit = ((const unsigned char *)ser) + size;
	while (curr < limit)
	{
		const unsigned char *limit2 = curr;
		uint8_t link_code;
		uint16_t size2;

		pkt_get_u8(&curr, &link_code);
		pkt_ignore_u8(&curr);
		pkt_get_u16(&curr, &size2);

		limit2 += size2;
		// 确定收到的olsr包即ser包有几个hello包
		while (curr < limit2)
		{
			struct hello_neighbor *neigh = olsr_malloc_hello_neighbor("HELLO deserialization");
			pkt_get_ipaddress(&curr, &neigh->address);
			if (type == LQ_HELLO_MESSAGE)
			{
				olsr_deserialize_hello_lq_pair(&curr, neigh);
			}
			neigh->link = EXTRACT_LINK(link_code);
			neigh->status = EXTRACT_STATUS(link_code);

			// 将hello包中的邻居hello信息填充
			neigh->next = hello->neighbors;
			hello->neighbors = neigh;
		}
	}
	return 0;
}

// hello包输入处理函数
bool olsr_input_hello(union olsr_message *ser, struct interface_olsr *inif, union olsr_ip_addr *from)
{
	// 待填入的hello包
	struct hello_message hello;

	if (ser == NULL)
	{
		return false;
	}
	// 逆序列化,将序列化的发送出来的hello包,本地收到后逆序列化,即填写hello包
	if (deserialize_hello(&hello, ser) != 0)
	{
		return false;
	}
	olsr_hello_tap(&hello, inif, from);

	/* Do not forward hello messages */
	return false;
}

/**
 *Initializing the parser functions we are using
 */
void olsr_init_package_process(void)
{
	if (olsr_cnf->lq_level == 0)
	{
		olsr_parser_add_function(&olsr_input_hello, HELLO_MESSAGE);
		olsr_parser_add_function(&olsr_input_tc, TC_MESSAGE);
	}
	else
	{
		olsr_parser_add_function(&olsr_input_hello, LQ_HELLO_MESSAGE);
		olsr_parser_add_function(&olsr_input_tc, LQ_TC_MESSAGE);
	}

	olsr_parser_add_function(&olsr_input_mid, MID_MESSAGE);
	olsr_parser_add_function(&olsr_input_hna, HNA_MESSAGE);
}

// 已经填充的hello消息,in_if本地接收到的包的接口,收到包的源地址
void olsr_hello_tap(struct hello_message *message, struct interface_olsr *in_if, const union olsr_ip_addr *from_addr)
{
	struct neighbor_entry *neighbor;

	/*
	 * Update link status
	 */
	struct link_entry *lnk = update_link_entry(&in_if->ip_addr, from_addr, message, in_if);

	// 暂时不用
	if (olsr_cnf->lq_level > 0)
	{
		struct hello_neighbor *walker;
		/* just in case our neighbor has changed its HELLO interval */
		olsr_update_packet_loss_hello_int(lnk, message->htime);

		/* find the input interface in the list of neighbor interfaces */
		for (walker = message->neighbors; walker != NULL; walker = walker->next)
		{
			if (ipequal(&walker->address, &in_if->ip_addr))
			{
				/*
				 * memorize our neighbour's idea of the link quality, so that we
				 * know the link quality in both directions
				 */
				olsr_memorize_foreign_hello_lq(lnk, walker->link != UNSPEC_LINK ? walker : NULL);
				break;
			}
		}
		/* update packet loss for link quality calculation */
		olsr_received_hello_handler(lnk);
	}

	// 获取链路条目的邻居条目
	neighbor = lnk->neighbor;

	/*
	 * Hysteresis
	 */
	// 暂时不用
	if (olsr_cnf->use_hysteresis)
	{
		/* Update HELLO timeout */
		/* printf("MESSAGE HTIME: %f\n\r", message->htime); */
		olsr_update_hysteresis_hello(lnk, message->htime);
	}

	/* Check if we are chosen as MPR */
	// 确定该hello包的源节点是否把本地节点选为MPR
	if (lookup_mpr_status(message, in_if))
		/* source_addr is always the main addr of a node! */
		// 选了,即该hello包的源节点是本地节点的MPRS
		olsr_update_mprs_set(&message->source_addr, message->vtime);

	/* Check willingness */
	// 检查willingness,如果该hello消息的will改变,则更新链路条目中该邻居条目的will
	if (neighbor->willingness != message->willingness)
	{
		struct ipaddr_str buf;
		OLSR_PRINTF(1, "Willingness for %s changed from %d to %d - UPDATING\n\r", olsr_ip_to_string(&buf, &neighbor->neighbor_main_addr),
					neighbor->willingness, message->willingness);
		/*
		 *If willingness changed - recalculate
		 */
		neighbor->willingness = message->willingness;
		changes_neighborhood = true;
		changes_topology = true;
	}

	/* Don't register neighbors of neighbors that announces WILL_NEVER */
	if (neighbor->willingness != WILL_NEVER)
	{
		process_message_neighbors(neighbor, message);
	}

	/* Process changes immediately in case of MPR updates */
	// empty_olsr_input = true;

	// 每次本地收到hello包就调用该函数检查是否需要更新mpr节点和路由表
	olsr_process_changes(ANOS_NULL, ANOS_NULL);

	olsr_free_hello_packet(message);

	return;
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
