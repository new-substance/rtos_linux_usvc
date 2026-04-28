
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

#include "ipcalc.h"
#include "defs.h"
#include "mpr_selector_set.h"
#include "olsr.h"
#include "scheduler.h"
#include "net_olsr.h"

static uint16_t ansn;

/* MPR selector list */
// 全局的mprs链表哨兵位结点,该链表存储本地节点的mprs相关信息
static struct mpr_selector mprs_list;

/**
 *Initialize MPR selector set
 */

void olsr_init_mprs_set(void)
{
	OLSR_PRINTF(5, "MPRS: Init\n\r");

	/* Initial values */
	ansn = 0;

	mprs_list.next = &mprs_list;
	mprs_list.prev = &mprs_list;
}

uint16_t
get_local_ansn(void)
{
	return ansn;
}

void increase_local_ansn(void)
{
	ansn++;
}

#if 0

/**
 * Check if we(this node) is selected as a MPR by any
 * neighbors. If the list is empty we are not MPR.
 */
bool
olsr_is_mpr(void)
{
  return ((mprs_list.next == &mprs_list) ? false : true);
}
#endif /* 0 */

/**
 * Wrapper for the timer callback.
 */
static void
olsr_expire_mpr_sel_entry(anos_twtim_t *f_thisOlsrTimerd_ptr, void *context)
{
#ifdef DEBUG
	struct ipaddr_str buf;
#endif /* DEBUG */
	struct mpr_selector *mpr_sel;

	mpr_sel = (struct mpr_selector *)context;
	// 这里是不是缺少删除MS_timer的定时器删除函数,因为你既然要把它置空,肯定是以前存在,亦或者是先判断是否存在,存在则删除
	// if (ANOS_NULL != mpr_sel->MS_timer.m_ocallbackFun_ptr)
	// {
	//   ANOS_Olsr_Timer_Del(&mpr_sel->MS_timer);
	// }
	mpr_sel->MS_timer = NULL;

#ifdef DEBUG
	OLSR_PRINTF(1, "MPRS: Timing out %st\n\r", olsr_ip_to_string(&buf, &mpr_sel->MS_main_addr));
#endif /* DEBUG */

	DEQUEUE_ELEM(mpr_sel);

	/* Delete entry */
	free(mpr_sel);
	signal_link_changes(true);
}

/**
 * Set the mpr selector expiration timer.
 *
 * all timer setting shall be done using this function.
 * The timer param is a relative timer expressed in milliseconds.
 */
static void
anos_set_mpr_sel_timer(struct mpr_selector *mpr_sel, olsr_reltime rel_timer)
{
	anos_set_timer(&mpr_sel->MS_timer, rel_timer, OLSR_MPR_SEL_JITTER, OLSR_TIMER_ONESHOT, olsr_expire_mpr_sel_entry, mpr_sel, mpr_sel, e_twtim_ctype_olsrMPRSelector, ANOS_NULL);
}

/**
 *Add a MPR selector to the MPR selector set
 *
 *@param addr address of the MPR selector
 *@param vtime validity time for the new entry
 *
 *@return a pointer to the new entry
 */
struct mpr_selector *
olsr_add_mpr_selector(const union olsr_ip_addr *addr, olsr_reltime vtime)
{
	struct ipaddr_str buf;
	struct mpr_selector *new_entry;

	OLSR_PRINTF(1, "MPRS: adding %s\n\r", olsr_ip_to_string(&buf, addr));

	// calloc一个MPRS内存空间的MPRS描述符指针
	new_entry = olsr_malloc(sizeof(struct mpr_selector), "Add MPR selector");
	/* Fill struct */
	// 填充MPRS描述符的相关字段
	new_entry->MS_main_addr = *addr;
	anos_set_mpr_sel_timer(new_entry, vtime);
	/* Queue */
	// 将新创建的MPRS描述符节点连接到本地MPRS链表中
	QUEUE_ELEM(mprs_list, new_entry);
	/*
	   new_entry->prev = &mprs_list;
	   new_entry->next = mprs_list.next;
	   mprs_list.next->prev = new_entry;
	   mprs_list.next = new_entry;
	 */
	return new_entry;
}

/**
 *Lookup an entry in the MPR selector table
 *based on address
 *
 *@param addr the addres to check for
 *
 *@return a pointer to the entry or NULL
 */
// 查找本地MPRS链表中是否存在以addr为节点主ip地址的MPRS
struct mpr_selector *
olsr_lookup_mprs_set(const union olsr_ip_addr *addr)
{
	struct mpr_selector *mprs;

	if (addr == NULL)
		return NULL;
	// OLSR_PRINTF(1, "MPRS: Lookup....");

	// 遍历本地MPRS描述符链表
	for (mprs = mprs_list.next; mprs != &mprs_list; mprs = mprs->next)
	{
		// 查找本地MPRS链表中是否存在地址为addr的mprs描述符
		if (ipequal(&mprs->MS_main_addr, addr))
		{
			// OLSR_PRINTF(1, "MATCH\n\r");
			return mprs;
		}
	}
	// OLSR_PRINTF(1, "NO MACH\n\r");
	return NULL;
}

/**
 *Update a MPR selector entry or create an new
 *one if it does not exist
 *
 *@param addr the address of the MPR selector
 *@param vtime tha validity time of the entry
 *
 *@return 1 if a new entry was added 0 if not
 */
int olsr_update_mprs_set(const union olsr_ip_addr *addr, olsr_reltime vtime)
{
	struct ipaddr_str buf;
	// 首先先本地查找是否存在该MPRS
	struct mpr_selector *mprs = olsr_lookup_mprs_set(addr);

	OLSR_PRINTF(5, "MPRS: Update %s\n\r", olsr_ip_to_string(&buf, addr));

	if (mprs == NULL)
	{
		// 如果不存在,则创建MPRS并添加到本地MPRS链表
		olsr_add_mpr_selector(addr, vtime);
		signal_link_changes(true);
		return 1;
	}
	// 如果MPRS本地就存在,则刷新该定时器
	anos_set_mpr_sel_timer(mprs, vtime);
	return 0;
}

#if 0

/**
 *Print the current MPR selector set to STDOUT
 */
void
olsr_print_mprs_set(void)
{
  struct mpr_selector *mprs;
  OLSR_PRINTF(1, "MPR SELECTORS: ");
  for (mprs = mprs_list.next; mprs != &mprs_list; mprs = mprs->next) {
    struct ipaddr_str buf;
    OLSR_PRINTF(1, "%s ", olsr_ip_to_string(&buf, &mprs->MS_main_addr));
  }
  OLSR_PRINTF(1, "\n\r");
}
#endif /* 0 */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
