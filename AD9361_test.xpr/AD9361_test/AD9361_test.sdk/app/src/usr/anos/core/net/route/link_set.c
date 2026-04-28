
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
#include <assert.h>
#include "common/list.h"
#include "defs.h"
#include "link_set.h"
#include "hysteresis.h"
#include "mid_set.h"
#include "mpr.h"
#include "neighbor_table.h"
#include "olsr.h"
// #include "log.h"
#include "scheduler.h"
#include "olsr_spf.h"
#include "net_olsr.h"
#include "ipcalc.h"
#include "lq_plugin.h"
#include "interfacenet.h"

/* head node for all link sets */
// link_entry条目链表的头节点即哨兵位节点
struct list_node link_entry_head;

bool link_changes; /* is set if changes occur in MPRS set */

void signal_link_changes(bool val)
{ /* XXX ugly */
	link_changes = val;
}

/* Prototypes. */
static int check_link_status(const struct hello_message *message, const struct interface_olsr *in_if);
static struct link_entry *add_link_entry(const union olsr_ip_addr *, const union olsr_ip_addr *, const union olsr_ip_addr *,
										 olsr_reltime, olsr_reltime, const struct interface_olsr *);
static int get_neighbor_status(const union olsr_ip_addr *);
static void olsr_expire_link_sym_timer(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context);

void olsr_init_link_set(void)
{

	/* Init list head */
	list_head_init(&link_entry_head);
}

/**
 * This function resets all links to lost, so that
 * a final "lost all links" hello can be generated to
 * tell your neighbors that you are gone now.
 */
// 暂时没用到
void olsr_reset_all_links(void)
{
	struct link_entry *link;

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{
		link->ASYM_time = g_olsrNowTime - 1;

		// ANOS_Olsr_Timer_Del(&link->link_sym_timer);
		if (link->link_sym_timer != NULL)
		{
			anos_twtim_del(link->link_sym_timer);
			link->link_sym_timer = NULL;
		}

		link->neighbor->is_mpr = false;
		link->neighbor->status = NOT_SYM;
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link)

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{
		olsr_expire_link_sym_timer(ANOS_NULL, link);
		olsr_clear_hello_lq(link);
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link)
}

/**
 * Get the status of a link. The status is based upon different
 * timeouts in the link entry.
 *
 * @param entry link entry
 * @return the link status of the link
 */
// 通过传进来的link_entry,查看该link的链路状态
int lookup_link_status(const struct link_entry *entry)
{

	// link链表为空或者是link_entry指针为空,返回该链路描述符的链路状态是UNSPEC_LINK
	if (entry == NULL || list_is_empty(&link_entry_head))
	{
		return UNSPEC_LINK;
	}

	/*
	 * Hysteresis
	 */
	// 目前olsr配置中lq为0,则use_hysteresis为0
	// 暂时不用
	if (olsr_cnf->use_hysteresis)
	{

		/*
		 * if L_LOST_LINK_time is not expired, the link is advertised
		 * with a link type of LOST_LINK.
		 */

		if (!TIMED_OUT(entry->L_LOST_LINK_time))
		{
			// 如果该链路的lost状态还没到期,说明该链路条目还是LOST_LINK状态
			return LOST_LINK;
		}

		/*
		 * otherwise, if L_LOST_LINK_time is expired and L_link_pending
		 * is set to "true", the link SHOULD NOT be advertised at all;
		 */
		if (entry->L_link_pending == 1)
		{
#ifndef NODEBUG
			struct ipaddr_str buf;
			OLSR_PRINTF(3, "HYST[%s]: Setting to HIDE\n\r", olsr_ip_to_string(&buf, &entry->neighbor_iface_addr));
#endif /* NODEBUG */
			return HIDE_LINK;
		}

		/*
		 * otherwise, if L_LOST_LINK_time is expired and L_link_pending
		 * is set to "false", the link is advertised as described
		 * previously in section 6.
		 */
	}

	// 查看该链路条目的对称链路定时器是否存在,如果存在,表示该链路条目是对称链路
	if (entry->link_sym_timer)
	// if (entry->link_sym_timer.m_ocallbackFun_ptr)
	{
		return SYM_LINK;
	}

	// 查看该链路条目的非对称链路时间(绝对时间,即非对称链路结束时间),如果没超时,表示还是非对称链路
	if (!TIMED_OUT(entry->ASYM_time))
	{
		// ASYM_time大于g_olsrNowTime,表示还未结束,即非对称时间还没到期,肯定是ASYM_LINK状态
		return ASYM_LINK;
	}

	return LOST_LINK;
}

/**
 * Find the "best" link status to a neighbor
 *
 * @param address the address to check for
 * @return SYM_LINK if a symmetric link exists 0 if not
 */
static int
get_neighbor_status(const union olsr_ip_addr *address)
{
	const union olsr_ip_addr *main_addr;
	struct interface_olsr *ifs;

	/* Find main address */
	if (!(main_addr = mid_lookup_main_addr(address)))
		main_addr = address;

	/* Loop trough local interfaces to check all possebilities */
	for (ifs = ifnet; ifs != NULL; ifs = ifs->int_next)
	{
		struct mid_address *aliases;
		struct link_entry *lnk = lookup_link_entry(main_addr, NULL, ifs);

		if (lnk != NULL)
		{
			if (lookup_link_status(lnk) == SYM_LINK)
				return SYM_LINK;
		}

		/* Get aliases */
		for (aliases = mid_lookup_aliases(main_addr); aliases != NULL; aliases = aliases->next_alias)
		{

			lnk = lookup_link_entry(&aliases->alias, NULL, ifs);
			if (lnk && (lookup_link_status(lnk) == SYM_LINK))
			{
				return SYM_LINK;
			}
		}
	}

	return 0;
}

/**
 * Find best link to a neighbor
 */
struct link_entry *
get_best_link_to_neighbor(const union olsr_ip_addr *remote)
{
	const union olsr_ip_addr *main_addr;
	struct link_entry *walker, *good_link, *backup_link;
	struct interface_olsr *tmp_if;
	int curr_metric = MAX_IF_METRIC;
	olsr_linkcost curr_lcost = LINK_COST_BROKEN;
	olsr_linkcost tmp_lc;

	/* main address lookup */
	main_addr = mid_lookup_main_addr(remote);

	/* "remote" *already is* the main address */
	if (!main_addr)
	{
		main_addr = remote;
	}

	/* we haven't selected any links, yet */
	good_link = NULL;
	backup_link = NULL;

	/* loop through all links that we have */
	OLSR_FOR_ALL_LINK_ENTRIES(walker)
	{

		/* if this is not a link to the neighour in question, skip */
		if (!ipequal(&walker->neighbor->neighbor_main_addr, main_addr))
			continue;

		if (olsr_cnf->lq_level == 0)
		{

			/*
			 * handle the non-LQ, RFC-compliant case
			 */

			/*
			 * find the interface for the link.
			 * we select the link with the best local interface metric.
			 */
			tmp_if = walker->if_name ? if_ifwithname(walker->if_name) : if_ifwithaddr(&walker->local_iface_addr);

			if (!tmp_if)
			{
				continue;
			}

			/*
			 * is this interface better than anything we had before ?
			 * use the requested remote interface address as a tie-breaker
			 */
			if ((tmp_if->int_metric < curr_metric) || ((tmp_if->int_metric == curr_metric) && ipequal(&walker->local_iface_addr, remote)))
			{

				/* memorize the interface's metric */
				curr_metric = tmp_if->int_metric;

				/* prefer symmetric links over asymmetric links */
				if (lookup_link_status(walker) == SYM_LINK)
				{
					good_link = walker;
				}
				else
				{
					backup_link = walker;
				}
			}
		}
		else
		{

			/*
			 * handle the LQ, non-RFC compliant case.
			 */

			/* get the link cost */
			tmp_lc = walker->linkcost;

			/*
			 * is this link better than anything we had before ?
			 * use the requested remote interface address as a tie-breaker.
			 */
			if ((tmp_lc < curr_lcost) || ((tmp_lc == curr_lcost) && ipequal(&walker->local_iface_addr, remote)))
			{

				/* memorize the link quality */
				curr_lcost = tmp_lc;

				/* prefer symmetric links over asymmetric links */
				if (lookup_link_status(walker) == SYM_LINK)
				{
					good_link = walker;
				}
				else
				{
					backup_link = walker;
				}
			}
		}
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(walker);

	/*
	 * if we haven't found any symmetric links, try to return an asymmetric link.
	 */
	return good_link ? good_link : backup_link;
}

static void
set_loss_link_multiplier(struct link_entry *entry)
{
	struct interface_olsr *inter;
	struct olsr_if *cfg_inter;
	struct olsr_lq_mult *mult;
	uint32_t val = 0;
	union olsr_ip_addr null_addr;
	struct ipaddr_str buf;

	/* find the interface for the link */
	assert(entry->if_name);
	inter = if_ifwithname(entry->if_name);

	/* find the interface configuration for the interface */
	for (cfg_inter = olsr_cnf->interfaces; cfg_inter; cfg_inter = cfg_inter->next)
	{
		if (cfg_inter->interf == inter)
		{
			break;
		}
	}
	assert(cfg_inter);

	/* create a null address for comparison */
	memset(&null_addr, 0, sizeof(union olsr_ip_addr));

	/* loop through the multiplier entries */
	for (mult = cfg_inter->cnf->lq_mult; mult != NULL; mult = mult->next)
	{

		/*
		 * use the default multiplier only if there isn't any entry that
		 * has a matching IP address.
		 */
		if ((ipequal(&mult->addr, &null_addr) && val == 0) || ipequal(&mult->addr, &entry->neighbor_iface_addr))
		{
			val = mult->value;
		}
	}

	/* if we have not found an entry, then use the default multiplier */
	if (val == 0)
	{
		val = LINK_LOSS_MULTIPLIER;
	}

	/* store the multiplier */
	entry->loss_link_multiplier = val;

	OLSR_PRINTF(1, "Set linkloss multiplier for %s on %s to %d\n\r",
				olsr_ip_to_string(&buf, &entry->neighbor_iface_addr), cfg_inter->name, val);
}

/*
 * Delete, unlink and free a link entry.
 */
static void
olsr_delete_link_entry(struct link_entry *link)
{
	struct tc_edge_entry *tc_edge;

	/* delete tc edges we made for SPF */
	tc_edge = olsr_lookup_tc_edge(tc_myself, &link->neighbor_iface_addr);
	if (tc_edge != NULL)
	{
		olsr_delete_tc_edge_entry(tc_edge);
	}

	/* Delete neighbor entry */
	if (link->neighbor->linkcount == 1)
	{
		olsr_delete_neighbor_table(&link->neighbor->neighbor_main_addr);
	}
	else
	{
		link->neighbor->linkcount--;
	}

	/* Kill running timers */
	// ANOS_Olsr_Timer_Del(&link->link_timer);

	// ANOS_Olsr_Timer_Del(&link->link_sym_timer);

	// ANOS_Olsr_Timer_Del(&link->link_hello_timer);

	// ANOS_Olsr_Timer_Del(&link->link_loss_timer);

	if (link->link_timer != ANOS_NULL)
	{
		anos_twtim_del(link->link_timer);
		link->link_timer = ANOS_NULL;
	}

	if (link->link_sym_timer != ANOS_NULL)
	{
		anos_twtim_del(link->link_sym_timer);
		link->link_sym_timer = ANOS_NULL;
	}
	if (link->link_hello_timer != ANOS_NULL)
	{
		anos_twtim_del(link->link_hello_timer);
		link->link_hello_timer = ANOS_NULL;
	}
	if (link->link_loss_timer != ANOS_NULL)
	{
		anos_twtim_del(link->link_loss_timer);
		link->link_loss_timer = ANOS_NULL;
	}

	list_remove(&link->link_list);

	free(link->if_name);
	free(link);

	changes_neighborhood = true;
}

/**
 * Delete all link entries matching a given interface address.
 */
void olsr_delete_link_entry_by_ip(const union olsr_ip_addr *int_addr)
{
	struct link_entry *link;

	if (list_is_empty(&link_entry_head))
	{
		return;
	}

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{
		if (ipequal(int_addr, &link->local_iface_addr))
		{
			olsr_delete_link_entry(link);
		}
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link);
}

/**
 * Callback for the link loss timer.
 */
static void
olsr_expire_link_loss_timer(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct link_entry *link;

	link = (struct link_entry *)context;

	/* count the lost packet */
	olsr_update_packet_loss_worker(link, true);

	/* next timeout in 1.0 x htime */
	// olsr_change_timer(link->link_loss_timer, link->loss_helloint, OLSR_LINK_LOSS_JITTER, OLSR_TIMER_PERIODIC);
	// anos_olsr_change_timer(&link->link_loss_timer, link->loss_helloint, OLSR_TIMER_PERIODIC);
	anos_olsr_change_timer(link->link_loss_timer, link->loss_helloint);
}

/**
 * Callback for the link SYM timer.
 */
// 该对称链路定时器到期任务就是删除相关的一跳和二跳邻居
static void
olsr_expire_link_sym_timer(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct link_entry *link;

	link = (struct link_entry *)context;
	// link->link_sym_timer = NULL; /* be pedandic */

	// 如果该链路的先前状态都不是对称的,肯定不能销毁
	if (link->prev_status != SYM_LINK)
	{
		return;
	}

	// 获取链路条目的现在链路状态
	link->prev_status = lookup_link_status(link);
	// 更新邻居状态
	update_neighbor_status(link->neighbor, get_neighbor_status(&link->neighbor_iface_addr));
	changes_neighborhood = true;
}

/**
 * Callback for the link_hello timer.
 */
void olsr_expire_link_hello_timer(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct ipaddr_str buf;
	struct link_entry *link;

	link = (struct link_entry *)context;

	link->L_link_quality = olsr_hyst_calc_instability(link->L_link_quality);

	OLSR_PRINTF(1, "HYST[%s] HELLO timeout %f\n\r", olsr_ip_to_string(&buf, &link->neighbor_iface_addr), (double)link->L_link_quality);

	/* Update hello_timeout - NO SLACK THIS TIME */
	// olsr_change_timer(link->link_hello_timer, link->last_htime, OLSR_LINK_JITTER, OLSR_TIMER_PERIODIC);
	// anos_olsr_change_timer(&link->link_hello_timer, link->last_htime, OLSR_TIMER_PERIODIC);
	anos_olsr_change_timer(link->link_hello_timer, link->last_htime);
	/* Update hysteresis values */
	olsr_process_hysteresis(link);

	/* update neighbor status */
	update_neighbor_status(link->neighbor, get_neighbor_status(&link->neighbor_iface_addr));

	/* Update seqno - not mentioned in the RFC... kind of a hack.. */
	link->olsr_seqno++;
}

/**
 * Callback for the link timer.
 */
static void
olsr_expire_link_entry(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
	struct link_entry *link;

	link = (struct link_entry *)context;
	// link->link_timer = NULL; /* be pedandic */
	//  memset(&link->link_timer, 0, sizeof(anos_twtim_t));
	//  考虑下删除的处理
	olsr_delete_link_entry(link);
}

/**
 * Set the link expiration timer.
 */
// 初次调用时是创建链路条目到期定时器,以后再调用时是刷新
void anos_set_link_timer(struct link_entry *link, unsigned int rel_timer)
{
	struct ipaddr_str buf;

	OLSR_PRINTF(3, "reset link timer: %s = %u\n\r",
				olsr_ip_to_string(&buf, &link->neighbor_iface_addr),
				(unsigned int)(g_olsrNowTime + rel_timer / 1000));
	// 如果是节点刚初始化时,这时link_timer是个空指针

	// anos_set_timer(&link->link_timer, rel_timer, OLSR_LINK_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_link_entry, link, link, e_twtim_ctype_olsrLinkEntry, ANOS_NULL);
	anos_set_timer(&link->link_timer, OLSR_HELLO_OUTPUT_PERIOD * 6, OLSR_LINK_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_link_entry, link, link, e_twtim_ctype_olsrLinkEntry, ANOS_NULL); // 30tick
}

/**
 * Nothing mysterious here.
 * Adding a new link entry to the link set.
 *
 * @param local the local IP address
 * @param remote the remote IP address
 * @param remote_main the remote nodes main address 即message->source_addr
 * @param vtime the validity time of the entry 本地存储的有效时间ms  20s
 * @param htime the HELLO interval of the remote node 发送的间隔时间 ms 2s
 * @param local_if the local interface 本地接收到该包的olsr接口
 * @return the new link_entry
 */
// 在本地链路条目链表中查找是否存在该链路条目,存在则直接返回,
// 不存在则创建链路条目并加入到本地链路链表中,并初始化该链路条目的相应字段,并在本地邻居哈希表中查找是否存在该邻居,存在则链接上,
// 不存在则创建并初始化该邻居然后插入到邻居哈希表中,并与链路条目进行链接
static struct link_entry *
add_link_entry(const union olsr_ip_addr *local, const union olsr_ip_addr *remote, const union olsr_ip_addr *remote_main,
			   olsr_reltime vtime, olsr_reltime htime, const struct interface_olsr *local_if)
{
	struct link_entry *new_link;
	struct neighbor_entry *neighbor;
	struct link_entry *tmp_link_set;

	tmp_link_set = lookup_link_entry(remote, remote_main, local_if);
	if (tmp_link_set)
	{
		// 本地存在这样的一跳链路,更新本地链路(仅更新名字,如果名字变化的话),返回
		return tmp_link_set;
	}

	/*
	 * if there exists no link tuple with
	 * L_neighbor_iface_addr == Source Address
	 */

#ifdef DEBUG
	{
		struct ipaddr_str localbuf, rembuf;
		OLSR_PRINTF(1, "Adding %s=>%s to link set\n\r", olsr_ip_to_string(&localbuf, local), olsr_ip_to_string(&rembuf, remote));
	}
#endif /* DEBUG */

	/* a new tuple is created with... */
	// 本地没有相关链路信息,alloc一个新的
	new_link = olsr_malloc_link_entry("new link entry");

	/* copy if_name, if it is defined */
	// 如果本地olsr接口描述符名称存在,则填充链路条目的名称字段
	if (local_if->int_name)
	{
		size_t name_size = strlen(local_if->int_name) + 1;
		new_link->if_name = olsr_malloc(name_size, "target of if_name in new link entry");
		strscpy(new_link->if_name, local_if->int_name, name_size);
	}
	else
		new_link->if_name = NULL;

	/* shortcut to interface. XXX refcount */
	// 填充链路条目的本地olsr接口描述符
	new_link->inter = local_if;

	/*
	 * L_local_iface_addr = Address of the interface
	 * which received the HELLO message
	 */
	// 填充链路条目的本地接口地址
	new_link->local_iface_addr = *local;

	/* L_neighbor_iface_addr = Source Address */
	// 填充链路条目的远端接口地址
	new_link->neighbor_iface_addr = *remote;

	/* L_time = current time + validity time */
	// vtime=20000 对应大概是50s
	// anos_set_link_timer(new_link, vtime / 30);
	anos_set_link_timer(new_link, vtime); // 对应软件定时器的tick为30

	// 初次创建时给的是非对称链路,因为能收到对方的hello包,说明在本地看来,这条链路最起码先前状态是单向通的
	new_link->prev_status = ASYM_LINK;

	/* HYSTERESIS */
	// 暂时不用
	if (olsr_cnf->use_hysteresis)
	{
		new_link->L_link_pending = 1;
		new_link->L_LOST_LINK_time = GET_TIMESTAMP(vtime);
		olsr_update_hysteresis_hello(new_link, htime);
		new_link->last_htime = htime;
		new_link->olsr_seqno = 0;
		new_link->olsr_seqno_valid = false;
	}

	new_link->L_link_quality = 0.0;

	// 暂时不用
	if (olsr_cnf->lq_level > 0)
	{
		new_link->loss_helloint = htime;

		anos_set_timer(&new_link->link_loss_timer, htime + htime / 2, OLSR_LINK_LOSS_JITTER, OLSR_TIMER_PERIODIC,
					   olsr_expire_link_loss_timer, new_link, new_link, e_twtim_ctype_olsrLinkEntry, ANOS_NULL);

		set_loss_link_multiplier(new_link);
	}

	new_link->linkcost = LINK_COST_BROKEN;

	/* Add to queue */
	list_add_before(&link_entry_head, &new_link->link_list);

	/*
	 * Create the neighbor entry
	 */

	/* Neighbor MUST exist! */
	// 在本地邻居哈希表中查找一跳邻居条目
	neighbor = olsr_lookup_neighbor_table(remote_main);
	if (!neighbor)
	{
#ifdef DEBUG
		struct ipaddr_str buf;
		OLSR_PRINTF(3, "ADDING NEW NEIGHBOR ENTRY %s FROM LINK SET\n\r", olsr_ip_to_string(&buf, remote_main));
#endif /* DEBUG */
		// 如果不存在,创建并初始化邻居条目然后插入到本地邻居哈希表中
		neighbor = olsr_insert_neighbor_table(remote_main);
	}

	neighbor->linkcount++;
	// 在链路条目中链接该一条邻居
	new_link->neighbor = neighbor;

	return new_link;
}

/**
 * Lookup the status of a link.
 *
 * @param int_addr address of the remote interface
 * @return 1 of the link is symmertic 0 if not
 */
// 遍历本地link_entry链表,比对本地的link_entry中的邻居接口地址是否存在与int_addr地址相同的link_entry,并查看该link的状态
int check_neighbor_link(const union olsr_ip_addr *int_addr)
{
	struct link_entry *link;

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{
		// 从本地找到描述本地节点与int_addr所在远端节点之间的链路
		if (ipequal(int_addr, &link->neighbor_iface_addr))
		{
			// 查看该链路的链路状态
			return lookup_link_status(link);
		}
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link);

	// 本地没找到,即本地不存在这样的链路,直接返回UNSPEC_LINK
	return UNSPEC_LINK;
}

/**
 * Lookup a link entry
 *
 * @param remote the remote interface address
 * @param remote_main the remote nodes main address
 * @param local the local interface address
 * @return the link entry if found, NULL if not
 */
// 在本地链路链表中查找是否存在link的邻居接口地址是remote,link的本地接口地址是local的ip_addr,即本地链路链表中是否已经存在这样的一跳链路
struct link_entry *
lookup_link_entry(const union olsr_ip_addr *remote, const union olsr_ip_addr *remote_main, const struct interface_olsr *local)
{
	struct link_entry *link;

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{
		if (ipequal(remote, &link->neighbor_iface_addr) && (link->if_name ? !strcmp(link->if_name, local->int_name) : ipequal(&local->ip_addr, &link->local_iface_addr)))
		{
			/* check the remote-main address only if there is one given */
			if (NULL != remote_main && !ipequal(remote_main, &link->neighbor->neighbor_main_addr))
			{
				/* Neighbor has changed it's main_addr, update */
				struct ipaddr_str oldbuf, newbuf;

				OLSR_PRINTF(1, "Neighbor changed main_ip, updating %s -> %s\n\r",
							olsr_ip_to_string(&oldbuf, &link->neighbor->neighbor_main_addr), olsr_ip_to_string(&newbuf, remote_main));
				olsr_update_neighbor_main_addr(link->neighbor, remote_main);
			}
			return link;
		}
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link);

	return NULL;
}

/**
 * Update a link entry. This is the "main entrypoint" in
 * the link-sensing. This function is called from the HELLO
 * parser function. It makes sure a entry is updated or created.
 *
 * @param local the local IP address
 * @param remote the remote IP address
 * @param message the HELLO message
 * @param in_if the interface on which this HELLO was received
 * @return the link_entry struct describing this link entry
 */
struct link_entry *
update_link_entry(const union olsr_ip_addr *local, const union olsr_ip_addr *remote, const struct hello_message *message,
				  const struct interface_olsr *in_if)
{
	struct link_entry *entry;

	/* Add if not registered */
	entry = add_link_entry(local, remote, &message->source_addr, message->vtime, message->htime, in_if);

	// 更新该链路条目的vtime字段
	entry->vtime = message->vtime;
	/* Update ASYM_time */
	// 更新非对称链路到期时间
	entry->ASYM_time = GET_TIMESTAMP(message->vtime);

	// 从收到的hello包中获取邻居节点是本地节点的邻居节点的链路状态,更新给链路条目的prev_status字段
	entry->prev_status = check_link_status(message, in_if);

	switch (entry->prev_status)
	{
	case (LOST_LINK):
		// 如果该链路条目的prev_status是LOST_LINK状态,说明该hello包的源节点已经有一段时间收不到本节点发给他的hello包了,那我俩之间的链路就认为不存在了,销毁定时器
		// ANOS_Olsr_Timer_Del(&entry->link_sym_timer);
		if (entry->link_sym_timer != ANOS_NULL)
		{
			anos_twtim_del(entry->link_sym_timer);
			entry->link_sym_timer = NULL;
		}

		break;
	case (SYM_LINK):
	// 如果该链路条目的prev_status状态是对称的,说明要继续刷新anos_set_timer和anos_set_link_timer吧？？？
	case (ASYM_LINK):

		// 如果该链路条目的prev_status状态是非对称的,如今我又收到该hello包中有邻居是本地节点自己,则说明我与该hello的源节点是一跳对称邻居,创建链路条目的对称链路定时器
		/* L_SYM_time = current time + validity time */
		// vtime:20000对应的时间差不多是50s,

		// anos_set_timer(&entry->link_sym_timer, message->vtime / 10, OLSR_LINK_SYM_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_link_sym_timer,
		// 			   entry, entry, e_twtim_ctype_olsrLinkEntry, ANOS_NULL);
		anos_set_timer(&entry->link_sym_timer, OLSR_HELLO_OUTPUT_PERIOD * 4, OLSR_LINK_SYM_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_link_sym_timer,
					   entry, entry, e_twtim_ctype_olsrLinkEntry, ANOS_NULL); // 20tick
																			  /* L_time = L_SYM_time + NEIGHB_HOLD_TIME */
																			  // 并刷新该链路条目的到期定时器
																			  // anos_set_link_timer(entry, (message->vtime + NEIGHB_HOLD_TIME * MSEC_PER_SEC) / 40);
		anos_set_link_timer(entry, (message->vtime + NEIGHB_HOLD_TIME * MSEC_PER_SEC));
		break;
	default:
		break;
	}

	/* L_time = max(L_time, L_ASYM_time) */
	// 只要能收到hello包,说明该链路就存在,刷新链路定时器
	if (entry->link_timer == ANOS_NULL || (0UL < entry->ASYM_time))
	{
		// vtime:20000对应的时间差不多是50s,
		// anos_set_link_timer(entry, (TIME_DUE(entry->ASYM_time)) / 60);
		anos_set_link_timer(entry, (TIME_DUE(entry->ASYM_time)));
	}

	/* Update hysteresis values */
	// 暂时不用
	if (olsr_cnf->use_hysteresis)
		olsr_process_hysteresis(entry);

	/* Update neighbor */
	update_neighbor_status(entry->neighbor, get_neighbor_status(remote));

	return entry;
}

/**
 * Function that updates all registered pointers to
 * one neighbor entry with another pointer
 * Used by MID updates.
 *
 * @param old the pointer to replace
 * @param new the pointer to use instead of "old"
 * @return the number of entries updated
 */
int replace_neighbor_link_set(const struct neighbor_entry *old, struct neighbor_entry *new)
{
	struct link_entry *link;
	int retval = 0;

	if (list_is_empty(&link_entry_head))
	{
		return retval;
	}

	OLSR_FOR_ALL_LINK_ENTRIES(link)
	{

		if (link->neighbor == old)
		{
			link->neighbor = new;
			retval++;
		}
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(link);

	return retval;
}

/**
 *Checks the link status to a neighbor by
 *looking in a received HELLO message.
 *
 *@param message the HELLO message to check
 *@param in_if the incoming interface
 *
 *@return the link status
 */
// 这个函数很重要,关系到是否是对称链路和对称邻居,通过比对收到的hello包中的邻居条目的地址和本地接收包的接口是否一致,来更新本地链路条目中的链路类型和链路条目中的邻居条目的邻居类型,即hello包交互
static int
check_link_status(const struct hello_message *message, const struct interface_olsr *in_if)
{
	int ret = UNSPEC_LINK;
	struct hello_neighbor *neighbors;

	neighbors = message->neighbors;
	// 遍历该hello包中的所有邻居节点
	while (neighbors)
	{

		/*
		 * Note: If a neigh has 2 cards we can reach, the neigh
		 * will send a Hello with the same IP mentined twice
		 */
		// 比较hello包中邻居链表的接口ip地址是否和本地接口ip地址相同,并且该邻居的链路状态不是UNSPEC_LINK
		if (ipequal(&neighbors->address, &in_if->ip_addr) &&
			neighbors->link != UNSPEC_LINK)
		{
			// 如果在hello包找到邻居节点是本地收到hello包的节点时,将该邻居节点的链路状态赋值给ret
			ret = neighbors->link;
			if (SYM_LINK == ret)
			{
				// 如果状态是对称链路,直接返回
				break;
			}
		}
		neighbors = neighbors->next;
	}

	return ret;
}

#ifndef NODEBUG
void olsr_print_link_set(void)
{
	/* The whole function makes no sense without it. */
	struct link_entry *walker;
	const int addrsize = olsr_cnf->ip_version == AF_INET ? (INET_ADDRSTRLEN - 1) : (INET6_ADDRSTRLEN - 1);

	//  OLSR_PRINTF(0, "\n\r--- %s ---------------------------------------------------- LINKS\n\r\n\r", olsr_wallclock_string());
	printf("%-*s  %-6s %-14s %s\n\r", addrsize, "IP address", "hyst", "      LQ      ", "ETX");

	OLSR_FOR_ALL_LINK_ENTRIES(walker)
	{

		struct ipaddr_str buf;
		struct lqtextbuffer lqbuffer1, lqbuffer2;
		printf("%-*s  %5.3f  %-14s %s\n\r", addrsize, olsr_ip_to_string(&buf, &walker->neighbor_iface_addr),
					(double)walker->L_link_quality,
					get_link_entry_text(walker, '/', &lqbuffer1),
					get_linkcost_text(walker->linkcost, false, &lqbuffer2));
	}
	OLSR_FOR_ALL_LINK_ENTRIES_END(walker);
}
#endif /* NODEBUG */

/*
 * called for every LQ HELLO message.
 * update the timeout with the htime value from the message
 */
void olsr_update_packet_loss_hello_int(struct link_entry *entry, olsr_reltime loss_hello_int)
{
	entry->loss_helloint = loss_hello_int;
}

void olsr_received_hello_handler(struct link_entry *entry)
{
	olsr_update_packet_loss_worker(entry, false);

	/* timeout for the first lost packet is 1.5 x htime */

	anos_set_timer(&entry->link_loss_timer, entry->loss_helloint + entry->loss_helloint / 2, OLSR_LINK_LOSS_JITTER,
				   OLSR_TIMER_PERIODIC, olsr_expire_link_loss_timer, entry, entry, e_twtim_ctype_olsrLinkEntry, ANOS_NULL);
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
