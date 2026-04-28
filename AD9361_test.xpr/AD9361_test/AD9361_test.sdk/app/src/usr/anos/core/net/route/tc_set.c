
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

#include "tc_set.h"
#include "ipcalc.h"
#include "mid_set.h"
#include "link_set.h"
#include "olsr.h"
#include "scheduler.h"
#include "olsr_spf.h"
#include "common/avl.h"
#include "lq_packet.h"
#include "net_olsr.h"
#include "lq_plugin.h"
#include "olsr_cookie.h"
#include "duplicate_set.h"
#include "interfacenet.h"
#include "anos_usrcfg.h"
#include <assert.h>
// #include <unistd.h>
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

/* Root of the link state database */
// tc树的全局变量,描述一棵tc树
struct avl_tree tc_tree;
struct tc_entry *tc_myself; /* Shortcut to ourselves */

/* Some cookies for stats keeping */
struct olsr_cookie_info *tc_edge_gc_timer_cookie = NULL;
struct olsr_cookie_info *tc_validity_timer_cookie = NULL;
struct olsr_cookie_info *tc_edge_mem_cookie = NULL;
struct olsr_cookie_info *tc_mem_cookie = NULL;

/*
 * Sven-Ola 2007-Dec: These four constants include an assumption
 * on how long a typical olsrd mesh memorizes (TC) messages in the
 * RAM of all nodes and how many neighbour changes between TC msgs.
 * In Berlin, we encounter hop values up to 70 which means that
 * messages may live up to ~15 minutes cycling between nodes and
 * obviously breaking out of the timeout_dup() jail. It may be more
 * correct to dynamically adapt those constants, e.g. by using the
 * max hop number (denotes size-of-mesh) in some form or maybe
 * a factor indicating how many (old) versions of olsrd are on.
 */

/* Value window for ansn, identifies old messages to be ignored */
#define TC_ANSN_WINDOW 256

/* Value window for seqno, identifies old messages to be ignored */
#define TC_SEQNO_WINDOW 1024

/* Enlarges the value window for upcoming ansn/seqno to be accepted */
#define TC_ANSN_WINDOW_MULT 4

/* Enlarges the value window for upcoming ansn/seqno to be accepted */
#define TC_SEQNO_WINDOW_MULT 8

static bool
olsr_seq_inrange_low(int beg, int end, uint16_t seq)
{
	if (beg < 0)
	{
		if (seq >= (uint16_t)beg || seq < end)
		{
			return true;
		}
	}
	else if (end >= 0x10000)
	{
		if (seq >= beg || seq < (uint16_t)end)
		{
			return true;
		}
	}
	else if (seq >= beg && seq < end)
	{
		return true;
	}
	return false;
}

static bool
olsr_seq_inrange_high(int beg, int end, uint16_t seq)
{
	if (beg < 0)
	{
		if (seq > (uint16_t)beg || seq <= end)
		{
			return true;
		}
	}
	else if (end >= 0x10000)
	{
		if (seq > beg || seq <= (uint16_t)end)
		{
			return true;
		}
	}
	else if (seq > beg && seq <= end)
	{
		return true;
	}
	return false;
}

/**
 * Add a new tc_entry to the tc tree
 *
 * @param adr (last)adr address of the entry
 * @return a pointer to the created entry
 */
// 本地alloc一个tc条目,并插入到全局的tc树中,并初始化该条目的两棵子树
static struct tc_entry *
olsr_add_tc_entry(union olsr_ip_addr *adr)
{
#ifdef DEBUG
	struct ipaddr_str buf;
#endif /* DEBUG */
	struct tc_entry *tc;

	/*
	 * Safety net against loss of the last main IP address.
	 */
	if (ipequal(&olsr_cnf->main_addr, &all_zero))
	{
		return NULL;
	}
#ifdef DEBUG
	OLSR_PRINTF(1, "TC: add entry %s\n\r", olsr_ip_to_string(&buf, adr));
#endif /* DEBUG */

	// alloc一个tc条目,这里的alloc不一定会调用系统调用calloc,可能会调用该tc_entry的cookies中的空闲内存块给该tc条目指针(如果tc_entry的cookies管理的tc_entry内存池有空闲的话)
	tc = olsr_cookie_malloc(tc_mem_cookie);
	if (!tc)
	{
		return NULL;
	}

	/* Fill entry */
	tc->addr = *adr;
	tc->vertex_node.key = &tc->addr;

	/*
	 * Insert into the global tc tree.
	 */
	// 插入到全局的tc树中
	avl_insert(&tc_tree, &tc->vertex_node, AVL_DUP_NO);
	olsr_lock_tc_entry(tc);

	/*
	 * Initialize subtrees for edges and prefixes.
	 */
	// 初始化该tc条目的两棵子树
	// 第一棵子树用来存储该tc节点与其mpr们节点之间的对称链路即mpr相关信息,即该子树存储tc_edge_entry类型的结点
	avl_init(&tc->edge_tree, avl_comp_default);
	avl_init(&tc->prefix_tree, avl_comp_prefix_default);

	/*
	 * Add a rt_path for ourselves.
	 */
	// 在自己的tc条目中的前缀树中插入一个前缀地址长度为自己的ip地址的rt_path
	olsr_insert_routing_table(adr, olsr_cnf->maxplen, adr, OLSR_RT_ORIGIN_INT);

	return tc;
}

/**
 * Initialize the topology set
 *
 */
void olsr_init_tc(void)
{
	OLSR_PRINTF(5, "TC: init topo\n\r");

	avl_init(&tc_tree, avl_comp_default);

	/*
	 * Get some cookies for getting stats to ease troubleshooting.
	 */
	tc_edge_gc_timer_cookie = olsr_alloc_cookie("TC edge GC", OLSR_COOKIE_TYPE_TIMER);
	tc_validity_timer_cookie = olsr_alloc_cookie("TC validity", OLSR_COOKIE_TYPE_TIMER);
	// 初始化内存型cookies,该内存池存tc_edge_entry
	tc_edge_mem_cookie = olsr_alloc_cookie("tc_edge_entry", OLSR_COOKIE_TYPE_MEMORY);
	// 用来设定特定cookies即ci管理的每个内存块大小:tc_edge_mem_cookie的ci_size=sizeof(struct tc_edge_entry) + active_lq_handler->tc_lq_size；
	olsr_cookie_set_memory_size(tc_edge_mem_cookie, sizeof(struct tc_edge_entry) + active_lq_handler->tc_lq_size);
	// 初始化内存型cookies,该内存池存tc_entry
	tc_mem_cookie = olsr_alloc_cookie("tc_entry", OLSR_COOKIE_TYPE_MEMORY);
	olsr_cookie_set_memory_size(tc_mem_cookie, sizeof(struct tc_entry));

	/*
	 * Add a TC entry for ourselves.
	 */
	tc_myself = olsr_add_tc_entry(&olsr_cnf->main_addr);
}

void olsr_delete_all_tc_entries(void)
{
	struct tc_entry *tc;

	OLSR_FOR_ALL_TC_ENTRIES(tc)
	{
		olsr_delete_tc_entry(tc);
	}
	OLSR_FOR_ALL_TC_ENTRIES_END(tc)
}

/**
 * The main ip address has changed.
 * Do the needful.
 */
// 检查本地olsr配置的节点主地址ip是否发送变化,如果发生变化,则删除tc_myself,重新创建一个新的tc_myself
void olsr_change_myself_tc(void)
{
	if (tc_myself)
	{

		/*
		 * Check if there was a change.
		 */
		if (ipequal(&tc_myself->addr, &olsr_cnf->main_addr))
		{
			return;
		}

		/*
		 * Flush our own tc_entry.
		 */
		olsr_delete_tc_entry(tc_myself);
	}

	/*
	 * The old entry for ourselves is gone, generate a new one and trigger SPF.
	 */
	tc_myself = olsr_add_tc_entry(&olsr_cnf->main_addr);
	changes_topology = true;
}

/*
 * Increment the reference counter.
 */
void olsr_lock_tc_entry(struct tc_entry *tc)
{
	tc->refcount++;
}

/*
 * Unlock and free a tc_entry once all references are gone.
 */
void olsr_unlock_tc_entry(struct tc_entry *tc)
{
	if (--tc->refcount)
	{
		return;
	}

	/*
	 * All references are gone.
	 */
	olsr_cookie_free(tc_mem_cookie, tc);
}

/**
 * Delete a TC entry.
 *
 * @param tc the TC entry to delete
 */
// 释放特定的tc_entry资源.首先要先释放tc_entry下面所挂的子资源,这其中包括:
// 删除一条以自己到自己的rt_path
// 删除自己所挂的子树edge_tree中的所有tc_edge_entry资源
// 删除自己所挂的子树prefix_tree中的所有rt_path资源
// 删除edge_gc_timer和validity_timer定时器
// 最终将自己从本地全局的tc树中删除
void olsr_delete_tc_entry(struct tc_entry *tc)
{
	struct tc_edge_entry *tc_edge;
	struct rt_path *rtp;

	/*
	 * Delete the rt_path for ourselves.
	 */
	// 删除rt_path:自己到自己的,因为一开始add新的tc是会加一条rt_path自己到自己的
	olsr_delete_routing_table(&tc->addr, olsr_cnf->maxplen, &tc->addr);

	/* The edgetree and prefix tree must be empty before */
	// 在释放一条tc_entry之前,需要将该tc_entry的子资源即tc_edge_entry和rt_path释放
	OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
	{
		olsr_delete_tc_edge_entry(tc_edge);
	}
	OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);

	OLSR_FOR_ALL_PREFIX_ENTRIES(tc, rtp)
	{
		olsr_delete_rt_path(rtp);
	}
	OLSR_FOR_ALL_PREFIX_ENTRIES_END(tc, rtp);

	/* delete running timers */
	// 释放该tc_entry的edge_entry定时器
	// ANOS_Olsr_Timer_Del(&tc->edge_gc_timer);
	// anos_twtim_del(tc->edge_gc_timer);
	// tc->edge_gc_timer = NULL;
	// // 释放该tc_entry的tc validity定时器
	// // ANOS_Olsr_Timer_Del(&tc->validity_timer);
	// anos_twtim_del(tc->validity_timer);
	// tc->validity_timer = NULL;
	if (tc->edge_gc_timer != NULL)
	{
		anos_twtim_del(tc->edge_gc_timer);
		tc->edge_gc_timer = NULL;
	}

	if (tc->validity_timer != NULL)
	{
		anos_twtim_del(tc->validity_timer);
		tc->validity_timer = NULL;
	}

	// 将该tc_entry从全局的tc_tree中删除
	avl_delete(&tc_tree, &tc->vertex_node);
	olsr_unlock_tc_entry(tc);
}

/**
 * Look up a entry from the TC tree based on address
 *
 * @param adr the address to look for
 * @return the entry found or NULL
 * // 在tc树中查找键值即ip地址的地址,找到返回该节点所在的tc条目信息,仅查找,不会创建
 */

struct tc_entry *
olsr_lookup_tc_entry(union olsr_ip_addr *adr)
{
	struct avl_node *node;

	node = avl_find(&tc_tree, adr);

	// 通过找到的结点,返回该结点所在的结构体,从局部返回整体
	return (node ? vertex_tree2tc(node) : NULL);
}

/*
 * Lookup a tc entry. Creates one if it does not exist yet.
 //对于olsr_lookup_tc_entry查找函数的封装,若在tc树中查不到,则直接创建一个tc条目
 */
struct tc_entry *
olsr_locate_tc_entry(union olsr_ip_addr *adr)
{
	struct tc_entry *tc;

	if (!(tc = olsr_lookup_tc_entry(adr)))
	{
		return olsr_add_tc_entry(adr);
	}
	return tc;
}

/**
 * Format tc_edge contents into a buffer.
 */
char *
olsr_tc_edge_to_string(struct tc_edge_entry *tc_edge)
{
	static char buf[128];
	struct ipaddr_str addrbuf, dstbuf;
	struct tc_entry *tc = tc_edge->tc;
	struct lqtextbuffer lqbuffer1, lqbuffer2;

	snprintf(buf, sizeof(buf), "%s > %s, cost (%6s) %s", olsr_ip_to_string(&addrbuf, &tc->addr),
			 olsr_ip_to_string(&dstbuf, &tc_edge->T_dest_addr), get_tc_edge_entry_text(tc_edge, '/', &lqbuffer1),
			 get_linkcost_text(tc_edge->cost, false, &lqbuffer2));

	return buf;
}

/**
 * Wrapper for the timer callback.
 * A TC entry has not been refreshed in time.
 * Remove it from the link-state database.
 */
// 删除tc_entry
static void
olsr_expire_tc_entry(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct tc_entry *tc;
	struct ipaddr_str buf;

	tc = (struct tc_entry *)context;
	LOCAL_PRINTF("TC: expire node entry %s\n\r", olsr_ip_to_string(&buf, &tc->addr));

	// 这里不能将此定时器指针置空,否则下面的函数无法正常删除定时器
	// tc->validity_timer = NULL;

	olsr_delete_tc_entry(tc);
	changes_topology = true;
}

/**
 * Wrapper for the timer callback.
 * Does the garbage collection of older ansn entries after no edge addition to
 * the TC entry has happened for OLSR_TC_EDGE_GC_TIME.
 */
static void
olsr_expire_tc_edge_gc(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct tc_entry *tc;
	struct ipaddr_str buf;

	tc = (struct tc_entry *)context;

	// LOCAL_PRINTF("TC: expire edge entry %s\n\r", olsr_ip_to_string(&buf, &tc->addr));

	// 这里不能再释放 ANOS_Tw_Task_Del_ItMask(tc->edge_gc_timer->m_thisTwTaskmd_ptr)了,因为在olsr_expire_tc_entry函数中已经释放了
	// tc->edge_gc_timer = NULL;

	if (olsr_delete_outdated_tc_edges(tc))
	{
		changes_topology = true;
	}
}

/*
 * If the edge does not have a minimum acceptable link quality
 * set the etx cost to infinity such that it gets ignored during
 * SPF calculation.
 *
 * @return 1 if the change of the etx value was relevant
 */
// 当前裸机的lq_level为0,所以每个tc_edge的cost为0
bool olsr_calc_tc_edge_entry_etx(struct tc_edge_entry *tc_edge)
{
	/*
	 * Some sanity check before recalculating the etx.
	 */
	if (olsr_cnf->lq_level < 1)
	{
		return false;
	}

	tc_edge->cost = olsr_calc_tc_cost(tc_edge);
	return true;
}

/**
 * Add a new tc_edge_entry to the tc_edge_tree
 *
 * @param tc the tc entry
 * @param addr (last)adr address of the entry
 * @param ansn ansn of this edge
 * @return a pointer to the created entry
 */
// alloc一个以addr为T_dest_addr的新的tc_edge_entry并加入到tc的edge_tree中
struct tc_edge_entry *
olsr_add_tc_edge_entry(struct tc_entry *tc, union olsr_ip_addr *addr, uint16_t ansn)
{
#ifdef DEBUG
	struct ipaddr_str buf;
#endif /* DEBUG */
	struct tc_entry *tc_neighbor;
	struct tc_edge_entry *tc_edge, *tc_edge_inv;

	// 从内存型的tc_edge的cookies池中alloc一个tc_edge出来
	tc_edge = olsr_cookie_malloc(tc_edge_mem_cookie);
	if (!tc_edge)
	{
		return NULL;
	}

	/* Fill entry */
	// 填充该tc_edge各个字段
	tc_edge->T_dest_addr = *addr;
	tc_edge->ansn = ansn;
	tc_edge->edge_node.key = &tc_edge->T_dest_addr;

	/*
	 * Insert into the edge tree.
	 */
	// 将刚刚alloc出来的tc_edge插入到该tc_entry的edge_tree中
	avl_insert(&tc->edge_tree, &tc_edge->edge_node, AVL_DUP_NO);
	olsr_lock_tc_entry(tc);

	/*
	 * Connect backpointer.
	 */
	tc_edge->tc = tc;

	/*
	 * Check if the neighboring router and the inverse edge is in the lsdb.
	 * Create short cuts to the inverse edge for faster SPF execution.
	 */
	// 在本节点的tc_tree中查找是否存在键值为该MPR地址的tc_entry
	tc_neighbor = olsr_lookup_tc_entry(&tc_edge->T_dest_addr);

	if (tc_neighbor)
	{
#ifdef DEBUG
		OLSR_PRINTF(1, "TC:   found neighbor tc_entry %s\n\r", olsr_ip_to_string(&buf, &tc_neighbor->addr));
#endif /* DEBUG */

		// 在以MPR地址的tc条目中的edge_tree中查找是否有以该tc条目的地址的tc_edge条目,也就相当于相反的tc_edge_entry,
		tc_edge_inv = olsr_lookup_tc_edge(tc_neighbor, &tc->addr);
		if (tc_edge_inv)
		{
#ifdef DEBUG
			OLSR_PRINTF(1, "TC:   found inverse edge for %s\n\r", olsr_ip_to_string(&buf, &tc_edge_inv->T_dest_addr));
#endif /* DEBUG */

			/*
			 * Connect the edges mutually.
			 */
			// 相互链接tc_edge的edge_inv
			tc_edge_inv->edge_inv = tc_edge;
			tc_edge->edge_inv = tc_edge_inv;
		}
	}

	/*
	 * Update the etx.
	 */
	olsr_calc_tc_edge_entry_etx(tc_edge);

#ifdef DEBUG
	OLSR_PRINTF(1, "TC: add edge entry %s\n\r", olsr_tc_edge_to_string(tc_edge));
#endif /* DEBUG */

	return tc_edge;
}

/**
 * Delete a TC edge entry.
 *
 * @param tc_edge the TC edge entry
 */
// 删除该单跳拓扑结构,先从所属的tc_entry的edge_tree中删除,然后如果存在edge_inv的话,将edge_inv的edge_inv置空,最后再释放该tc_edge
void olsr_delete_tc_edge_entry(struct tc_edge_entry *tc_edge)
{
	struct tc_entry *tc;
	struct tc_edge_entry *tc_edge_inv;

#ifdef DEBUG
	OLSR_PRINTF(1, "TC: del edge entry %s\n\r", olsr_tc_edge_to_string(tc_edge));
#endif /* DEBUG */

	// 找到该tc_entry
	tc = tc_edge->tc;
	// 从该tc_entry中的edge_tree树中删除该tc_edge
	avl_delete(&tc->edge_tree, &tc_edge->edge_node);
	// 该tc_entry的引用--
	olsr_unlock_tc_entry(tc);

	/*
	 * Clear the backpointer of our inverse edge.
	 */
	// 找到该tc_edge记录的相反tc_edge_entry即tc_edge_inv
	tc_edge_inv = tc_edge->edge_inv;
	// 如果该tc_edge_inv存在,则将该tc_edge_inv的edge_inv置空
	if (tc_edge_inv)
	{
		tc_edge_inv->edge_inv = NULL;
	}

	// 释放该tc_edge到内存型tc_edge_mem_cookie池中
	olsr_cookie_free(tc_edge_mem_cookie, tc_edge);
}

/**
 * Delete all destinations that have a lower ANSN.
 *
 * @param tc the entry to delete edges from
 * @return TRUE if any destinations were deleted, FALSE if not
 */
bool olsr_delete_outdated_tc_edges(struct tc_entry *tc)
{
	struct tc_edge_entry *tc_edge;
	bool retval = false;

	OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
	{
		if (SEQNO_GREATER_THAN(tc->ansn, tc_edge->ansn))
		{
			olsr_delete_tc_edge_entry(tc_edge);
			retval = true;
		}
	}
	OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);

	return retval;
}

/**
 * Delete all destinations that are inside the borders but
 * not updated in the last tc.
 *
 * @param tc the entry to delete edges from
 * @param ansn the advertised neighbor set sequence number
 * @param lower_border the lower border
 * @param upper_border the upper border
 * @return 1 if any destinations were deleted 0 if not
 */
static int
olsr_delete_revoked_tc_edges(struct tc_entry *tc, uint16_t ansn, union olsr_ip_addr *lower_border, union olsr_ip_addr *upper_border)
{
	struct tc_edge_entry *tc_edge;
	int retval = 0;

	bool passedLowerBorder = false;

	OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
	{
		if (!passedLowerBorder)
		{
			if (avl_comp_default(lower_border, &tc_edge->T_dest_addr) <= 0)
			{
				passedLowerBorder = true;
			}
			else
			{
				continue;
			}
		}

		if (passedLowerBorder)
		{
			if (avl_comp_default(upper_border, &tc_edge->T_dest_addr) <= 0)
			{
				break;
			}
		}

		if (SEQNO_GREATER_THAN(ansn, tc_edge->ansn))
		{
			olsr_delete_tc_edge_entry(tc_edge);
			retval = 1;
		}
	}
	OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);

	if (retval)
		changes_topology = true;
	return retval;
}

/**
 * Update an edge registered on an entry.
 * Creates new edge-entries if not registered.
 * Bases update on a received TC message
 *
 * @param tc the TC entry to check
 * @param ansn the ansn of the edge
 * @param curr pointer to the packet
 * @param neighbor the neighbor of the edge
 * @return 1 if entries are added 0 if not
 */
// 从本地的该tc_entry中的edge_tree中查找以地址为neighbor的tc_edge_entry,如果存在更新序列号和etx,如果不存在则add新的
// 如果add新的则返回1,亦或是不add,且lq_level不为0,重新计算了该tc_edge的etx,则返回1.亦或是不add且本地lq_level为0,返回0
static int
olsr_tc_update_edge(struct tc_entry *tc, uint16_t ansn, const unsigned char **curr, union olsr_ip_addr *neighbor)
{
	struct tc_edge_entry *tc_edge;
	int edge_change;

	edge_change = 0;

	/*
	 * Fetch the per-edge data
	 */
	// 获取tc消息中的neigh字段,即olsr_tcmsg/olsr_tcmsg6中的neigh_info6,即该tc节点(即该tc消息源地址节点)的mpr节点地址
	pkt_get_ipaddress(curr, neighbor);

	/* First check if we know this edge */
	// 在该tc节点中的edge_tree树中查找以neighbor地址为键值的结点,并返回tc_edge_entry
	tc_edge = olsr_lookup_tc_edge(tc, neighbor);

	// 为空表示在该tc条目中的edge_tree中并没有找到该tc_edge_entry,即没有描述该tc节点与其mpr节点及其之间链路的数据结构,即该条拓扑是新的,需要添加到该tc条目的edge_tree中
	if (!tc_edge)
	{

		/*
		 * Yet unknown - create it.
		 * Check if the address is allowed.
		 */
		// 检查该mpr地址是否有效
		if (!olsr_validate_address(neighbor))
		{
			// 地址无效
			return 0;
		}

		// 地址有效,说明该拓扑信息即该tc节点与其mpr节点及其之间链路的数据结构是之前所没有的,即要添加到该tc条目中的edge_tree中,即创建一个tc_edge并填充相关成员信息
		tc_edge = olsr_add_tc_edge_entry(tc, neighbor, ansn);

		olsr_deserialize_tc_lq_pair(curr, tc_edge);
		// 本地的该tc_entry中的edge_tree中添加了新的tc_edge_entry,表明edge变化了
		edge_change = 1;
	}
	// 表明在该tc_entry中的edge_tree中已经存在这样的单跳拓扑结构了,更新序列号和etx(如果本地的olsr_cnf的lq_level不为0的话)
	else
	{

		/*
		 * We know this edge - Update entry.
		 */
		tc_edge->ansn = ansn;

		/*
		 * Update link quality if configured.
		 */
		if (olsr_cnf->lq_level > 0)
		{
			olsr_deserialize_tc_lq_pair(curr, tc_edge);
		}

		/*
		 * Update the etx.
		 */
		if (olsr_calc_tc_edge_entry_etx(tc_edge))
		{
			// 该tc_edge的etx更新,表明edge变化了
			edge_change = 1;
		}
#if defined DEBUG && DEBUG
		if (edge_change)
		{
			OLSR_PRINTF(1, "TC:   chg edge entry %s\n\r", olsr_tc_edge_to_string(tc_edge));
		}
#endif /* defined DEBUG && DEBUG */
	}

	return edge_change;
}

/**
 * Lookup an edge hanging off a TC entry.
 *
 * @param tc the entry to check
 * @param edge_addr the destination address to check for
 * @return a pointer to the tc_edge found - or NULL
 */
// 在该tc消息的MPR树中查找该边缘地址,即mpr地址,如果能查到,返回描述该tc消息的mpr节点与其之间链路的数据结构即tc_edge_entry
struct tc_edge_entry *
olsr_lookup_tc_edge(struct tc_entry *tc, union olsr_ip_addr *edge_addr)
{
	struct avl_node *edge_node;

	edge_node = avl_find(&tc->edge_tree, edge_addr);

	return (edge_node ? edge_tree2tc_edge(edge_node) : NULL);
}

/**
 * Print the topology table to stdout
 */
#ifndef NODEBUG

void olsr_print_tc_table(void)
{
	/* The whole function makes no sense without it. */
	struct tc_entry *tc;
	const int ipwidth = olsr_cnf->ip_version == AF_INET ? (INET_ADDRSTRLEN - 1) : (INET6_ADDRSTRLEN - 1);
	int sockfd;
	int num = 1;
	struct srcdstaddr sbuf;
	// uint32_t sin_addr1,sin_addr2;
	struct sockaddrs_in raddr;
	LOCAL_PRINTF("\n\r");
	LOCAL_PRINTF("LOCAL TC Tree Begin\n\r");
	OLSR_FOR_ALL_TC_ENTRIES(tc)
	{
		struct tc_edge_entry *tc_edge;
		OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
		{
			struct ipaddr_str addrbuf, dstaddrbuf;
			struct lqtextbuffer lqbuffer1, lqbuffer2;

			// OLSR_PRINTF(1, "%-*s %-*s %-14s %s\n\r", ipwidth, olsr_ip_to_string(&addrbuf, &tc->addr), ipwidth,
			//             olsr_ip_to_string(&dstaddrbuf, &tc_edge->T_dest_addr), get_tc_edge_entry_text(tc_edge, '/', &lqbuffer1),
			//             get_linkcost_text(tc_edge->cost, false, &lqbuffer2));
			LOCAL_PRINTF("%-*s %-*s %-14s %s\n\r", ipwidth, olsr_ip_to_string(&addrbuf, &tc->addr), ipwidth,
						 olsr_ip_to_string(&dstaddrbuf, &tc_edge->T_dest_addr), get_tc_edge_entry_text(tc_edge, '/', &lqbuffer1),
						 get_linkcost_text(tc_edge->cost, false, &lqbuffer2));

			inet_pton(AF_INET, addrbuf.buf, &sbuf.srcaddr);
			inet_pton(AF_INET, dstaddrbuf.buf, &sbuf.dstaddr);

			sbuf.countnum = anos_htonl(num);

			num = num + 1;
		}
		OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);
	}
	OLSR_FOR_ALL_TC_ENTRIES_END(tc);
	LOCAL_PRINTF("LOCAL TC Tree End\n\r");
	LOCAL_PRINTF("\n\r");
	// close(sockfd);
}

void test_olsr_print_tc_table(void)
{
	/* The whole function makes no sense without it. */
	struct tc_entry *tc;
	const int ipwidth = olsr_cnf->ip_version == AF_INET ? (INET_ADDRSTRLEN - 1) : (INET6_ADDRSTRLEN - 1);
	int sockfd;
	int num = 1;
	struct srcdstaddr sbuf;
	// uint32_t sin_addr1,sin_addr2;
	struct sockaddrs_in raddr;

	OLSR_FOR_ALL_TC_ENTRIES(tc)
	{
		struct tc_edge_entry *tc_edge;
		OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
		{
			struct ipaddr_str addrbuf, dstaddrbuf;
			struct lqtextbuffer lqbuffer1, lqbuffer2;

			LOCAL_PRINTF("%-*s %-*s %-14s %s\n\r", ipwidth, olsr_ip_to_string(&addrbuf, &tc->addr), ipwidth,
						 olsr_ip_to_string(&dstaddrbuf, &tc_edge->T_dest_addr), get_tc_edge_entry_text(tc_edge, '/', &lqbuffer1),
						 get_linkcost_text(tc_edge->cost, false, &lqbuffer2));

			inet_pton(AF_INET, addrbuf.buf, &sbuf.srcaddr);
			inet_pton(AF_INET, dstaddrbuf.buf, &sbuf.dstaddr);

			sbuf.countnum = anos_htonl(num);

			num = num + 1;
		}
		OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);
	}
	OLSR_FOR_ALL_TC_ENTRIES_END(tc);
	// close(sockfd);
}
#endif /* NODEBUG */

/*
 * calculate the border IPs of a tc edge set according to the border flags
 *
 * @param lower border flag
 * @param pointer to lower border ip
 * @param upper border flag
 * @param pointer to upper border ip
 * @result 1 if lower/upper border ip have been set
 */
static int
olsr_calculate_tc_border(uint8_t lower_border, union olsr_ip_addr *lower_border_ip, uint8_t upper_border,
						 union olsr_ip_addr *upper_border_ip)
{
	if (lower_border == 0 && upper_border == 0)
	{
		return 0;
	}
	if (lower_border == 0xff)
	{
		memset(lower_border_ip, 0, sizeof(*lower_border_ip));
	}
	else
	{
		int i;

		lower_border--;
		for (i = 0; i < lower_border / 8; i++)
		{
			lower_border_ip->v6.s6_addr[olsr_cnf->ipsize - i - 1] = 0;
		}
		lower_border_ip->v6.s6_addr[olsr_cnf->ipsize - lower_border / 8 - 1] &= (0xff << (lower_border & 7));
		lower_border_ip->v6.s6_addr[olsr_cnf->ipsize - lower_border / 8 - 1] |= (1 << (lower_border & 7));
	}

	if (upper_border == 0xff)
	{
		memset(upper_border_ip, 0xff, sizeof(*upper_border_ip));
	}
	else
	{
		int i;

		upper_border--;

		for (i = 0; i < upper_border / 8; i++)
		{
			upper_border_ip->v6.s6_addr[olsr_cnf->ipsize - i - 1] = 0;
		}
		upper_border_ip->v6.s6_addr[olsr_cnf->ipsize - upper_border / 8 - 1] &= (0xff << (upper_border & 7));
		upper_border_ip->v6.s6_addr[olsr_cnf->ipsize - upper_border / 8 - 1] |= (1 << (upper_border & 7));
	}
	return 1;
}

/*
 * Process an incoming TC or TC_LQ message.
 *
 * If the message is interesting enough, update our edges for it,
 * trigger SPF and finally flood it to all our 2way neighbors.
 *
 * The order for extracting data off the message does matter,
 * as every call to pkt_get increases the packet offset and
 * hence the spot we are looking at.
 */
// 这里并没有具体区分olsr_message中的消息是v6还是v4,更具有通用性,这全得意于该msg是union结构并且v4 v6中内部的成员名称和变量大小都相同(除了ip地址,但可以通过本地的olsr_cnf判断出来)的缘故
bool olsr_input_tc(union olsr_message *msg, struct interface_olsr *input_if __attribute__((unused)), union olsr_ip_addr *from_addr)
{
	struct ipaddr_str buf;
	uint16_t size, msg_seq, ansn;
	uint8_t type, ttl, msg_hops, lower_border, upper_border;
	olsr_reltime vtime;
	union olsr_ip_addr originator;
	const unsigned char *limit, *curr;
	struct tc_entry *tc;
	bool emptyTC;

	union olsr_ip_addr lower_border_ip, upper_border_ip;
	int borderSet = 0;

	// LOCAL_PRINTF("%d recv a tc_entry.\n\r", (uint32_t)anos_get_gtime_ms());
	curr = (void *)msg;
	if (!msg)
	{
		LOCAL_PRINTF("Received NULL TC message\n\r");
		return false;
	}

	/* We are only interested in TC message types. */
	// 读取olsr_message的olsr_msgtype字段,并赋值给type
	pkt_get_u8(&curr, &type);
	if ((type != LQ_TC_MESSAGE) && (type != TC_MESSAGE))
	{
		LOCAL_PRINTF("Received non-TC message type %d\n\r", type);
		return false;
	}

	/*
	 * If the sender interface (NB: not originator) of this message
	 * is not in the symmetric 1-hop neighborhood of this node, the
	 * message MUST be discarded.
	 */
	//* 如果此消息的发送接口,因为tc包是可以被转发的,所以本节点收到的该包的from_addr不一定是原始发送节点的接口地址,有可能是转发节点的接口地址
	// (注意:非原始发送节点即该tc包的出生地)不在本节点的对称1跳邻域内,
	//* 则必须丢弃该消息.
	if (check_neighbor_link(from_addr) != SYM_LINK)
	{
		// 从本地链路链表中查到该链路不是对称链路,即该tc包的发送接口所在节点不是本节点的一跳对称邻居,说明发送有误,因为应该只能收到对称邻居的消息
		LOCAL_PRINTF("Received TC from NON SYM neighbor %s\n\r", olsr_ip_to_string(&buf, from_addr));
		return false;
	}

	// 获取该olsr_msg中的olsr_vtime字段并赋值给vtime
	pkt_get_reltime(&curr, &vtime);
	// 获取该olsr_msg中的olsr_msgsize字段并赋值给size
	pkt_get_u16(&curr, &size);
	// 获取该olsr_msg中的originator字段并赋值给originator(该包的出生地,转发过程中不会变)
	pkt_get_ipaddress(&curr, &originator);
	// 至此之前的msg字段都是一个olsr_message的头部字段,下面的是根据每个特定olsr包的类型,都有自己一份的ttl hops seq等
	/* Copy header values */
	// 获取该tc消息的ttl字段并赋值给ttl
	pkt_get_u8(&curr, &ttl);
	// 获取该tc消息的hopcnt字段并赋值给msg_hops
	pkt_get_u8(&curr, &msg_hops);
	// 获取该tc消息的seqno字段并赋值给msg_seq
	pkt_get_u16(&curr, &msg_seq);
	// 获取该tc消息中的ansn字段并赋值给ansn
	pkt_get_u16(&curr, &ansn);
	// LOCAL_PRINTF("%d recv a tc_entry ansn [%d].\n\r", (uint32_t)anos_get_gtime_ms(), msg_seq);

	/* Get borders */
	// 获取边界字段,在当前的协议中,组tc包中该字段为全0,表示不使用
	//  获取tc消息中的reserved字段中的高8位
	pkt_get_u8(&curr, &lower_border);
	// 低8位
	pkt_get_u8(&curr, &upper_border);

	// 根据该tc消息的源地址,从本地tc的avl树中查找是否存在该tc条目
	tc = olsr_lookup_tc_entry(&originator);

	if (vtime < (olsr_reltime)(olsr_cnf->min_tc_vtime * 1000))
	{
		vtime = (olsr_reltime)(olsr_cnf->min_tc_vtime * 1000);
	}

	// 如果本地存在tc条目并且是该tc条目中的edge_tree树中存在节点,即该tc节点有mpr节点以及各自之间的链路信息,说明该tc消息合法,判断该tc条目的序列号是否合法不合法直接返回false
	if (tc && 0 != tc->edge_tree.count)
	{
		if (olsr_seq_inrange_high((int)tc->msg_seq - TC_SEQNO_WINDOW, tc->msg_seq, msg_seq) && olsr_seq_inrange_high((int)tc->ansn - TC_ANSN_WINDOW, tc->ansn, ansn))
		{

			/*
			 * Ignore already seen seq/ansn values (small window for mesh memory)
			 */
			if ((tc->msg_seq == msg_seq) || (tc->ignored++ < 32))
			{
				// LOCAL_PRINTF("Ignored old LQTC from %s, seq 0x%04x\n\r", olsr_ip_to_string(&buf, &originator), msg_seq);
				return false;
			}

			LOCAL_PRINTF("Ignored to much LQTC's for %s, restarting\n\r", olsr_ip_to_string(&buf, &originator));
		}
		else if (!olsr_seq_inrange_high(tc->msg_seq, (int)tc->msg_seq + TC_SEQNO_WINDOW * TC_SEQNO_WINDOW_MULT, msg_seq) || !olsr_seq_inrange_low(tc->ansn, (int)tc->ansn + TC_ANSN_WINDOW * TC_ANSN_WINDOW_MULT, ansn))
		{

			/*
			 * Only accept future seq/ansn values (large window for node reconnects).
			 * Restart in all other cases. Ignore a single stray message.
			 */
			// 仅接受未来的序列号/应答号值(为节点重新连接提供较大的窗口).
			// 其他所有情况均重启.忽略单个离散消息.
			if (!tc->err_seq_valid)
			{
				tc->err_seq = msg_seq;
				tc->err_seq_valid = true;
			}
			if (tc->err_seq == msg_seq)
			{
				LOCAL_PRINTF("Ignored stray LQTC from %s, seq 0x%04x\n\r", olsr_ip_to_string(&buf, &originator), msg_seq);
				return false;
			}

			LOCAL_PRINTF("Detected node restart for %s\n\r", olsr_ip_to_string(&buf, &originator));
		}
	}

	/*
	 * Generate a new tc_entry in the lsdb and store the sequence number.
	 */
	// 如果从本地的tc avl树中没有查到键值为originator的tc条目,说明收到的该tc消息是新的,创建一个新的tc条目
	if (!tc)
	{
		tc = olsr_add_tc_entry(&originator);
	}

	/*
	 * Update the tc entry.
	 */
	// 填充本地的tc avl树中的该tc条目的相关信息
	tc->msg_hops = msg_hops;
	tc->msg_seq = msg_seq;
	tc->ansn = ansn;
	tc->ignored = 0;
	tc->err_seq_valid = false;

	LOCAL_PRINTF("Processing TC from %s, seq 0x%04x\n\r", olsr_ip_to_string(&buf, &originator), tc->msg_seq);

	/*
	 * Now walk the edge advertisements contained in the packet.
	 */
	// 现在遍历数据包中包含的边通告信息.
	// 因为一个tc包中可能包含多个neighbor,size为该tc包的大小,limit地址表示最后一个neighbor的地址边界
	limit = (unsigned char *)msg + size;
	borderSet = 0;

	// 当前curr指向neigh字段
	emptyTC = curr >= limit;
	// 读取tc包中的所有neighbor字段
	while (curr < limit)
	{
		// 每次读取tc包的neighbor字段后,就curr跳过一个neighbor大小的内存空间,准备读取下一个neighbor
		if (olsr_tc_update_edge(tc, ansn, &curr, &upper_border_ip))
		{
			// 如果olsr_tc_update_edge返回1,则表示tc_edge发生了变化,给全局变量changes_topology置为真,这个变量会导致olsr重新计算本地路由表
			changes_topology = true;
		}

		if (!borderSet)
		{
			borderSet = 1;
			memcpy(&lower_border_ip, &upper_border_ip, sizeof(lower_border_ip));
		}
	}

	/*
	 * Calculate real border IPs.
	 */
	if (borderSet)
	{
		// 不使用该函数
		borderSet = olsr_calculate_tc_border(lower_border, &lower_border_ip, upper_border, &upper_border_ip);
	}

	/*
	 * Set or change the expiration timer accordingly.
	 */
	// 设置非周期定时器,用来管理该tc条目的存活时长,只要在该定时器到期前再收到该tc消息,就会重新刷新,
	// 如果到期了还没收到新的tc,就会执行该定时器的回调函数olsr_expire_tc_entry,将该tc及其相关的所有资源清理
	// static uint8_t i = 0;
	// i = (i + 1) % 16;
	// LOCAL_PRINTF("update tc validity timer,cnt = %d\n\r", i);
	_critical_sec_start();
	anos_set_timer(&tc->validity_timer, OLSR_TC_OUTPUT_PERIOD * 10, OLSR_TC_VTIME_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_tc_entry, tc, tc, e_twtim_ctype_olsrTCEntry, ANOS_NULL); // 50tick
	_critical_sec_end();
	// 暂时没用到
	if (emptyTC && lower_border == 0xff && upper_border == 0xff)
	{
		/* handle empty TC with border flags 0xff */
		memset(&lower_border_ip, 0x00, sizeof(lower_border_ip));
		memset(&upper_border_ip, 0xff, sizeof(upper_border_ip));
		borderSet = 1;
	}

	// 暂时没用到
	if (borderSet)
	{

		/*
		 * Delete all old tc edges within borders.
		 */
		olsr_delete_revoked_tc_edges(tc, ansn, &lower_border_ip, &upper_border_ip);
	}
	else
	{

		/*
		 * Kick the the edge garbage collection timer. In the meantime hopefully
		 * all edges belonging to a multipart neighbor set will arrive.
		 */
		_critical_sec_start();
		// anos_set_timer(&tc->edge_gc_timer, OLSR_TC_EDGE_GC_TIME / 10, OLSR_TC_EDGE_GC_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_tc_edge_gc,
		//                tc, tc, e_twtim_ctype_olsrTCEntry, ANOS_NULL);
		anos_set_timer(&tc->edge_gc_timer, OLSR_TC_OUTPUT_PERIOD * 4, OLSR_TC_EDGE_GC_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_tc_edge_gc,
					   tc, tc, e_twtim_ctype_olsrTCEntry, ANOS_NULL); // 20tick
		_critical_sec_end();
	}

	if (emptyTC && borderSet)
	{
		/* cleanup MIDs and HNAs if all edges have been erased by
		 * an empty TC, then alert the duplicate set and kill the
		 * tc entry */
		olsr_cleanup_mid(&originator);
		olsr_cleanup_hna(&originator);
		olsr_cleanup_duplicates(&originator);

		olsr_delete_tc_entry(tc);
	}
	/* Forward the message */
	// 该tc消息需要被全网节点转发接收
	return true;
}

struct avl_tree test_tc_tree;
struct tc_entry *test_tc_myself; /* Shortcut to ourselves */
/**
 * Add a new tc_entry to the tc tree
 *
 * @param adr (last)adr address of the entry
 * @return a pointer to the created entry
 */
// 本地alloc一个tc条目,并插入到全局的tc树中,并初始化该条目的两棵子树
static struct tc_entry *
test_olsr_add_tc_entry(union olsr_ip_addr *adr)
{
#ifdef DEBUG
	struct ipaddr_str buf;
#endif /* DEBUG */
	struct tc_entry *tc;

	/*
	 * Safety net against loss of the last main IP address.
	 */
	if (ipequal(&olsr_cnf->main_addr, &all_zero))
	{
		return NULL;
	}
#ifdef DEBUG
	OLSR_PRINTF(1, "TC: add entry %s\n\r", olsr_ip_to_string(&buf, adr));
#endif /* DEBUG */

	// alloc一个tc条目,这里的alloc不一定会调用系统调用calloc,可能会调用该tc_entry的cookies中的空闲内存块给该tc条目指针(如果tc_entry的cookies管理的tc_entry内存池有空闲的话)
	tc = olsr_cookie_malloc(tc_mem_cookie);
	if (!tc)
	{
		return NULL;
	}

	/* Fill entry */
	tc->addr = *adr;
	tc->vertex_node.key = &tc->addr;

	/*
	 * Insert into the global tc tree.
	 */
	// 插入到全局的tc树中
	avl_insert(&test_tc_tree, &tc->vertex_node, AVL_DUP_NO);
	olsr_lock_tc_entry(tc);

	/*
	 * Initialize subtrees for edges and prefixes.
	 */
	// 初始化该tc条目的两棵子树
	// 第一棵子树用来存储该tc节点与其mpr们节点之间的对称链路即mpr相关信息,即该子树存储tc_edge_entry类型的结点
	avl_init(&tc->edge_tree, avl_comp_default);
	avl_init(&tc->prefix_tree, avl_comp_prefix_default);

	/*
	 * Add a rt_path for ourselves.
	 */
	// 在自己的tc条目中的前缀树中插入一个前缀地址长度为自己的ip地址的rt_path
	olsr_insert_routing_table(adr, olsr_cnf->maxplen, adr, OLSR_RT_ORIGIN_INT);

	return tc;
}
#define NETDEV_LOCAL_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6402"
#define NETDEV_REMOTE1_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6403"
#define NETDEV_REMOTE2_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6404"
#define NETDEV_REMOTE3_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6405"
#define NETDEV_REMOTE4_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6406"
#define NETDEV_REMOTE5_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6407"
#define NETDEV_REMOTE6_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6408"
#define NETDEV_REMOTE7_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6409"
#define NETDEV_REMOTE8_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640a"
#define NETDEV_REMOTE9_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640b"
#define NETDEV_REMOTE10_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640c"
#define NETDEV_REMOTE11_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640d"
#define NETDEV_REMOTE12_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640e"
#define NETDEV_REMOTE13_IPV6 "2608:f0d0:1002:2:1:242:c0a8:640f"
#define NETDEV_REMOTE14_IPV6 "2608:f0d0:1002:2:1:242:c0a8:6410"

#define NETDEV_NUM (15U)

// void test_slot_tc(void)
//{
//
//   struct tc_entry *tc;
//   tc = olsr_add_tc_entry(&originator);
// }

/**
 * Add a new tc_edge_entry to the tc_edge_tree
 *
 * @param tc the tc entry
 * @param addr (last)adr address of the entry
 * @param ansn ansn of this edge
 * @return a pointer to the created entry
 */
// alloc一个以addr为T_dest_addr的新的tc_edge_entry并加入到tc的edge_tree中
struct tc_edge_entry *
test_olsr_add_tc_edge_entry(struct tc_entry *tc, union olsr_ip_addr *addr, uint16_t ansn)
{
#ifdef DEBUG
	struct ipaddr_str buf;
#endif /* DEBUG */
	struct tc_entry *tc_neighbor;
	struct tc_edge_entry *tc_edge, *tc_edge_inv;

	// 从内存型的tc_edge的cookies池中alloc一个tc_edge出来
	tc_edge = olsr_cookie_malloc(tc_edge_mem_cookie);
	if (!tc_edge)
	{
		return NULL;
	}

	/* Fill entry */
	// 填充该tc_edge各个字段
	tc_edge->T_dest_addr = *addr;
	tc_edge->ansn = ansn;
	tc_edge->edge_node.key = &tc_edge->T_dest_addr;

	/*
	 * Insert into the edge tree.
	 */
	// 将刚刚alloc出来的tc_edge插入到该tc_entry的edge_tree中
	avl_insert(&tc->edge_tree, &tc_edge->edge_node, AVL_DUP_NO);
	olsr_lock_tc_entry(tc);

	/*
	 * Connect backpointer.
	 */
	tc_edge->tc = tc;

	//   /*
	//    * Check if the neighboring router and the inverse edge is in the lsdb.
	//    * Create short cuts to the inverse edge for faster SPF execution.
	//    */
	//   // 在本节点的tc_tree中查找是否存在键值为该MPR地址的tc_entry
	//   tc_neighbor = olsr_lookup_tc_entry(&tc_edge->T_dest_addr);

	//   if (tc_neighbor)
	//   {
	// #ifdef DEBUG
	//     OLSR_PRINTF(1, "TC:   found neighbor tc_entry %s\n\r", olsr_ip_to_string(&buf, &tc_neighbor->addr));
	// #endif /* DEBUG */

	//     // 在以MPR地址的tc条目中的edge_tree中查找是否有以该tc条目的地址的tc_edge条目,也就相当于相反的tc_edge_entry,
	//     tc_edge_inv = olsr_lookup_tc_edge(tc_neighbor, &tc->addr);
	//     if (tc_edge_inv)
	//     {
	// #ifdef DEBUG
	//       OLSR_PRINTF(1, "TC:   found inverse edge for %s\n\r", olsr_ip_to_string(&buf, &tc_edge_inv->T_dest_addr));
	// #endif /* DEBUG */

	//       /*
	//        * Connect the edges mutually.
	//        */
	//       // 相互链接tc_edge的edge_inv
	//       tc_edge_inv->edge_inv = tc_edge;
	//       tc_edge->edge_inv = tc_edge_inv;
	//     }
	//   }

	/*
	 * Update the etx.
	 */
	olsr_calc_tc_edge_entry_etx(tc_edge);

#ifdef DEBUG
	OLSR_PRINTF(1, "TC: add edge entry %s\n\r", olsr_tc_edge_to_string(tc_edge));
#endif /* DEBUG */

	return tc_edge;
}

/**
 * Initialize the topology set
 *
 */
void test_olsr_init_tc(void)
{
	ipv6_addr_t ipv6_addr_arr[NETDEV_NUM];
	union olsr_ip_addr local_addr_ptr, remote1_addr_ptr, remote2_addr_ptr, remote3_addr_ptr, remote4_addr_ptr, remote5_addr_ptr, remote6_addr_ptr, remote7_addr_ptr;
	struct tc_entry *test_tc_myself, *remote1_tc_ptr, *remote2_tc_ptr, *remote3_tc_ptr, *remote4_tc_ptr, *remote5_tc_ptr, *remote6_tc_ptr, *remote7_tc_ptr;
	struct tc_edge_entry *local_tc_edge, *remote1_tc_edge, *remote2_tc_edge, *remote3_tc_edge, *remote4_tc_edge, *remote5_tc_edge, *remote6_tc_edge, *remote7_tc_edge;

	memset(ipv6_addr_arr, 0, sizeof(ipv6_addr_arr));
	avl_init(&test_tc_tree, avl_comp_default);

	Ipv6_Addr_Aton(NETDEV_LOCAL_IPV6, &ipv6_addr_arr[0]);
	Ipv6_Addr_Aton(NETDEV_REMOTE1_IPV6, &ipv6_addr_arr[1]);
	Ipv6_Addr_Aton(NETDEV_REMOTE2_IPV6, &ipv6_addr_arr[2]);
	Ipv6_Addr_Aton(NETDEV_REMOTE3_IPV6, &ipv6_addr_arr[3]);
	Ipv6_Addr_Aton(NETDEV_REMOTE4_IPV6, &ipv6_addr_arr[4]);
	Ipv6_Addr_Aton(NETDEV_REMOTE5_IPV6, &ipv6_addr_arr[5]);
	Ipv6_Addr_Aton(NETDEV_REMOTE6_IPV6, &ipv6_addr_arr[6]);
	Ipv6_Addr_Aton(NETDEV_REMOTE7_IPV6, &ipv6_addr_arr[7]);
	memcpy(&local_addr_ptr.v6, &ipv6_addr_arr[0], sizeof(union olsr_ip_addr));
	memcpy(&remote1_addr_ptr.v6, &ipv6_addr_arr[1], sizeof(union olsr_ip_addr));
	memcpy(&remote2_addr_ptr.v6, &ipv6_addr_arr[2], sizeof(union olsr_ip_addr));
	memcpy(&remote3_addr_ptr.v6, &ipv6_addr_arr[3], sizeof(union olsr_ip_addr));
	memcpy(&remote4_addr_ptr.v6, &ipv6_addr_arr[4], sizeof(union olsr_ip_addr));
	memcpy(&remote5_addr_ptr.v6, &ipv6_addr_arr[5], sizeof(union olsr_ip_addr));
	memcpy(&remote6_addr_ptr.v6, &ipv6_addr_arr[6], sizeof(union olsr_ip_addr));
	memcpy(&remote7_addr_ptr.v6, &ipv6_addr_arr[7], sizeof(union olsr_ip_addr));

	test_tc_myself = test_olsr_add_tc_entry(&local_addr_ptr);
	remote1_tc_ptr = test_olsr_add_tc_entry(&remote1_addr_ptr);
	remote2_tc_ptr = test_olsr_add_tc_entry(&remote2_addr_ptr);
	remote3_tc_ptr = test_olsr_add_tc_entry(&remote3_addr_ptr);
	remote4_tc_ptr = test_olsr_add_tc_entry(&remote4_addr_ptr);
	remote5_tc_ptr = test_olsr_add_tc_entry(&remote5_addr_ptr);
	remote6_tc_ptr = test_olsr_add_tc_entry(&remote6_addr_ptr);
	remote7_tc_ptr = test_olsr_add_tc_entry(&remote7_addr_ptr);

	struct tc_edge_entry *local_remote1_tc_edge, *local_remote2_tc_edge, *local_remote3_tc_edge, *local_remote4_tc_edge, *local_remote5_tc_edge, *local_remote6_tc_edge, *local_remote7_tc_edge;
	// local的edge_tree
	local_remote1_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote1_addr_ptr, 1);
	local_remote2_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote2_addr_ptr, 2);
	local_remote3_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote3_addr_ptr, 3);
	local_remote4_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote4_addr_ptr, 4);
	local_remote5_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote5_addr_ptr, 5);
	local_remote6_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote6_addr_ptr, 6);
	local_remote7_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote7_addr_ptr, 7);

	struct tc_edge_entry *remote1_local_tc_edge, *remote1_remote2_tc_edge, *remote1_remote3_tc_edge, *remote1_remote4_tc_edge, *remote1_remote5_tc_edge, *remote1_remote6_tc_edge, *remote1_remote7_tc_edge;
	// remote1的edge_tree
	remote1_local_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &local_addr_ptr, 8);
	remote1_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote2_addr_ptr, 9);
	remote1_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote3_addr_ptr, 10);
	remote1_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote4_addr_ptr, 11);
	remote1_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote5_addr_ptr, 12);
	remote1_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote6_addr_ptr, 13);
	remote1_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote7_addr_ptr, 14);

	struct tc_edge_entry *remote2_local_tc_edge, *remote2_remote1_tc_edge, *remote2_remote3_tc_edge, *remote2_remote4_tc_edge, *remote2_remote5_tc_edge, *remote2_remote6_tc_edge, *remote2_remote7_tc_edge;
	// remote2的edge_tree
	remote2_local_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &local_addr_ptr, 15);
	remote2_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote1_addr_ptr, 16);
	remote2_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote3_addr_ptr, 17);
	remote2_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote4_addr_ptr, 18);
	remote2_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote5_addr_ptr, 19);
	remote2_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote6_addr_ptr, 20);
	remote2_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote7_addr_ptr, 21);

	struct tc_edge_entry *remote3_local_tc_edge, *remote3_remote1_tc_edge, *remote3_remote2_tc_edge, *remote3_remote4_tc_edge, *remote3_remote5_tc_edge, *remote3_remote6_tc_edge, *remote3_remote7_tc_edge;
	// remote3的edge_tree
	remote3_local_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &local_addr_ptr, 15);
	remote3_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote1_addr_ptr, 16);
	remote3_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote2_addr_ptr, 17);
	remote3_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote4_addr_ptr, 18);
	remote3_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote5_addr_ptr, 19);
	remote3_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote6_addr_ptr, 20);
	remote3_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &remote7_addr_ptr, 21);

	struct tc_edge_entry *remote4_local_tc_edge, *remote4_remote1_tc_edge, *remote4_remote2_tc_edge, *remote4_remote3_tc_edge, *remote4_remote5_tc_edge, *remote4_remote6_tc_edge, *remote4_remote7_tc_edge;
	// remote4的edge_tree
	remote4_local_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &local_addr_ptr, 15);
	remote4_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote1_addr_ptr, 16);
	remote4_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote2_addr_ptr, 17);
	remote4_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote3_addr_ptr, 18);
	remote4_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote5_addr_ptr, 19);
	remote4_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote6_addr_ptr, 20);
	remote4_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote7_addr_ptr, 21);

	struct tc_edge_entry *remote5_local_tc_edge, *remote5_remote1_tc_edge, *remote5_remote2_tc_edge, *remote5_remote3_tc_edge, *remote5_remote4_tc_edge, *remote5_remote6_tc_edge, *remote5_remote7_tc_edge;
	// remote5的edge_tree
	remote5_local_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &local_addr_ptr, 15);
	remote5_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote1_addr_ptr, 16);
	remote5_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote2_addr_ptr, 17);
	remote5_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote3_addr_ptr, 18);
	remote5_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote4_addr_ptr, 19);
	remote5_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote6_addr_ptr, 20);
	remote5_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote7_addr_ptr, 21);

	struct tc_edge_entry *remote6_local_tc_edge, *remote6_remote1_tc_edge, *remote6_remote2_tc_edge, *remote6_remote3_tc_edge, *remote6_remote4_tc_edge, *remote6_remote5_tc_edge, *remote6_remote7_tc_edge;
	// remote6的edge_tree
	remote6_local_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &local_addr_ptr, 15);
	remote6_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote1_addr_ptr, 16);
	remote6_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote2_addr_ptr, 17);
	remote6_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote3_addr_ptr, 18);
	remote6_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote4_addr_ptr, 19);
	remote6_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote5_addr_ptr, 20);
	remote6_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote7_addr_ptr, 21);

	struct tc_edge_entry *remote7_local_tc_edge, *remote7_remote1_tc_edge, *remote7_remote2_tc_edge, *remote7_remote3_tc_edge, *remote7_remote4_tc_edge, *remote7_remote5_tc_edge, *remote7_remote6_tc_edge;
	// remote7的edge_tree
	remote7_local_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &local_addr_ptr, 15);
	remote7_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote1_addr_ptr, 16);
	remote7_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote2_addr_ptr, 17);
	remote7_remote3_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote3_addr_ptr, 18);
	remote7_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote4_addr_ptr, 19);
	remote7_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote5_addr_ptr, 20);
	remote7_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote6_addr_ptr, 21);

	// 相互链接inv_edge
	local_remote1_tc_edge->edge_inv = remote1_local_tc_edge;
	local_remote2_tc_edge->edge_inv = remote2_local_tc_edge;
	local_remote3_tc_edge->edge_inv = remote3_local_tc_edge;
	local_remote4_tc_edge->edge_inv = remote4_local_tc_edge;
	local_remote5_tc_edge->edge_inv = remote5_local_tc_edge;
	local_remote6_tc_edge->edge_inv = remote6_local_tc_edge;
	local_remote7_tc_edge->edge_inv = remote7_local_tc_edge;

	remote1_local_tc_edge->edge_inv = local_remote1_tc_edge;
	remote1_remote2_tc_edge->edge_inv = remote2_remote1_tc_edge;
	remote1_remote3_tc_edge->edge_inv = remote3_remote1_tc_edge;
	remote1_remote4_tc_edge->edge_inv = remote4_remote1_tc_edge;
	remote1_remote5_tc_edge->edge_inv = remote5_remote1_tc_edge;
	remote1_remote6_tc_edge->edge_inv = remote6_remote1_tc_edge;
	remote1_remote7_tc_edge->edge_inv = remote7_remote1_tc_edge;

	remote2_local_tc_edge->edge_inv = local_remote2_tc_edge;
	remote2_remote1_tc_edge->edge_inv = remote1_remote2_tc_edge;
	remote2_remote3_tc_edge->edge_inv = remote3_remote2_tc_edge;
	remote2_remote4_tc_edge->edge_inv = remote4_remote2_tc_edge;
	remote2_remote5_tc_edge->edge_inv = remote5_remote2_tc_edge;
	remote2_remote6_tc_edge->edge_inv = remote6_remote2_tc_edge;
	remote2_remote7_tc_edge->edge_inv = remote7_remote2_tc_edge;

	remote3_local_tc_edge->edge_inv = local_remote3_tc_edge;
	remote3_remote1_tc_edge->edge_inv = remote1_remote3_tc_edge;
	remote3_remote2_tc_edge->edge_inv = remote2_remote3_tc_edge;
	remote3_remote4_tc_edge->edge_inv = remote4_remote3_tc_edge;
	remote3_remote5_tc_edge->edge_inv = remote5_remote3_tc_edge;
	remote3_remote6_tc_edge->edge_inv = remote6_remote3_tc_edge;
	remote3_remote7_tc_edge->edge_inv = remote7_remote3_tc_edge;

	remote4_local_tc_edge->edge_inv = local_remote4_tc_edge;
	remote4_remote1_tc_edge->edge_inv = remote1_remote4_tc_edge;
	remote4_remote2_tc_edge->edge_inv = remote2_remote4_tc_edge;
	remote4_remote3_tc_edge->edge_inv = remote3_remote4_tc_edge;
	remote4_remote5_tc_edge->edge_inv = remote5_remote4_tc_edge;
	remote4_remote6_tc_edge->edge_inv = remote6_remote4_tc_edge;
	remote4_remote7_tc_edge->edge_inv = remote7_remote4_tc_edge;

	remote5_local_tc_edge->edge_inv = local_remote5_tc_edge;
	remote5_remote1_tc_edge->edge_inv = remote1_remote5_tc_edge;
	remote5_remote2_tc_edge->edge_inv = remote2_remote5_tc_edge;
	remote5_remote3_tc_edge->edge_inv = remote3_remote5_tc_edge;
	remote5_remote4_tc_edge->edge_inv = remote4_remote5_tc_edge;
	remote5_remote6_tc_edge->edge_inv = remote6_remote5_tc_edge;
	remote5_remote7_tc_edge->edge_inv = remote7_remote5_tc_edge;

	remote6_local_tc_edge->edge_inv = local_remote6_tc_edge;
	remote6_remote1_tc_edge->edge_inv = remote1_remote6_tc_edge;
	remote6_remote2_tc_edge->edge_inv = remote2_remote6_tc_edge;
	remote6_remote3_tc_edge->edge_inv = remote3_remote6_tc_edge;
	remote6_remote4_tc_edge->edge_inv = remote4_remote6_tc_edge;
	remote6_remote5_tc_edge->edge_inv = remote5_remote6_tc_edge;
	remote6_remote7_tc_edge->edge_inv = remote7_remote6_tc_edge;

	remote7_local_tc_edge->edge_inv = local_remote7_tc_edge;
	remote7_remote1_tc_edge->edge_inv = remote1_remote7_tc_edge;
	remote7_remote2_tc_edge->edge_inv = remote2_remote7_tc_edge;
	remote7_remote3_tc_edge->edge_inv = remote3_remote7_tc_edge;
	remote7_remote4_tc_edge->edge_inv = remote4_remote7_tc_edge;
	remote7_remote5_tc_edge->edge_inv = remote5_remote7_tc_edge;
	remote7_remote6_tc_edge->edge_inv = remote6_remote7_tc_edge;
}

void test_olsr_init_tc_v2(void)
{
	ipv6_addr_t ipv6_addr_arr[NETDEV_NUM];
	union olsr_ip_addr local_addr_ptr, remote1_addr_ptr, remote2_addr_ptr, remote3_addr_ptr, remote4_addr_ptr, remote5_addr_ptr, remote6_addr_ptr, remote7_addr_ptr;
	union olsr_ip_addr remote8_addr_ptr, remote9_addr_ptr, remote10_addr_ptr, remote11_addr_ptr, remote12_addr_ptr, remote13_addr_ptr, remote14_addr_ptr;

	struct tc_entry *test_tc_myself, *remote1_tc_ptr, *remote2_tc_ptr, *remote3_tc_ptr, *remote4_tc_ptr, *remote5_tc_ptr, *remote6_tc_ptr, *remote7_tc_ptr;
	struct tc_entry *remote8_tc_ptr, *remote9_tc_ptr, *remote10_tc_ptr, *remote11_tc_ptr, *remote12_tc_ptr, *remote13_tc_ptr, *remote14_tc_ptr;

	struct tc_edge_entry *local_tc_edge, *remote1_tc_edge, *remote2_tc_edge, *remote3_tc_edge, *remote4_tc_edge, *remote5_tc_edge, *remote6_tc_edge, *remote7_tc_edge;

	memset(ipv6_addr_arr, 0, sizeof(ipv6_addr_arr));
	avl_init(&test_tc_tree, avl_comp_default);

	Ipv6_Addr_Aton(NETDEV_LOCAL_IPV6, &ipv6_addr_arr[0]);
	Ipv6_Addr_Aton(NETDEV_REMOTE1_IPV6, &ipv6_addr_arr[1]);
	Ipv6_Addr_Aton(NETDEV_REMOTE2_IPV6, &ipv6_addr_arr[2]);
	Ipv6_Addr_Aton(NETDEV_REMOTE3_IPV6, &ipv6_addr_arr[3]);
	Ipv6_Addr_Aton(NETDEV_REMOTE4_IPV6, &ipv6_addr_arr[4]);
	Ipv6_Addr_Aton(NETDEV_REMOTE5_IPV6, &ipv6_addr_arr[5]);
	Ipv6_Addr_Aton(NETDEV_REMOTE6_IPV6, &ipv6_addr_arr[6]);
	Ipv6_Addr_Aton(NETDEV_REMOTE7_IPV6, &ipv6_addr_arr[7]);
	Ipv6_Addr_Aton(NETDEV_REMOTE8_IPV6, &ipv6_addr_arr[8]);
	Ipv6_Addr_Aton(NETDEV_REMOTE9_IPV6, &ipv6_addr_arr[9]);
	Ipv6_Addr_Aton(NETDEV_REMOTE10_IPV6, &ipv6_addr_arr[10]);
	Ipv6_Addr_Aton(NETDEV_REMOTE11_IPV6, &ipv6_addr_arr[11]);
	Ipv6_Addr_Aton(NETDEV_REMOTE12_IPV6, &ipv6_addr_arr[12]);
	Ipv6_Addr_Aton(NETDEV_REMOTE13_IPV6, &ipv6_addr_arr[13]);
	Ipv6_Addr_Aton(NETDEV_REMOTE14_IPV6, &ipv6_addr_arr[14]);

	memcpy(&local_addr_ptr.v6, &ipv6_addr_arr[0], sizeof(union olsr_ip_addr));
	memcpy(&remote1_addr_ptr.v6, &ipv6_addr_arr[1], sizeof(union olsr_ip_addr));
	memcpy(&remote2_addr_ptr.v6, &ipv6_addr_arr[2], sizeof(union olsr_ip_addr));
	memcpy(&remote3_addr_ptr.v6, &ipv6_addr_arr[3], sizeof(union olsr_ip_addr));
	memcpy(&remote4_addr_ptr.v6, &ipv6_addr_arr[4], sizeof(union olsr_ip_addr));
	memcpy(&remote5_addr_ptr.v6, &ipv6_addr_arr[5], sizeof(union olsr_ip_addr));
	memcpy(&remote6_addr_ptr.v6, &ipv6_addr_arr[6], sizeof(union olsr_ip_addr));
	memcpy(&remote7_addr_ptr.v6, &ipv6_addr_arr[7], sizeof(union olsr_ip_addr));
	memcpy(&remote8_addr_ptr.v6, &ipv6_addr_arr[8], sizeof(union olsr_ip_addr));
	memcpy(&remote9_addr_ptr.v6, &ipv6_addr_arr[9], sizeof(union olsr_ip_addr));
	memcpy(&remote10_addr_ptr.v6, &ipv6_addr_arr[10], sizeof(union olsr_ip_addr));
	memcpy(&remote11_addr_ptr.v6, &ipv6_addr_arr[11], sizeof(union olsr_ip_addr));
	memcpy(&remote12_addr_ptr.v6, &ipv6_addr_arr[12], sizeof(union olsr_ip_addr));
	memcpy(&remote13_addr_ptr.v6, &ipv6_addr_arr[13], sizeof(union olsr_ip_addr));
	memcpy(&remote14_addr_ptr.v6, &ipv6_addr_arr[14], sizeof(union olsr_ip_addr));

	test_tc_myself = test_olsr_add_tc_entry(&local_addr_ptr);
	remote1_tc_ptr = test_olsr_add_tc_entry(&remote1_addr_ptr);
	remote2_tc_ptr = test_olsr_add_tc_entry(&remote2_addr_ptr);
	remote3_tc_ptr = test_olsr_add_tc_entry(&remote3_addr_ptr);
	remote4_tc_ptr = test_olsr_add_tc_entry(&remote4_addr_ptr);
	remote5_tc_ptr = test_olsr_add_tc_entry(&remote5_addr_ptr);
	remote6_tc_ptr = test_olsr_add_tc_entry(&remote6_addr_ptr);
	remote7_tc_ptr = test_olsr_add_tc_entry(&remote7_addr_ptr);
	remote8_tc_ptr = test_olsr_add_tc_entry(&remote8_addr_ptr);
	remote9_tc_ptr = test_olsr_add_tc_entry(&remote9_addr_ptr);
	remote10_tc_ptr = test_olsr_add_tc_entry(&remote10_addr_ptr);
	remote11_tc_ptr = test_olsr_add_tc_entry(&remote11_addr_ptr);
	remote12_tc_ptr = test_olsr_add_tc_entry(&remote12_addr_ptr);
	remote13_tc_ptr = test_olsr_add_tc_entry(&remote13_addr_ptr);
	remote14_tc_ptr = test_olsr_add_tc_entry(&remote14_addr_ptr);

	struct tc_edge_entry *local_remote1_tc_edge, *local_remote2_tc_edge, *local_remote3_tc_edge, *local_remote4_tc_edge;
	// local的edge_tree
	local_remote1_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote1_addr_ptr, 1);
	local_remote2_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote2_addr_ptr, 2);
	local_remote3_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote3_addr_ptr, 3);
	local_remote4_tc_edge = test_olsr_add_tc_edge_entry(test_tc_myself, &remote4_addr_ptr, 4);

	struct tc_edge_entry *remote1_local_tc_edge, *remote1_remote2_tc_edge, *remote1_remote12_tc_edge;
	// remote1的edge_tree
	remote1_local_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &local_addr_ptr, 8);
	remote1_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote2_addr_ptr, 9);
	remote1_remote12_tc_edge = test_olsr_add_tc_edge_entry(remote1_tc_ptr, &remote12_addr_ptr, 10);

	struct tc_edge_entry *remote2_local_tc_edge, *remote2_remote1_tc_edge, *remote2_remote5_tc_edge, *remote2_remote9_tc_edge;
	// remote2的edge_tree
	remote2_local_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &local_addr_ptr, 15);
	remote2_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote1_addr_ptr, 16);
	remote2_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote5_addr_ptr, 17);
	remote2_remote9_tc_edge = test_olsr_add_tc_edge_entry(remote2_tc_ptr, &remote9_addr_ptr, 18);

	struct tc_edge_entry *remote3_local_tc_edge;
	// remote3的edge_tree
	remote3_local_tc_edge = test_olsr_add_tc_edge_entry(remote3_tc_ptr, &local_addr_ptr, 15);

	struct tc_edge_entry *remote4_local_tc_edge, *remote4_remote5_tc_edge;
	// remote4的edge_tree
	remote4_local_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &local_addr_ptr, 15);
	remote4_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote4_tc_ptr, &remote5_addr_ptr, 19);

	struct tc_edge_entry *remote5_remote2_tc_edge, *remote5_remote4_tc_edge, *remote5_remote6_tc_edge, *remote5_remote9_tc_edge;
	// remote5的edge_tree
	remote5_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote2_addr_ptr, 17);
	remote5_remote4_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote4_addr_ptr, 19);
	remote5_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote6_addr_ptr, 20);
	remote5_remote9_tc_edge = test_olsr_add_tc_edge_entry(remote5_tc_ptr, &remote9_addr_ptr, 21);

	struct tc_edge_entry *remote6_remote5_tc_edge, *remote6_remote7_tc_edge, *remote6_remote8_tc_edge;
	// remote6的edge_tree
	remote6_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote5_addr_ptr, 20);
	remote6_remote7_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote7_addr_ptr, 21);
	remote6_remote8_tc_edge = test_olsr_add_tc_edge_entry(remote6_tc_ptr, &remote8_addr_ptr, 18);

	struct tc_edge_entry *remote7_remote6_tc_edge;
	// remote7的edge_tree
	remote7_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote7_tc_ptr, &remote6_addr_ptr, 21);

	struct tc_edge_entry *remote8_remote6_tc_edge, *remote8_remote14_tc_edge;
	// remote8的edge_tree
	remote8_remote6_tc_edge = test_olsr_add_tc_edge_entry(remote8_tc_ptr, &remote6_addr_ptr, 15);
	remote8_remote14_tc_edge = test_olsr_add_tc_edge_entry(remote8_tc_ptr, &remote14_addr_ptr, 19);

	struct tc_edge_entry *remote9_remote2_tc_edge, *remote9_remote5_tc_edge, *remote9_remote10_tc_edge, *remote9_remote11_tc_edge;
	// remote9的edge_tree
	remote9_remote2_tc_edge = test_olsr_add_tc_edge_entry(remote9_tc_ptr, &remote2_addr_ptr, 17);
	remote9_remote5_tc_edge = test_olsr_add_tc_edge_entry(remote9_tc_ptr, &remote5_addr_ptr, 19);
	remote9_remote10_tc_edge = test_olsr_add_tc_edge_entry(remote9_tc_ptr, &remote10_addr_ptr, 20);
	remote9_remote11_tc_edge = test_olsr_add_tc_edge_entry(remote9_tc_ptr, &remote11_addr_ptr, 21);

	struct tc_edge_entry *remote10_remote9_tc_edge;
	// remote10的edge_tree
	remote10_remote9_tc_edge = test_olsr_add_tc_edge_entry(remote10_tc_ptr, &remote9_addr_ptr, 21);

	struct tc_edge_entry *remote11_remote9_tc_edge;
	// remote11的edge_tree
	remote11_remote9_tc_edge = test_olsr_add_tc_edge_entry(remote11_tc_ptr, &remote9_addr_ptr, 21);

	struct tc_edge_entry *remote12_remote1_tc_edge, *remote12_remote13_tc_edge;
	// remote12的edge_tree
	remote12_remote1_tc_edge = test_olsr_add_tc_edge_entry(remote12_tc_ptr, &remote1_addr_ptr, 15);
	remote12_remote13_tc_edge = test_olsr_add_tc_edge_entry(remote12_tc_ptr, &remote13_addr_ptr, 19);

	struct tc_edge_entry *remote13_remote12_tc_edge;
	// remote13的edge_tree
	remote13_remote12_tc_edge = test_olsr_add_tc_edge_entry(remote13_tc_ptr, &remote12_addr_ptr, 21);

	struct tc_edge_entry *remote14_remote8_tc_edge;
	// remote14的edge_tree
	remote14_remote8_tc_edge = test_olsr_add_tc_edge_entry(remote14_tc_ptr, &remote8_addr_ptr, 21);

	// 相互链接inv_edge
	local_remote1_tc_edge->edge_inv = remote1_local_tc_edge;
	local_remote2_tc_edge->edge_inv = remote2_local_tc_edge;
	local_remote3_tc_edge->edge_inv = remote3_local_tc_edge;
	local_remote4_tc_edge->edge_inv = remote4_local_tc_edge;

	remote1_local_tc_edge->edge_inv = local_remote1_tc_edge;
	remote1_remote2_tc_edge->edge_inv = remote2_remote1_tc_edge;
	remote1_remote12_tc_edge->edge_inv = remote12_remote1_tc_edge;

	remote2_local_tc_edge->edge_inv = local_remote2_tc_edge;
	remote2_remote1_tc_edge->edge_inv = remote1_remote2_tc_edge;
	remote2_remote9_tc_edge->edge_inv = remote9_remote2_tc_edge;
	remote2_remote5_tc_edge->edge_inv = remote5_remote2_tc_edge;

	remote3_local_tc_edge->edge_inv = local_remote3_tc_edge;

	remote4_local_tc_edge->edge_inv = local_remote4_tc_edge;
	remote4_remote5_tc_edge->edge_inv = remote5_remote4_tc_edge;

	remote5_remote2_tc_edge->edge_inv = remote2_remote5_tc_edge;
	remote5_remote4_tc_edge->edge_inv = remote4_remote5_tc_edge;
	remote5_remote6_tc_edge->edge_inv = remote6_remote5_tc_edge;
	remote5_remote9_tc_edge->edge_inv = remote9_remote5_tc_edge;

	remote6_remote5_tc_edge->edge_inv = remote5_remote6_tc_edge;
	remote6_remote7_tc_edge->edge_inv = remote7_remote6_tc_edge;
	remote6_remote8_tc_edge->edge_inv = remote8_remote6_tc_edge;

	remote7_remote6_tc_edge->edge_inv = remote6_remote7_tc_edge;

	remote8_remote6_tc_edge->edge_inv = remote6_remote8_tc_edge;
	remote8_remote14_tc_edge->edge_inv = remote14_remote8_tc_edge;

	remote9_remote2_tc_edge->edge_inv = remote2_remote9_tc_edge;
	remote9_remote5_tc_edge->edge_inv = remote5_remote9_tc_edge;
	remote9_remote10_tc_edge->edge_inv = remote10_remote9_tc_edge;
	remote9_remote11_tc_edge->edge_inv = remote11_remote9_tc_edge;

	remote10_remote9_tc_edge->edge_inv = remote9_remote10_tc_edge;

	remote11_remote9_tc_edge->edge_inv = remote9_remote11_tc_edge;

	remote12_remote1_tc_edge->edge_inv = remote1_remote12_tc_edge;
	remote12_remote13_tc_edge->edge_inv = remote13_remote12_tc_edge;

	remote13_remote12_tc_edge->edge_inv = remote12_remote13_tc_edge;

	remote14_remote8_tc_edge->edge_inv = remote8_remote14_tc_edge;
}
/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
