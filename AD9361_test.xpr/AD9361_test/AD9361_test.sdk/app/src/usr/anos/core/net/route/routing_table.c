
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org)
 * RIB implementation (c) 2007, Hannes Gredler (hannes@gredler.at)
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

#include "routing_table.h"
#include "ipcalc.h"
#include "defs.h"
#include "two_hop_neighbor_table.h"
#include "tc_set.h"
#include "mid_set.h"
#include "neighbor_table.h"
#include "olsr.h"
#include "link_set.h"
#include "common/avl.h"
#include "olsr_spf.h"
#include "net_olsr.h"

#include <assert.h>

/* Cookies */
struct olsr_cookie_info *rt_mem_cookie = NULL;
struct olsr_cookie_info *rtp_mem_cookie = NULL;

/*
 * Sven-Ola: if the current internet gateway is switched, the
 * NAT connection info is lost for any active TCP/UDP session.
 * For this reason, we do not want to switch if the advantage
 * is only minimal (cost of loosing all NATs is too high).
 * The following rt_path keeps track of the current inet gw.
 */
// 开发者选择了一种保守策略,避免因小幅性能提升而频繁切换网关
// NAT 和会话连续性:
// NAT 通常由网关设备维护,用于将内部私有 IP 地址映射到公共 IP 地址.如果网关切换,NAT 表不再有效,所有依赖 NAT 的连接(TCP/UDP 会话)会中断.
// 这种现象在动态网络(如无线 Mesh 网络)中尤为重要,因为拓扑变化频繁.
static struct rt_path *current_inetgw = NULL;

/* Root of our RIB */
struct avl_tree routingtree;

/*
 * Keep a version number for detecting outdated elements
 * in the per rt_entry rt_path subtree.
 */
unsigned int routingtree_version;

/**
 * Bump the version number of the routing tree.
 *
 * After route-insertion compare the version number of the routes
 * against the version number of the table.
 * This is a lightweight detection if a node or prefix went away,
 * rather than brute force old vs. new rt_entry comparision.
 */
/**
递增路由树的版本号
在路由插入操作后,通过比较路由项的版本号
和路由表的版本号来轻量级检测节点或前缀是否失效,
避免传统新旧路由项全量对比的暴力计算方式
*/
unsigned int
olsr_bump_routingtree_version(void)
{
	return routingtree_version++;
}

/**
 * avl_comp_ipv4_prefix
 *
 * compare two ipv4 prefixes.
 * first compare the prefixes, then
 *  then compare the prefix lengths.
 *
 * return 0 if there is an exact match and
 * -1 / +1 depending on being smaller or bigger.
 */
int avl_comp_ipv4_prefix(const void *prefix1, const void *prefix2)
{
	const struct olsr_ip_prefix *pfx1 = prefix1;
	const struct olsr_ip_prefix *pfx2 = prefix2;
	const uint32_t addr1 = anos_ntohl(pfx1->prefix.v4.s_addr);
	const uint32_t addr2 = anos_ntohl(pfx2->prefix.v4.s_addr);

	/* prefix */
	if (addr1 < addr2)
	{
		return -1;
	}
	if (addr1 > addr2)
	{
		return +1;
	}

	/* prefix length */
	if (pfx1->prefix_len < pfx2->prefix_len)
	{
		return -1;
	}
	if (pfx1->prefix_len > pfx2->prefix_len)
	{
		return +1;
	}

	return 0;
}

/**
 * avl_comp_ipv6_prefix
 *
 * compare two ipv6 prefixes.
 * first compare the prefixes, then
 *  then compare the prefix lengths.
 *
 * return 0 if there is an exact match and
 * -1 / +1 depending on being smaller or bigger.
 */
// 是一个比较函数,用于比较两个 IPv6地址,若地址相同,则比较前缀长度,若不相同,直接返回比较结果
int avl_comp_ipv6_prefix(const void *prefix1, const void *prefix2)
{
	int res;
	const struct olsr_ip_prefix *pfx1 = prefix1;
	const struct olsr_ip_prefix *pfx2 = prefix2;

	/* prefix */

	// 比较前十六字节,即地址全比较
	res = memcmp(&pfx1->prefix.v6, &pfx2->prefix.v6, 16);
	if (res != 0)
	{
		// 如果地址不同,直接返回比较结果,结束函数.
		return res;
	}
	/* prefix length */
	// 如果地址相同,则按 prefix_len 从小到大排序
	if (pfx1->prefix_len < pfx2->prefix_len)
	{
		return -1;
	}
	if (pfx1->prefix_len > pfx2->prefix_len)
	{
		return +1;
	}

	return 0;
}

/**
 * Initialize the routingtree and kernel change queues.
 */
void olsr_init_routing_table(void)
{
	OLSR_PRINTF(5, "RIB: init routing tree\n\r");

	/* the routing tree */
	// avl_init(&routingtree, avl_comp_prefix_default);
	routingtree_version = 0;

	/*
	 * Get some cookies for memory stats and memory recycling.
	 */
	// 初始化内存型cookies内存池rt_mem_cookie,用以存储rt_entry条目类型
	rt_mem_cookie = olsr_alloc_cookie("rt_entry", OLSR_COOKIE_TYPE_MEMORY);
	// 设置rt_mem_cookie内存池中的每个内存块的大小
	olsr_cookie_set_memory_size(rt_mem_cookie, sizeof(struct rt_entry));
	// 初始化内存型cookies内存池rtp_mem_cookie,用以存储rt_path条目类型
	rtp_mem_cookie = olsr_alloc_cookie("rt_path", OLSR_COOKIE_TYPE_MEMORY);
	// 设置rtp_mem_cookie内存池中的每个内存块的大小
	olsr_cookie_set_memory_size(rtp_mem_cookie, sizeof(struct rt_path));
}

/*
 * Check whether the prefix_len exists in the prefixarray,if not return 0
 */
int lengthisexisted(struct LengthArray *prefixarray, uint8_t prefix_len)
{
	for (int i = 0; i < prefixarray->size; i++)
	{
		if (prefixarray->lengths[i] == prefix_len)
			return 1; // exist
	}
	return 0; // not exist
}

/*
 * Add a prefix_len to LengthArray,the prefix_len can't repeat
 */
void prefix_add_to_lengtharray(struct LengthArray *prefixarray, uint8_t prefix_len)
{
	if (!lengthisexisted(prefixarray, prefix_len))
	{
		prefixarray->lengths[prefixarray->size] = prefix_len;
		prefixarray->size++;
	}
}

void prefix_descend_sort(struct LengthArray *prefixarray)
{
	for (int i = 1; i < prefixarray->size; i++)
	{
		for (int j = 0; j < prefixarray->size - i; j++)
		{
			if (prefixarray->lengths[j] < prefixarray->lengths[j + 1])
			{
				uint8_t temp = prefixarray->lengths[j];
				prefixarray->lengths[j] = prefixarray->lengths[j + 1];
				prefixarray->lengths[j + 1] = temp;
			}
		}
	}
}

// /**
//  * Look up a maxplen entry (= /32 or /128) in the routing table.
//  *
//  * @param dst the address of the entry
//  *
//  * @return a pointer to a rt_entry struct
//  * representing the route entry.
//  */
// struct rt_entry *
// olsr_lookup_routing_table(union olsr_ip_addr *dst)
// {
//   struct avl_node *rt_tree_node;
//   struct rt_entry *rt;
//   union olsr_ip_addr ieee_tmpmask;
//   struct olsr_ip_prefix *prefix = (struct olsr_ip_prefix *)malloc(sizeof(struct olsr_ip_prefix));
//   //  struct LengthArray prefixarray;
//   struct LengthArray *prefixarray = (struct LengthArray *)malloc(sizeof(struct LengthArray));

//   // for(int i = 0;i < ROUTE_ENTRY_PREFIX_LEN_MAX;i++)
//   // {
//   //   prefixarray.lengths[i] = 0;
//   // }
//   // prefixarray.size = 0;
//   OLSR_FOR_ALL_RT_ENTRIES(rt)
//   {

//     prefix_add_to_lengtharray(prefixarray, rt->rt_dst.prefix_len);
//   }
//   OLSR_FOR_ALL_RT_ENTRIES_END(rt);

//   // if(prefixarray->size > 1)
//   // {
//   //   prefix_descend_sort(prefixarray);
//   // }

//   // for(int i = 0 ;i < prefixarray->size;i++)
//   // {
//   // prefix_to_netmask(&(ieee_tmpmask.v6.u.Byte), 16, prefixarray.lengths[i]);
//   olsr_prefix_to_netmask(&ieee_tmpmask, olsr_cnf->maxplen);
//   for (int j = 0; j < 8; j++)
//   {
//     dst->v6.u.Word[j] = (dst->v6.u.Word[j]) & (ieee_tmpmask.v6.u.Word[j]);
//   }
//   prefix->prefix = *dst;
//   prefix->prefix_len = olsr_cnf->maxplen;

//   rt_tree_node = avl_find(&routingtree, prefix);
//   //   if(rt_tree_node != NULL)
//   //   break;
//   // }

//   return rt_tree_node ? rt_tree2rt(rt_tree_node) : NULL;
// }

/**
 * Look up a maxplen entry (= /32 or /128) in the routing table.
 *
 * @param dst the address of the entry
 *
 * @return a pointer to a rt_entry struct
 * representing the route entry.
 */
struct rt_entry *
olsr_lookup_routing_table(union olsr_ip_addr *dst)
{
	struct avl_node *rt_tree_node;
	struct olsr_ip_prefix prefix;

	prefix.prefix = *dst;
	prefix.prefix_len = olsr_cnf->maxplen;

	rt_tree_node = avl_find(&routingtree, &prefix);

	return rt_tree_node ? rt_tree2rt(rt_tree_node) : NULL;
}

/**
 * Update gateway/interface/etx/hopcount and the version for a route path.
 */
void olsr_update_rt_path(struct rt_path *rtp, struct tc_entry *tc, struct link_entry *link)
{

	rtp->rtp_version = routingtree_version;

	/* gateway */
	rtp->rtp_nexthop.gateway = link->neighbor_iface_addr;

	/* interface */
	rtp->rtp_nexthop.iif_index = link->inter->if_index;

	/* metric/etx */
	rtp->rtp_metric.hops = tc->hops;
	rtp->rtp_metric.cost = tc->path_cost;
}

/**
 * Alloc and key a new rt_entry.
 */
static struct rt_entry *
olsr_alloc_rt_entry(struct olsr_ip_prefix *prefix)
{
	union olsr_ip_addr ipv6_mask;
	struct rt_entry *rt = olsr_cookie_malloc(rt_mem_cookie);
	if (!rt)
	{
		return NULL;
	}

	memset(rt, 0, sizeof(*rt));

	/* Mark this entry as fresh (see process_routes.c:512) */
	rt->rt_nexthop.iif_index = -1;
	rt->rt_ip_create = false;

	/* set key and backpointer prior to tree insertion */
	olsr_prefix_to_netmask(&ipv6_mask, 60);
	for (int i = 0; i < 8; i++)
	{
		prefix->prefix.v6.u.Word[i] = ipv6_mask.v6.u.Word[i] & prefix->prefix.v6.u.Word[i];
	}
	rt->rt_dst = *prefix;

	rt->rt_tree_node.key = &rt->rt_dst;
	avl_insert(&routingtree, &rt->rt_tree_node, AVL_DUP_NO);

	/* init the originator subtree */
	avl_init(&rt->rt_path_tree, avl_comp_default);

	return rt;
}

// 对外的接口函数,调用内部的olsr_alloc_rt_entry函数
struct rt_entry *
olsr_alloc_rt_entry_extern(struct olsr_ip_prefix *prefix)
{
	return olsr_alloc_rt_entry(prefix);
}
// 对外的接口函数,返回路由树的根节点
struct avl_tree *olsr_get_routing_tree(void)
{
	return &routingtree;
}
/**
 * Alloc and key a new rt_path.
 */
// 本地alloc一个路由路径条目,填充一部分的成员信息,并将其插入到所在的tc条目中的prefix_tree子树中
static struct rt_path *
olsr_alloc_rt_path(struct tc_entry *tc, struct olsr_ip_prefix *prefix, uint8_t origin)
{
	struct rt_path *rtp = olsr_cookie_malloc(rtp_mem_cookie);

	if (!rtp)
	{
		return NULL;
	}

	memset(rtp, 0, sizeof(*rtp));

	// 填充路由路径条目的目的前缀地址
	rtp->rtp_dst = *prefix;

	/* set key and backpointer prior to tree insertion */
	rtp->rtp_prefix_tree_node.key = &rtp->rtp_dst;

	/* insert to the tc prefix tree */
	avl_insert(&tc->prefix_tree, &rtp->rtp_prefix_tree_node, AVL_DUP_NO);
	olsr_lock_tc_entry(tc);

	/* backlink to the owning tc entry */
	rtp->rtp_tc = tc;

	/* store the origin of the route */
	rtp->rtp_origin = origin;

	return rtp;
}

/**
 * Create a route entry for a given rt_path and
 * insert it into the global RIB tree.
 */
void olsr_insert_rt_path(struct rt_path *rtp, struct tc_entry *tc, struct link_entry *link)
{
	struct rt_entry *rt;
	struct avl_node *node;

	/*
	 * no unreachable routes please.
	 */
	if (tc->path_cost == ROUTE_COST_BROKEN)
	{
		return;
	}

	/*
	 * No bogus prefix lengths.
	 */
	if (rtp->rtp_dst.prefix_len > olsr_cnf->maxplen)
	{
		return;
	}

	/*
	 * first check if there is a route_entry for the prefix.
	 */
	node = avl_find(&routingtree, &rtp->rtp_dst);

	if (!node)
	{

		/* no route entry yet */
		rt = olsr_alloc_rt_entry(&rtp->rtp_dst);

		if (!rt)
		{
			return;
		}
	}
	else
	{
		rt = rt_tree2rt(node);
	}

	/* Now insert the rt_path to the owning rt_entry tree */
	rtp->rtp_originator = tc->addr;

	/* set key and backpointer prior to tree insertion */
	rtp->rtp_tree_node.key = &rtp->rtp_originator;

	/* insert to the route entry originator tree */
	avl_insert(&rt->rt_path_tree, &rtp->rtp_tree_node, AVL_DUP_NO);

	/* backlink to the owning route entry */
	rtp->rtp_rt = rt;

	/* update the version field and relevant parameters */
	olsr_update_rt_path(rtp, tc, link);
}

/**
 * Unlink and free a rt_path.
 */
// 将类型为rt_path的rtp从路由树rt_path_tree和前缀树prefix_tree中删除,并unlink回指的rt_entry和tc_entry,然后释放该rtp
void olsr_delete_rt_path(struct rt_path *rtp)
{

	/* remove from the originator tree */
	// 判断该rt_path是否属于一个rt_entry,如果属于的话,则这个rt_path一定在该rt_entry的路由树rt_path_tree中
	if (rtp->rtp_rt)
	{
		// 从rt_path_tree中删除该rt_path
		avl_delete(&rtp->rtp_rt->rt_path_tree, &rtp->rtp_tree_node);
		// 将该rt_path所属的rt_entry指针置空
		rtp->rtp_rt = NULL;
	}

	/* remove from the tc prefix tree */
	// 判断该rt_path是否回指了它的tc_entry,如果回指了的话,则这个rt_path一定在该tc_entry中的prefix_tree树中
	if (rtp->rtp_tc)
	{
		// 从该tc_entry的prefix_tree中删除该rt_path
		avl_delete(&rtp->rtp_tc->prefix_tree, &rtp->rtp_prefix_tree_node);
		olsr_unlock_tc_entry(rtp->rtp_tc);
		// 将该rt_path所属的tc_entry指针置空
		rtp->rtp_tc = NULL;
	}

	/* no current inet gw if the rt_path is removed */
	// 暂时不用关心
	if (current_inetgw == rtp)
	{
		current_inetgw = NULL;
	}

	// 将该rt_path回收到内存型cookies rtp_mem_cookie池中
	olsr_cookie_free(rtp_mem_cookie, rtp);
}

/**
 * Check if there is an interface or gateway change.
 */
// 判断两个rt_nexthop类型的nh1和nh2是否完全一样,只要不完全一样则返回true,只有完全一样才返回false
bool olsr_nh_change(const struct rt_nexthop *nh1, const struct rt_nexthop *nh2)
{
	if (!ipequal(&nh1->gateway, &nh2->gateway) || (nh1->iif_index != nh2->iif_index))
	{
		return true;
	}
	return false;
}

/**
 * Check if there is a hopcount change.
 */
bool olsr_hopcount_change(const struct rt_metric *met1, const struct rt_metric *met2)
{
	return (met1->hops != met2->hops);
}

/**
 * Depending if flat_metric is configured and the kernel fib operation
 * return the hopcount metric of a route.
 * For adds this is the metric of best route after olsr_rt_best() election,
 * for deletes this is the metric of the route that got stored in the rt_entry,
 * during route installation.
 */
uint8_t
olsr_fib_metric(const struct rt_metric *met)
{
	if (FIBM_CORRECT == olsr_cnf->fib_metric)
	{
		return met->hops;
	}
	return olsr_cnf->fib_metric_default;
}

/**
 * depending on the operation (add/chg/del) the nexthop
 * field from the route entry or best route path shall be used.
 */
const struct rt_nexthop *
olsr_get_nh(const struct rt_entry *rt)
{

	if (rt->rt_best)
	{

		/* this is a route add/chg - grab nexthop from the best route. */
		return &rt->rt_best->rtp_nexthop;
	}

	/* this is a route deletion - all routes are gone. */
	return &rt->rt_nexthop;
}

/**
 * compare two route paths.
 *
 * returns TRUE if the first path is better
 * than the second one, FALSE otherwise.
 */
// 通过比较rtp1和rtp2的etx hops originator的大小,选出哪一个更好
static bool
olsr_cmp_rtp(const struct rt_path *rtp1, const struct rt_path *rtp2, const struct rt_path *inetgw)
{
	olsr_linkcost etx1 = rtp1->rtp_metric.cost;
	olsr_linkcost etx2 = rtp2->rtp_metric.cost;
	if (inetgw == rtp1)
		etx1 *= olsr_cnf->lq_nat_thresh;
	if (inetgw == rtp2)
		etx2 *= olsr_cnf->lq_nat_thresh;

	/* etx comes first */
	// etx的优先级更高,若rtp1和rtp2的etx相同,则比较两者的hops,如果hops还相同,则比较两者的源地址
	if (etx1 < etx2)
	{
		return true;
	}
	if (etx1 > etx2)
	{
		return false;
	}

	/* hopcount is next tie breaker */
	if (rtp1->rtp_metric.hops < rtp2->rtp_metric.hops)
	{
		return true;
	}
	if (rtp1->rtp_metric.hops > rtp2->rtp_metric.hops)
	{
		return false;
	}

	/* originator (which is guaranteed to be unique) is final tie breaker */
	if (memcmp(&rtp1->rtp_originator, &rtp2->rtp_originator, olsr_cnf->ipsize) < 0)
	{
		return true;
	}

	return false;
}

/**
 * compare the best path of two route entries.
 *
 * returns TRUE if the first entry is better
 * than the second one, FALSE otherwise.
 */
bool olsr_cmp_rt(const struct rt_entry *rt1, const struct rt_entry *rt2)
{
	return olsr_cmp_rtp(rt1->rt_best, rt2->rt_best, NULL);
}

/**
 * run best route selection among a
 * set of identical prefixes.
 */
void olsr_rt_best(struct rt_entry *rt)
{
	/* grab the first entry */
	struct avl_node *node = avl_walk_first(&rt->rt_path_tree);

	assert(node != 0); /* should not happen */

	// 先将该rt_entry中的rt_path_tree树中的第一个rt_path视为最好的rt_path
	rt->rt_best = rtp_tree2rtp(node);

	/* walk all remaining originator entries */
	// 遍历rt_entry中的rt_path_tree树中剩下的每一个rt_path
	while ((node = avl_walk_next(node)))
	{
		struct rt_path *rtp = rtp_tree2rtp(node);

		if (olsr_cmp_rtp(rtp, rt->rt_best, current_inetgw))
		{
			// 类似于单程的冒泡排序,选出rt_entry中的rt_path_tree树中最好的rt_path
			rt->rt_best = rtp;
		}
	}

	if (0 == rt->rt_dst.prefix_len)
	{
		current_inetgw = rt->rt_best;
	}
}

/**
 * Insert a prefix into the prefix tree hanging off a lsdb (tc) entry.
 *
 * Check if the candidate route (we call this a rt_path) is known,
 * if not create it.
 * Upon post-SPF processing (if the node is reachable) the prefix
 * will be finally inserted into the global RIB.
 *
 *@param dst the destination
 *@param plen the prefix length
 *@param originator the originating router
 *@param origin the origin of the route
 *
 *@return the new rt_path struct
 */

// 首先根据originator地址,在tc_tree中根据键值(tc条目的ip地址)查找是否存在此tc条目,若不存在则创建,在根据地址dst和前缀长度plen合成的前缀地址长度后,
// 在tc条目的前缀树中查找是否存在键值(即前缀地址长度)&prefix的rt_path,
// 如果不存在,则创建该rt_path,并插入到tc_entry中的前缀树中,并返回刚刚创建的rt_path
// 如果存在,则直接返回该tc条目中的前缀树中的rt_path
struct rt_path *
olsr_insert_routing_table(union olsr_ip_addr *dst, int plen, union olsr_ip_addr *originator, int origin)
{
#ifdef DEBUG
	struct ipaddr_str dstbuf, origbuf;
#endif /* DEBUG */
	struct tc_entry *tc;
	struct rt_path *rtp;
	struct avl_node *node;
	struct olsr_ip_prefix prefix;

	/*
	 * No bogus prefix lengths.
	 */
	if (plen > olsr_cnf->maxplen)
	{
		return NULL;
	}

	/*
	 * For all routes we use the tc_entry as an hookup point.
	 * If the tc_entry is disconnected, i.e. has no edges it will not
	 * be explored during SPF run.
	 */
	// 对于olsr_lookup_tc_entry查找函数的封装,若在tc树中查不到,则直接创建一个tc条目
	tc = olsr_locate_tc_entry(originator);

	/*
	 * first check if there is a rt_path for the prefix.
	 */
	prefix.prefix = *dst;
	prefix.prefix_len = plen;

	// 在该tc条目的子树prefix_tree中(用来存储该tc条目所在的所有链路中被选作路由路径的rt_path)查找键值为前缀地址的rt_path
	node = avl_find(&tc->prefix_tree, &prefix);

	// 即在该tc节点的prefix_tree树中没有找到键值为前缀地址的rt_path,则该tc节点肯定不存在该rt_path
	if (!node)
	{

		/* no rt_path for this prefix yet */
		// 本地alloc一个路由路径条目,填充一部分的成员信息,并将其插入到所在的tc条目中的prefix_tree子树中
		rtp = olsr_alloc_rt_path(tc, &prefix, origin);

		if (!rtp)
		{
			return NULL;
		}
#ifdef DEBUG
		OLSR_PRINTF(1, "RIB: add prefix %s/%u from %s\n\r", olsr_ip_to_string(&dstbuf, dst), plen,
					olsr_ip_to_string(&origbuf, originator));
#endif /* DEBUG */

		/* overload the hna change bit for flagging a prefix change */
		changes_hna = true;
	}
	else
	{
		// 在该tc节点的prefix_tree树中找到了键值为前缀地址的rt_path,在prefix_tree中由局部节点返回整个rt_path条目
		rtp = rtp_prefix_tree2rtp(node);
	}

	return rtp;
}

/**
 * Delete a prefix from the prefix tree hanging off a lsdb (tc) entry.
 */
// 从地址为originator的tc_entry中删除地址为dst的rt_path
void olsr_delete_routing_table(union olsr_ip_addr *dst, int plen, union olsr_ip_addr *originator)
{
#ifdef DEBUG
	struct ipaddr_str dstbuf, origbuf;
#endif /* DEBUG */

	struct tc_entry *tc;
	struct rt_path *rtp;
	struct avl_node *node;
	struct olsr_ip_prefix prefix;

	/*
	 * No bogus prefix lengths.
	 */
	if (plen > olsr_cnf->maxplen)
	{
		return;
	}

	// 在本地的tc_tree中查找键值为originator的tc_entry
	tc = olsr_lookup_tc_entry(originator);
	if (!tc)
	{
		// 如果连这样的tc_entry都没有,则更没有相关的资源,直接返回
		return;
	}

	/*
	 * Grab the rt_path for the prefix.
	 */
	prefix.prefix = *dst;
	prefix.prefix_len = plen;

	// 因为tc_entry的prefix_tree树中存放的是prefix地址(与常规的olsr地址不同的是,该结构里还加入了前缀长度)
	// 从该tc_entry中的前缀树(存放的是和这个tc_entry相关的rt_path)找到键值为prefix地址的结点rt_path
	node = avl_find(&tc->prefix_tree, &prefix);

	if (node)
	{
		// 存在,则从局部返回到整体
		rtp = rtp_prefix_tree2rtp(node);
		olsr_delete_rt_path(rtp);

#ifdef DEBUG
		OLSR_PRINTF(1, "RIB: del prefix %s/%u from %s\n\r", olsr_ip_to_string(&dstbuf, dst), plen,
					olsr_ip_to_string(&origbuf, originator));
#endif /* DEBUG */

		/* overload the hna change bit for flagging a prefix change */
		changes_hna = true;
	}
}

/**
 * format a route entry into a buffer
 */
char *
olsr_rt_to_string(const struct rt_entry *rt)
{
	static char buff[128];
	struct ipaddr_str prefixstr, gwstr;

	snprintf(buff, sizeof(buff), "%s/%u via %s", olsr_ip_to_string(&prefixstr, &rt->rt_dst.prefix), rt->rt_dst.prefix_len,
			 olsr_ip_to_string(&gwstr, &rt->rt_nexthop.gateway));

	return buff;
}

/**
 * format a route path into a buffer
 */
char *
olsr_rtp_to_string(const struct rt_path *rtp)
{
	static char buff[128];
	struct ipaddr_str prefixstr, origstr, gwstr;
	struct rt_entry *rt = rtp->rtp_rt;
	struct lqtextbuffer lqbuffer;

	snprintf(buff, sizeof(buff), "%s/%u from %s via %s, "
								 "cost %s, metric %u, v %u",
			 olsr_ip_to_string(&prefixstr, &rt->rt_dst.prefix), rt->rt_dst.prefix_len, olsr_ip_to_string(&origstr, &rtp->rtp_originator),
			 olsr_ip_to_string(&gwstr, &rtp->rtp_nexthop.gateway), get_linkcost_text(rtp->rtp_metric.cost, true, &lqbuffer),
			 rtp->rtp_metric.hops, rtp->rtp_version);

	return buff;
}

/**
 * Print the routingtree to STDOUT
 *
 */
#ifndef NODEBUG
void olsr_print_routing_table(struct avl_tree *tree)
{
	/* The whole function makes no sense without it. */
	struct avl_node *rt_tree_node;
	struct lqtextbuffer lqbuffer;

	// OLSR_PRINTF(6, "ROUTING TABLE\n\r");
	printf("ROUTING TABLE\n\r");

	for (rt_tree_node = avl_walk_first(tree); rt_tree_node != NULL; rt_tree_node = avl_walk_next(rt_tree_node))
	{
		struct avl_node *rtp_tree_node;
		struct ipaddr_str prefixstr, origstr, gwstr;
		struct rt_entry *rt = rt_tree2rt(rt_tree_node);

		/* first the route entry */
		// OLSR_PRINTF(6, "%s/%u, via %s, best-originator %s\n\r", olsr_ip_to_string(&prefixstr, &rt->rt_dst.prefix), rt->rt_dst.prefix_len,
		//             olsr_ip_to_string(&origstr, &rt->rt_nexthop.gateway), olsr_ip_to_string(&gwstr, &rt->rt_best->rtp_originator));
		printf("%s/%u, via %s, best-originator %s\n\r", olsr_ip_to_string(&prefixstr, &rt->rt_dst.prefix), rt->rt_dst.prefix_len,
			   olsr_ip_to_string(&origstr, &rt->rt_nexthop.gateway), olsr_ip_to_string(&gwstr, &rt->rt_best->rtp_originator));
		// xil_printf("routing ok\n\r");
		/* walk the per-originator path tree of routes */
		for (rtp_tree_node = avl_walk_first(&rt->rt_path_tree); rtp_tree_node != NULL; rtp_tree_node = avl_walk_next(rtp_tree_node))
		{
			struct rt_path *rtp = rtp_tree2rtp(rtp_tree_node);
			// OLSR_PRINTF(6, "\tfrom %s, cost %s, metric %u, via %s, %s, v %u\n\r", olsr_ip_to_string(&origstr, &rtp->rtp_originator),
			//             get_linkcost_text(rtp->rtp_metric.cost, true, &lqbuffer), rtp->rtp_metric.hops, olsr_ip_to_string(&gwstr, &rtp->rtp_nexthop.gateway),
			//             if_ifwithindex_name(rt->rt_nexthop.iif_index), rtp->rtp_version);
			printf("\tfrom %s, cost %s, metric %u, via %s, %s, v %u\n\r", olsr_ip_to_string(&origstr, &rtp->rtp_originator),
				   get_linkcost_text(rtp->rtp_metric.cost, true, &lqbuffer), rtp->rtp_metric.hops, olsr_ip_to_string(&gwstr, &rtp->rtp_nexthop.gateway),
				   if_ifwithindex_name(rt->rt_nexthop.iif_index), rtp->rtp_version);
		}
	}
	tree = NULL; /* squelch compiler warnings */
}
#endif /* NODEBUG */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
