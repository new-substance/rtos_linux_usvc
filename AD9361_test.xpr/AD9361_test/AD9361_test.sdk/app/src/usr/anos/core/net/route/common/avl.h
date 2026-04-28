
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Thomas Lopatic (thomas@lopatic.de)
 * IPv4 performance optimization (c) 2006, sven-ola(gmx.de)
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

#ifndef _AVL_H
#define _AVL_H

#include <stddef.h>

/* must be declared here because of circular dependency through "defs.h" */

#define INLINE inline __attribute__((always_inline))

// avl树中的单个节点条目
struct avl_node
{
	// 该节点的父亲节点
	struct avl_node *parent;
	// 该结点的左孩子节点(左孩子小,右孩子大,二叉搜索树)
	struct avl_node *left;
	// 该节点的右孩子节点
	struct avl_node *right;

	// next 和 prev 的作用是存储相同键值的结点(当允许存储相同键值时使用),相同键值的结点通过双链表来存储,且头结点的leader==1,其他节点为0
	// 也可以支持快速遍历整个树的所有节点(从 tree->first 到 tree->last),而无需递归或栈来实现中序遍历.
	struct avl_node *next;
	struct avl_node *prev;
	// 存储的键值
	void *key;
	// 旋转时使用,用于调节树的平衡
	signed char balance;
	// 可以支持重复键值的管理,当遇到键值相等且允许重复键值时,新节点会被插入到已有相同键值节点的“后面”(通过 avl_insert_after).
	// leader 字段用于标记一组相同键值的节点中的“主节点”(leader = 1),而后续重复节点标记为 leader = 0.
	unsigned char leader;
};

typedef int (*avl_tree_comp)(const void *, const void *);

// avl树条目
struct avl_tree
{
	// 该树的根节点指针
	struct avl_node *root;
	// 该树的键值最小结点指针(这里的first不是指树的根节点,而是指键值最小的结点,即树的最左节点)
	struct avl_node *first;
	// 该树的键值最大结点指针(这里的last不是指树的根节点,而是指键值最大的结点,即树的最右节点)
	struct avl_node *last;
	// 存储该树的结点数量
	unsigned int count;
	// 进行键值比较的函数
	avl_tree_comp comp;
};

#define AVL_DUP 1
#define AVL_DUP_NO 0

void avl_init(struct avl_tree *, avl_tree_comp);
struct avl_node *avl_find(struct avl_tree *, const void *);
int avl_insert(struct avl_tree *, struct avl_node *, int);
void avl_delete(struct avl_tree *, struct avl_node *);

// 获得avl树中键值最小的树结点
static INLINE struct avl_node *
avl_walk_first(struct avl_tree *tree)
{
	return tree->first;
}

// 获得avl树中键值最大的节点
static INLINE struct avl_node *
avl_walk_last(struct avl_tree *tree)
{
	return tree->last;
}

// 得到avl树结点的下一个节点
static INLINE struct avl_node *
avl_walk_next(struct avl_node *node)
{
	return node->next;
}

// 得到avl树结点的前一个节点
static INLINE struct avl_node *
avl_walk_prev(struct avl_node *node)
{
	return node->prev;
}

// const对象调用,返回const类型
/* and const versions*/
static INLINE const struct avl_node *
avl_walk_first_c(const struct avl_tree *tree)
{
	return tree->first;
}
static INLINE const struct avl_node *
avl_walk_last_c(const struct avl_tree *tree)
{
	return tree->last;
}
static INLINE const struct avl_node *
avl_walk_next_c(const struct avl_node *node)
{
	return node->next;
}
static INLINE const struct avl_node *
avl_walk_prev_c(const struct avl_node *node)
{
	return node->prev;
}

extern avl_tree_comp avl_comp_default;
extern avl_tree_comp avl_comp_prefix_default;
extern int avl_comp_ipv4(const void *, const void *);
extern int avl_comp_ipv6(const void *, const void *);
extern int avl_comp_mac(const void *, const void *);

/*
 * Macro to define an inline function to map from a list_node offset back to the
 * base of the datastructure. That way you save an extra data pointer.
 */
// offsetof是一个宏:计算结构体 structname 中成员 avlnodename 相对于结构体起始地址的字节偏移量
// 将 ptr 的地址(指向 avlnodename)减去偏移量,得到包含该节点的 structname 的起始地址.
#define AVLNODE2STRUCT(funcname, structname, avlnodename)                                    \
	static inline structname *funcname(struct avl_node *ptr)                                 \
	{                                                                                        \
		return (                                                                             \
			ptr ? (structname *)(((size_t)ptr) - offsetof(structname, avlnodename)) : NULL); \
	}

#endif /* _AVL_H */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
