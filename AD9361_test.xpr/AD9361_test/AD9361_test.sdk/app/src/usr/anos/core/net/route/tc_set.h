
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org)
 * LSDB rewrite (c) 2007, Hannes Gredler (hannes@gredler.at)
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

#ifndef _OLSR_TOP_SET
#define _OLSR_TOP_SET

#include "defs.h"
#include "packet.h"
#include "common/avl.h"
#include "common/list.h"
#include "scheduler.h"
#include "anostwtim.h"

extern struct olsr_cookie_info *tc_edge_gc_timer_cookie;
extern struct olsr_cookie_info *tc_validity_timer_cookie;
extern struct olsr_cookie_info *tc_edge_mem_cookie;
extern struct olsr_cookie_info *tc_mem_cookie;
/*
 * This file holds the definitions for the link state database.
 * The lsdb consists of nodes and edges.
 * During input parsing all nodes and edges are extracted and synthesized.
 * The SPF calculation operates on these datasets.
 */

// 每个tc条目中的edge_tree(avl树中)中存储的tc节点的mpr节点以及他们之间的有向链路的数据结构,这个数据结构是有向的
// 这个数据结构你可以理解为以特定tc_entry的tc节点为中心的单跳拓扑结构
struct tc_edge_entry
{
	// 该节点存储在一个tc条目中的edge_tree中
	struct avl_node edge_node; /* edge_tree node in tc_entry */
	// 该tc链路的mpr节点的ip地址
	union olsr_ip_addr T_dest_addr; /* edge_node key */
	// 该tc_edge_entry的相反条目,
	struct tc_edge_entry *edge_inv; /* shortcut, used during SPF calculation */
	// 回指指针,指向哪一个tc条目,同一棵edge_tree中的每个tc_edge_entry的这个指针都指向同一个tc条目
	struct tc_entry *tc; /* backpointer to owning tc entry */
	olsr_linkcost cost;	 /* metric used for SPF calculation */
	uint16_t ansn;		 /* ansn of this edge, used for multipart msgs */
	uint32_t linkquality[0];
};

// 根据局部的edge_node从edge_tree树中返回完整的tc_edge_entry条目
AVLNODE2STRUCT(edge_tree2tc_edge, struct tc_edge_entry, edge_node);

// tc条目
struct tc_entry
{
	// tc条目的avl树结点
	struct avl_node vertex_node; // 以该tc节点的ip地址即addr为键值作为avl树结点存储在avl树中/* node keyed by ip address */
	// 该tc条目的ip地址,也作为键值存储在avl_node中
	union olsr_ip_addr addr; /* vertex_node key */
	// SPF(最短路径优先)算法的候选堆节点,以路径代价(path_etx)为键
	struct avl_node cand_tree_node; /* SPF candidate heap, node keyed by path_etx */
	// SPF 计算的路径代价
	olsr_linkcost path_cost; /* SPF calculated distance, cand_tree_node key */
	// SPF 计算结果的链表节点
	struct list_node path_list_node; /* SPF result list */
	// 一个tc节点存储与其的所有mpr们之间的链路条目存储在edge_tree中,
	// 一个tc条目即一个tc节点都会有一棵edge_tree树去存储这样的链路和mpr信息
	struct avl_tree edge_tree; /* subtree for edges */
	// 一个tc条目都会有一棵prefix_tree,用来不单单存储该tc节点的mpr节点们的地址,还有前缀长度,即存储的是olsr_ip_prefix地址类型(不仅有地址还有前缀长度),而非olsr_ip_addr类型(只有地址)
	// 用来存储该tc节点的rt_path即路由路径条目节点；edge_tree中的结点数量一定大于等于prefix_tree中的结点数量,因为是tc路径的不一定是路由路径
	struct avl_tree prefix_tree; /* subtree for prefixes */
	// 该tc条目的下一跳链路,因为链路存有邻居节点的信息
	// SPF 计算出的下一跳邻居链路
	struct link_entry *next_hop; /* SPF calculated link to the 1st hop neighbor */
	// 边(edge)垃圾回收定时器
	// anos_tw_taskd_t *edge_gc_timer; /* used for edge garbage collection */
	anos_twtim_t *edge_gc_timer;
	// TC 条目有效性定时器
	// anos_tw_taskd_t *validity_timer; /* tc validity time */
	anos_twtim_t *validity_timer;
	// 表示该tc条目一共存储了多少个节点数量(包含edge_tree和prefix_tree两棵子树的所有节点数量)
	// 引用计数,表示该条目被引用的次数
	uint32_t refcount; /* reference counter */
	// 表示该tc消息的新旧程度,以免重复处理相同的tc消息
	uint16_t msg_seq; /* sequence number of the tc message */
	uint8_t msg_hops; /* hopcount as per the tc message */
	uint8_t hops;	  /* SPF calculated hopcount */
	uint16_t ansn;	  /* ANSN number of the tc message */
	uint16_t ignored; /* how many TC messages ignored in a sequence
						 (kindof emergency brake) */
					  ///* 不可信的 TC(拓扑控制)消息的序列号 */
	uint16_t err_seq; /* sequence number of an unplausible TC */
	///* 是否出现错误(序列号/应答号不可信) */
	bool err_seq_valid; /* do we have an error (unplauible seq/ansn) */
	uint8_t timer_count;
};

struct srcdstaddr
{
	uint32_t srcaddr;
	uint32_t dstaddr;
	uint32_t countnum;
} __attribute__((packed));

/*
 * Garbage collection time for edges.
 * This is used for multipart messages.
 */
#define OLSR_TC_EDGE_GC_TIME (2 * 1000) /* milliseconds */
#define OLSR_TC_EDGE_GC_JITTER 5		/* percent */

#define OLSR_TC_VTIME_JITTER 5 /* percent */

// 根据tc条目中的vertex_node结点名称从tc avl树中返回该tc条目
AVLNODE2STRUCT(vertex_tree2tc, struct tc_entry, vertex_node);
// 根据tc条目中的cand_tree_node结点名称从cand_tree avl树中返回该tc条目
AVLNODE2STRUCT(cand_tree2tc, struct tc_entry, cand_tree_node);
LISTNODE2STRUCT(pathlist2tc, struct tc_entry, path_list_node);

/*
 * macros for traversing vertices, edges and prefixes in the link state database.
 * it is recommended to use this because it hides all the internal
 * datastructure from the callers.
 *
 * the loop prefetches the next node in order to not loose context if
 * for example the caller wants to delete the current entry.
 */
extern struct avl_tree test_tc_tree;
// 遍历tc树中所有的tc节点宏
#define OLSR_FOR_ALL_TEST_TC_ENTRIES(tc)                     \
	{                                                        \
		struct avl_node *tc_tree_node, *next_tc_tree_node;   \
		for (tc_tree_node = avl_walk_first(&test_tc_tree);   \
			 tc_tree_node; tc_tree_node = next_tc_tree_node) \
		{                                                    \
			next_tc_tree_node = avl_walk_next(tc_tree_node); \
			tc = vertex_tree2tc(tc_tree_node);
#define OLSR_FOR_ALL_TEST_TC_ENTRIES_END(tc) \
	}                                        \
	}

// 遍历tc树中所有的tc节点宏
#define OLSR_FOR_ALL_TC_ENTRIES(tc)                          \
	{                                                        \
		struct avl_node *tc_tree_node, *next_tc_tree_node;   \
		for (tc_tree_node = avl_walk_first(&tc_tree);        \
			 tc_tree_node; tc_tree_node = next_tc_tree_node) \
		{                                                    \
			next_tc_tree_node = avl_walk_next(tc_tree_node); \
			tc = vertex_tree2tc(tc_tree_node);
#define OLSR_FOR_ALL_TC_ENTRIES_END(tc) \
	}                                   \
	}

#define OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)            \
	{                                                        \
		struct avl_node *tc_edge_node, *next_tc_edge_node;   \
		for (tc_edge_node = avl_walk_first(&tc->edge_tree);  \
			 tc_edge_node; tc_edge_node = next_tc_edge_node) \
		{                                                    \
			next_tc_edge_node = avl_walk_next(tc_edge_node); \
			tc_edge = edge_tree2tc_edge(tc_edge_node);
#define OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge) \
	}                                                 \
	}

#define OLSR_FOR_ALL_PREFIX_ENTRIES(tc, rtp)              \
	{                                                     \
		struct avl_node *rtp_node, *next_rtp_node;        \
		for (rtp_node = avl_walk_first(&tc->prefix_tree); \
			 rtp_node; rtp_node = next_rtp_node)          \
		{                                                 \
			next_rtp_node = avl_walk_next(rtp_node);      \
			rtp = rtp_prefix_tree2rtp(rtp_node);
#define OLSR_FOR_ALL_PREFIX_ENTRIES_END(tc, rtp) \
	}                                            \
	}

extern struct avl_tree tc_tree;
extern struct tc_entry *tc_myself;

extern void olsr_init_tc(void);
extern void olsr_delete_all_tc_entries(void);
extern void olsr_change_myself_tc(void);
#ifndef NODEBUG
extern void olsr_print_tc_table(void);
#else
#define olsr_print_tc_table() \
	do                        \
	{                         \
	} while (0)
#endif
extern void olsr_time_out_tc_set(void);

/* tc msg input parser */
extern bool olsr_input_tc(union olsr_message *, struct interface_olsr *, union olsr_ip_addr *from);

/* tc_entry manipulation */
extern struct tc_entry *olsr_lookup_tc_entry(union olsr_ip_addr *);
extern struct tc_entry *olsr_locate_tc_entry(union olsr_ip_addr *);
extern void olsr_lock_tc_entry(struct tc_entry *);
extern void olsr_unlock_tc_entry(struct tc_entry *);

/* tc_edge_entry manipulation */
extern bool olsr_delete_outdated_tc_edges(struct tc_entry *);
extern char *olsr_tc_edge_to_string(struct tc_edge_entry *);
extern struct tc_edge_entry *olsr_lookup_tc_edge(struct tc_entry *, union olsr_ip_addr *);
extern struct tc_edge_entry *olsr_add_tc_edge_entry(struct tc_entry *, union olsr_ip_addr *, uint16_t);
extern void olsr_delete_tc_entry(struct tc_entry *);
extern void olsr_delete_tc_edge_entry(struct tc_edge_entry *);
extern bool olsr_calc_tc_edge_entry_etx(struct tc_edge_entry *);
extern void nos_set_tc_edge_timer(struct tc_edge_entry *, unsigned int);
// static bool olsr_etx_significant_change(float, float);

#endif /* _OLSR_TOP_SET */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
