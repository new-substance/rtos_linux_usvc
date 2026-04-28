
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2008, Hannes Gredler (hannes@gredler.at)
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
 */

#include "olsr_types.h"
#include "common/list.h"

#ifndef _OLSR_COOKIE_H
#define _OLSR_COOKIE_H

#define COOKIE_ID_MAX 50 /* maximum number of cookies in the system */

typedef enum olsr_cookie_type_
{
	OLSR_COOKIE_TYPE_MIN,
	OLSR_COOKIE_TYPE_MEMORY,
	OLSR_COOKIE_TYPE_TIMER,
	OLSR_COOKIE_TYPE_MAX
} olsr_cookie_type;

/*
 * This is a cookie. A cookie is a tool aimed for olsrd developers.
 * It is used for tracking resource usage in the system and also
 * for locating memory corruption.
 */
// 池化技术:一开始该池并不会有事先从系统中拿取的一定资源,只有当需要时,一开始调用系统调用拿取,用完后并不会真的释放即还给系统,而是还给该池子,后面如果再有需要就从池子中拿,减少系统调用的次数,提高效率.
// 该数据结构用来管理一种以ci_name为类型的相关资源,可能是管理tc_entry的内存池,也可能是tc_edge_entry的内存是,也可能是管理定时器
struct olsr_cookie_info
{
	olsr_cookie_t ci_id;	  /* ID */
	char *ci_name;			  /* Name */
	olsr_cookie_type ci_type; /* Type of cookie */
	size_t ci_size;			  /* Fixed size for block allocations */
	// 表示该cookies现在使用了多少个内存块
	// 由 olsr_cookie_usage_incr 和 olsr_cookie_usage_decr 维护
	unsigned int ci_usage; /* Stats, resource usage */
	// 表示该内存型cookies变化了多少次,malloc和free都会使其自增
	unsigned int ci_changes; /* Stats, resource churn */
	// 当该cookies的类型ci_type为内存类型时会使用下面两个成员
	struct list_node ci_free_list; /* List head for recyclable blocks */
	// 表示 cookie 的空闲链表ci_free_list中可用内存块的数量
	unsigned int ci_free_list_usage; /* Length of free list */
};

// 预定义常量,控制空闲链表中空闲内存块的大小阈值
#define COOKIE_FREE_LIST_THRESHOLD 10 /* Blocks / Percent  */

/*
 * Small brand which gets appended on the end of every block allocation.
 * Helps to detect memory corruption, like overruns, double frees.
 */
// 签名,用来标记cookies池中每个内存块,便于调试使用,管理每个资源块
struct olsr_cookie_mem_brand
{
	char cmb_sig[6];
	// 等于每个cookies的ci_id
	olsr_cookie_t cmb_id;
};

/* Externals. */
extern struct olsr_cookie_info *olsr_alloc_cookie(const char *, olsr_cookie_type);
extern void olsr_free_cookie(struct olsr_cookie_info *);
extern void olsr_delete_all_cookies(void);
extern char *olsr_cookie_name(olsr_cookie_t);
extern void olsr_cookie_set_memory_size(struct olsr_cookie_info *, size_t);
extern void olsr_cookie_usage_incr(olsr_cookie_t);
extern void olsr_cookie_usage_decr(olsr_cookie_t);

extern void *olsr_cookie_malloc(struct olsr_cookie_info *);
extern void olsr_cookie_free(struct olsr_cookie_info *, void *);

#endif /* _OLSR_COOKIE_H */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
