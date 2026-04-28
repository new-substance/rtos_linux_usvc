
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

#ifndef _OLSR_NEIGH_TBL
#define _OLSR_NEIGH_TBL

#include "olsr_types.h"
#include "hashing.h"
#include "anostime.h"
#include "anostw.h"
#include "olsr_time.h"
#include "anostwtim.h"

// 这不是二跳邻居条目,而是用来帮助下面的一跳邻居条目管理二跳邻居的描述符,和neighbor_list_entry的功能一样,一个这样的描述符存储一个二条邻居条目指针以及相关信息
struct neighbor_2_list_entry
{
	// 回指指针,指向所属的一跳邻居条目
	struct neighbor_entry *nbr2_nbr; /* backpointer to owning nbr entry */
	// 存储的该一跳邻居条目的邻居条目即二跳邻居条目
	struct neighbor_2_entry *neighbor_2;
	// anos_tw_taskd_t *nbr2_list_timer;
	anos_twtim_t *nbr2_list_timer;
	struct neighbor_2_list_entry *next;
	struct neighbor_2_list_entry *prev;
};

#define OLSR_NBR2_LIST_JITTER 5 /* percent */

// 邻居条目信息,双链表结构
struct neighbor_entry
{
	// 邻居的主节点ip地址
	union olsr_ip_addr neighbor_main_addr;
	// 描述该邻居是对称还是非对称,取值有SYM和NOT_SYM
	uint8_t status;
	uint8_t willingness;
	bool is_mpr;
	bool was_mpr; /* Used to detect changes in MPR */
	bool skip;
	int neighbor_2_nocov;
	int linkcount;
	// 这个并不是二跳邻居条目,而是一种类似于管理二跳邻居条目的描述符信息,一跳邻居条目通过此描述符,来管理该邻居条目的二跳邻居
	// 注意！这里管理的二跳邻居条目与本地存的二跳邻居哈希表中的不能混为一谈,这里表示的是,本地经过这个一跳邻居条目可以到哪些二跳邻居条目中
	struct neighbor_2_list_entry neighbor_2_list;
	struct neighbor_entry *next;
	struct neighbor_entry *prev;
};

#define OLSR_FOR_ALL_NBR_ENTRIES(nbr)            \
	{                                            \
		int _idx;                                \
		for (_idx = 0; _idx < HASHSIZE; _idx++)  \
		{                                        \
			for (nbr = neighbortable[_idx].next; \
				 nbr != &neighbortable[_idx];    \
				 nbr = nbr->next)
#define OLSR_FOR_ALL_NBR_ENTRIES_END(nbr) \
	}                                     \
	}

/*
 * The neighbor table
 */
extern struct neighbor_entry neighbortable[HASHSIZE];

extern void olsr_init_neighbor_table(void);

extern int olsr_delete_neighbor_2_pointer(struct neighbor_entry *, struct neighbor_2_entry *);

extern struct neighbor_2_list_entry *olsr_lookup_my_neighbors(const struct neighbor_entry *, const union olsr_ip_addr *);

extern int olsr_delete_neighbor_table(const union olsr_ip_addr *);

extern struct neighbor_entry *olsr_insert_neighbor_table(const union olsr_ip_addr *);

extern struct neighbor_entry *olsr_lookup_neighbor_table(const union olsr_ip_addr *);

extern struct neighbor_entry *olsr_lookup_neighbor_table_alias(const union olsr_ip_addr *);

extern void olsr_expire_nbr2_list(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *);

#ifndef NODEBUG
extern void olsr_print_neighbor_table(void);
#else
#define olsr_print_neighbor_table() \
	do                              \
	{                               \
	} while (0)
#endif

extern void olsr_update_neighbor_main_addr(struct neighbor_entry *, const union olsr_ip_addr *);

extern int update_neighbor_status(struct neighbor_entry *, int);

#endif /* _OLSR_NEIGH_TBL */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
