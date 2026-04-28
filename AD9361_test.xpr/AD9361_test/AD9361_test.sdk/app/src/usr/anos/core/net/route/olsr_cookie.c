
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

#include "olsr.h"
#include "defs.h"
#include "olsr_cookie.h"
// #include "log.h"
#include "common/list.h"

#include <assert.h>

/* Root directory of the cookies we have in the system */
// 这是全局的 cookie 管理“目录”,每个索引对应一个唯一的 cookie ID,用于快速查找和管理
static struct olsr_cookie_info *cookies[COOKIE_ID_MAX] = {0};

/*
 * Allocate a cookie for the next available cookie id.
 */
// 初始化每种类型的cookies时会调用
struct olsr_cookie_info *
olsr_alloc_cookie(const char *cookie_name, olsr_cookie_type cookie_type)
{
	struct olsr_cookie_info *ci;
	int ci_index;

	/*
	 * Look for an unused index.
	 * For ease of troubleshooting (non-zero patterns) we start at index 1.
	 */
	for (ci_index = 1; ci_index < COOKIE_ID_MAX; ci_index++)
	{
		// 查找 cookies 数组中的空闲位置
		if (!cookies[ci_index])
		{
			break;
		}
	}

	// 确保找到的索引下标不超过cookie数组的边界
	assert(ci_index < COOKIE_ID_MAX); /* increase COOKIE_ID_MAX */

	// 分配一个 struct olsr_cookie_info 大小的内存块,并清零
	ci = calloc(1, sizeof(struct olsr_cookie_info));
	// 将新分配的 cookie 记录在 cookies 数组中
	cookies[ci_index] = ci;

	/* Now populate the cookie info */
	// 该cookies的id为cookies数组的下标索引
	ci->ci_id = ci_index;
	// 类型为传进来的资源类型
	ci->ci_type = cookie_type;
	// 如果有特定的cookies名称,则将该名称copy给该cookies
	if (cookie_name)
	{
		ci->ci_name = strdup(cookie_name);
	}

	/* Init the free list */
	if (cookie_type == OLSR_COOKIE_TYPE_MEMORY)
	{
		// 初始化空闲列表
		list_head_init(&ci->ci_free_list);
	}

	return ci;
}

/*
 * Free a cookie that is no longer being used.
 */
void olsr_free_cookie(struct olsr_cookie_info *ci)
{
	struct list_node *memory_list;

	/* Mark the cookie as unused */
	cookies[ci->ci_id] = NULL;

	/* Free name if set */
	if (ci->ci_name)
	{
		free(ci->ci_name);
	}

	/* Flush all the memory on the free list */
	if (ci->ci_type == OLSR_COOKIE_TYPE_MEMORY)
	{
		while (!list_is_empty(&ci->ci_free_list))
		{
			memory_list = ci->ci_free_list.next;
			list_remove(memory_list);
			free(memory_list);
		}
	}

	free(ci);
}

/*
 * Flush all cookies. This is really only called upon shutdown.
 */
void olsr_delete_all_cookies(void)
{
	int ci_index;

	/*
	 * Walk the full index range and kill 'em all.
	 */
	for (ci_index = 1; ci_index < COOKIE_ID_MAX; ci_index++)
	{
		if (!cookies[ci_index])
		{
			continue;
		}
		olsr_free_cookie(cookies[ci_index]);
	}
}

/*
 * Set the size for fixed block allocations.
 * This is only allowed for memory cookies.
 */
// 用来设定特定cookies即ci管理的每个内存块大小
void olsr_cookie_set_memory_size(struct olsr_cookie_info *ci, size_t size)
{
	if (!ci)
	{
		return;
	}

	assert(ci->ci_type == OLSR_COOKIE_TYPE_MEMORY);
	ci->ci_size = size;
}

/*
 * Basic sanity checking for a passed-in cookie-id.
 */
// 检查该cooies的id是否合法,并且在全局静态cookies数组中管理的该cookies是否为空
static bool
olsr_cookie_valid(olsr_cookie_t cookie_id)
{
	if ((cookie_id < COOKIE_ID_MAX) && cookies[cookie_id])
	{
		return true;
	}
	return false;
}

/*
 * Increment usage state for a given cookie.
 */
void olsr_cookie_usage_incr(olsr_cookie_t cookie_id)
{
	// 检查该cooies的id是否合法,并且在全局静态cookies数组中管理的该cookies是否为空
	if (olsr_cookie_valid(cookie_id))
	{
		cookies[cookie_id]->ci_usage++;
		cookies[cookie_id]->ci_changes++;
	}
}

/*
 * Decrement usage state for a given cookie.
 */
void olsr_cookie_usage_decr(olsr_cookie_t cookie_id)
{
	if (olsr_cookie_valid(cookie_id))
	{
		cookies[cookie_id]->ci_usage--;
		cookies[cookie_id]->ci_changes++;
	}
}

/*
 * Return a cookie name.
 * Mostly used for logging purposes.
 */
char *
olsr_cookie_name(olsr_cookie_t cookie_id)
{
	static char unknown[] = "unknown";

	if (olsr_cookie_valid(cookie_id))
	{
		return (cookies[cookie_id])->ci_name;
	}

	return unknown;
}

/*
 * Allocate a fixed amount of memory based on a passed in cookie type.
 */
// 向该内存型cookies池中申请内存块,有可能从两处拿:第一处:该内存池中有空闲内存块,直接从该池中拿,避免调用系统调用,第二处:该内存池中当前没有空闲内存块,调用系统调用接口calloc,从系统拿
void *
olsr_cookie_malloc(struct olsr_cookie_info *ci)
{
	void *ptr;
	struct olsr_cookie_mem_brand *branding;
	struct list_node *free_list_node;

#ifdef OLSR_COOKIE_DEBUG
	bool reuse = false;
#endif /* OLSR_COOKIE_DEBUG */

	/*
	 * Check first if we have reusable memory.
	 */
	// 检查ci_free_list中是否存在可用的内存块
	if (!ci->ci_free_list_usage)
	{

		/*
		 * No reusable memory block on the free_list.
		 */
		// 不存在,则需要调用系统调用calloc
		ptr = calloc(1, ci->ci_size + sizeof(struct olsr_cookie_mem_brand));

		if (!ptr)
		{
			// calloc失败
			const char *const err_msg = strerror(errno);
			OLSR_PRINTF(1, "OUT OF MEMORY: %s\n\r", err_msg);
			// olsr_syslog(OLSR_LOG_ERR, "olsrd: out of memory!: %s\n\r", err_msg);
			olsr_exit(ci->ci_name, EXIT_FAILURE);
		}
		assert(ptr);
	}
	// ci_free_list中存在可用的内存块
	else
	{

		/*
		 * There is a memory block on the free list.
		 * Carve it out of the list, and clean.
		 */
		// 从空闲链表 ci->ci_free_list 中取第一个空闲内存块节点(next).
		// 调用 list_remove 将其从链表中移除.
		// 将节点地址转换为 void * 作为返回指针.
		// 用 memset 清零用户部分的内存(大小为 ci->ci_size).
		// 减少空闲链表使用计数.
		free_list_node = ci->ci_free_list.next;
		list_remove(free_list_node);
		ptr = (void *)free_list_node;
		memset(ptr, 0, ci->ci_size);
		ci->ci_free_list_usage--;
#ifdef OLSR_COOKIE_DEBUG
		reuse = true;
#endif /* OLSR_COOKIE_DEBUG */
	}

	/*
	 * Now brand mark the end of the memory block with a short signature
	 * indicating presence of a cookie. This will be checked against
	 * When the block is freed to detect corruption.
	 */
	// 指向申请到该内存块数据末尾即的签名结构,填充属于该内存块的签名,标记该内存块属于哪一个cookies
	branding = (struct olsr_cookie_mem_brand *)ARM_NOWARN_ALIGN(((unsigned char *)ptr + ci->ci_size));
	memcpy(&branding->cmb_sig[0], "cookie", 6);
	branding->cmb_id = ci->ci_id;

	/* Stats keeping */
	// 增加该 cookie 的使用计数(统计已分配的块数)
	olsr_cookie_usage_incr(ci->ci_id);

#ifdef OLSR_COOKIE_DEBUG
	OLSR_PRINTF(1, "MEMORY: alloc %s, %p, %u bytes%s\n\r", ci->ci_name, ptr, ci->ci_size, reuse ? ", reuse" : "");
#endif /* OLSR_COOKIE_DEBUG */

	return ptr;
}

/*
 * Free a memory block owned by a given cookie.
 * Run some corruption checks.
 */
// 释放ptr内存块到内存型cookies ci池中(有两种可能:一是将该ptr内存块还回到ci的空闲块链表,二是还给系统)
void olsr_cookie_free(struct olsr_cookie_info *ci, void *ptr)
{
	struct olsr_cookie_mem_brand *branding;
	struct list_node *free_list_node;

#ifdef OLSR_COOKIE_DEBUG
	bool reuse = false;
#endif /* OLSR_COOKIE_DEBUG */

	// 定位到该内存型cookies内存池的该内存块的签名字段
	branding = (struct olsr_cookie_mem_brand *)ARM_NOWARN_ALIGN(((unsigned char *)ptr + ci->ci_size));

	/*
	 * Verify if there has been a memory overrun, or
	 * the wrong owner is trying to free this.
	 */
	// 检查要释放的该内存块是否是该cookies的
	assert(!memcmp(&branding->cmb_sig, "cookie", 6) && branding->cmb_id == ci->ci_id);

	/* Kill the brand */
	// 清空该内存块的特定签名
	memset(branding, 0, sizeof(*branding));

	/*
	 * Rather than freeing the memory right away, try to reuse at a later
	 * point. Keep at least ten percent of the active used blocks or at least
	 * ten blocks on the free list.
	 */
	// 如果空闲块少于固定阈值或者如果空闲块少于使用块的 10%(当前阈值为 10)
	if ((ci->ci_free_list_usage < COOKIE_FREE_LIST_THRESHOLD) || (ci->ci_free_list_usage < ci->ci_usage / COOKIE_FREE_LIST_THRESHOLD))
	{
		// 满足重复使用条件,要释放的内存块直接还给内存池cookies
		free_list_node = (struct list_node *)ptr;
		list_node_init(free_list_node);
		list_add_before(&ci->ci_free_list, free_list_node);
		ci->ci_free_list_usage++;
#ifdef OLSR_COOKIE_DEBUG
		reuse = true;
#endif /* OLSR_COOKIE_DEBUG */
	}
	else
	{

		/*
		 * No interest in reusing memory.
		 */
		// 还给系统
		free(ptr);
	}

	/* Stats keeping */
	olsr_cookie_usage_decr(ci->ci_id);

#ifdef OLSR_COOKIE_DEBUG
	OLSR_PRINTF(1, "MEMORY: free %s, %p, %u bytes%s\n\r", ci->ci_name, ptr, ci->ci_size, reuse ? ", reuse" : "");
#endif /* OLSR_COOKIE_DEBUG */
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
