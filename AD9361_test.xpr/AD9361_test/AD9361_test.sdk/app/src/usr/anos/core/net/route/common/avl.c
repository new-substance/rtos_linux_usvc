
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

#include <stddef.h>
// include <time.h>
#include <string.h>

#include "../ipcalc.h"
#include "avl.h"
#include "../net_olsr.h"

/*
 * default comparison pointers
 * set to the respective compare function.
 * if avl_comp_default is set to zero, a fast
 * inline ipv4 comparison will be executed.
 */
avl_tree_comp avl_comp_default = NULL;
avl_tree_comp avl_comp_prefix_default;

int avl_comp_ipv4(const void *ip1, const void *ip2)
{
	return ip4cmp(ip1, ip2);
}

int avl_comp_ipv6(const void *ip1, const void *ip2)
{
	return ip6cmp(ip1, ip2);
}

int avl_comp_mac(const void *ip1, const void *ip2)
{
	return memcmp(ip1, ip2, 6);
}

void avl_init(struct avl_tree *tree, avl_tree_comp comp)
{
	tree->root = NULL;
	tree->first = NULL;
	tree->last = NULL;
	tree->count = 0;

	tree->comp = comp == avl_comp_ipv4 ? NULL : comp;
}

// ipv4地址节点插入函数,递归找到要插入的父节点
static struct avl_node *
avl_find_rec_ipv4(struct avl_node *node, const void *key)
{
	if (*(const unsigned int *)key < *(const unsigned int *)node->key)
	{
		if (node->left != NULL)
			return avl_find_rec_ipv4(node->left, key);
	}
	else if (*(const unsigned int *)key > *(const unsigned int *)node->key)
	{
		if (node->right != NULL)
			return avl_find_rec_ipv4(node->right, key);
	}

	return node;
}

// 第一个参数node是哪一棵avl树的根节点,传哪棵树的根节点,表示要插入到哪棵树中
// 递归,找到要插入或着是查找到在哪个父亲节点下面,返回的是要插入或者是要比较的父亲节点
static struct avl_node *
avl_find_rec(struct avl_node *node, const void *key, avl_tree_comp comp)
{
	int diff;

	// ipv4插入
	if (NULL == comp)
	{
		// ipv4地址节点插入函数,递归找到要插入的父节点
		return avl_find_rec_ipv4(node, key);
	}

	// ipv6地址比较
	diff = (*comp)(key, node->key);

	if (diff < 0)
	{
		if (node->left != NULL)
			return avl_find_rec(node->left, key, comp);

		return node;
	}

	if (diff > 0)
	{
		if (node->right != NULL)
			return avl_find_rec(node->right, key, comp);

		return node;
	}

	return node;
}

// avl树查找节点函数,在tree中查找键值为key的结点,找到则返回该节点指针,没找到返回空指针
struct avl_node *
avl_find(struct avl_tree *tree, const void *key)
{
	struct avl_node *node;

	if (tree->root == NULL)
		return NULL;

	// 找到父亲节点,即该结点为叶子结点了
	node = avl_find_rec(tree->root, key, tree->comp);

	if (NULL == tree->comp)
	{
		if (0 != ip4cmp(node->key, key))
			return NULL;
	}
	else
	{
		// 通过该avl树的比较键值的函数方法,如果不相等,则说明查找失败,返回空指针
		if ((*tree->comp)(node->key, key) != 0)
			return NULL;
	}

	// 查找成功,返回该结点指针
	return node;
}

static void
avl_rotate_right(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *left, *parent;

	left = node->left;
	parent = node->parent;

	left->parent = parent;
	node->parent = left;

	if (parent == NULL)
		tree->root = left;

	else
	{
		if (parent->left == node)
			parent->left = left;

		else
			parent->right = left;
	}

	node->left = left->right;
	left->right = node;

	if (node->left != NULL)
		node->left->parent = node;

	node->balance += 1 - MIN(left->balance, 0);
	left->balance += 1 + MAX(node->balance, 0);
}

static void
avl_rotate_left(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *right, *parent;

	right = node->right;
	parent = node->parent;

	right->parent = parent;
	node->parent = right;

	if (parent == NULL)
		tree->root = right;

	else
	{
		if (parent->left == node)
			parent->left = right;

		else
			parent->right = right;
	}

	node->right = right->left;
	right->left = node;

	if (node->right != NULL)
		node->right->parent = node;

	node->balance -= 1 + MAX(right->balance, 0);
	right->balance -= 1 - MIN(node->balance, 0);
}

static void
post_insert(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *parent = node->parent;

	if (parent == NULL)
		return;

	if (node == parent->left)
	{
		parent->balance--;

		if (parent->balance == 0)
			return;

		if (parent->balance == -1)
		{
			post_insert(tree, parent);
			return;
		}

		if (node->balance == -1)
		{
			avl_rotate_right(tree, parent);
			return;
		}

		avl_rotate_left(tree, node);
		avl_rotate_right(tree, node->parent->parent);
		return;
	}

	parent->balance++;

	if (parent->balance == 0)
		return;

	if (parent->balance == 1)
	{
		post_insert(tree, parent);
		return;
	}

	if (node->balance == 1)
	{
		avl_rotate_left(tree, parent);
		return;
	}

	avl_rotate_right(tree, node);
	avl_rotate_left(tree, node->parent->parent);
}

// 即插入到pos_node的左孩子中
static void
avl_insert_before(struct avl_tree *tree, struct avl_node *pos_node, struct avl_node *node)
{
	if (pos_node->prev != NULL)
	{
		pos_node->prev->next = node;
	}
	else
	{
		// 更新最小节点指针
		tree->first = node;
	}

	node->prev = pos_node->prev;
	node->next = pos_node;

	pos_node->prev = node;

	tree->count++;
}

// 将node插入到该tree的pos_node节点之后
static void
avl_insert_after(struct avl_tree *tree, struct avl_node *pos_node, struct avl_node *node)
{
	if (pos_node->next != NULL)
		pos_node->next->prev = node;
	else
		tree->last = node;

	node->prev = pos_node;
	node->next = pos_node->next;

	pos_node->next = node;

	tree->count++;
}

static void
avl_remove(struct avl_tree *tree, struct avl_node *node)
{
	if (node->prev != NULL)
		node->prev->next = node->next;
	else
		tree->first = node->next;

	if (node->next != NULL)
		node->next->prev = node->prev;
	else
		tree->last = node->prev;

	tree->count--;
}

// avl树结点插入函数
int avl_insert(struct avl_tree *tree, struct avl_node *new, int allow_duplicates)
{
	struct avl_node *node;
	struct avl_node *last;
	int diff;

	new->parent = NULL;

	new->left = NULL;
	new->right = NULL;

	new->next = NULL;
	new->prev = NULL;

	new->balance = 0;
	new->leader = 1;

	// 该树为空树,填充该树的成员
	if (tree->root == NULL)
	{
		tree->root = new;
		tree->first = new;
		tree->last = new;
		tree->count = 1;
		return 0;
	}

	// 该树非空,找到要插入的父亲节点
	node = avl_find_rec(tree->root, new->key, tree->comp);

	// 记录该父节点
	last = node;

	// 遍历找到该结点所在的最后一个结点,prev和next用于存储相同键值的结点,
	// 第一个被插入的为该双向链表的头结点且leader==1,后续遇到相同键值的结点,通过双链表来存储具有相同键值的结点,且这些节点的leader==0

	while (last->next != NULL && last->next->leader == 0)
	{
		last = last->next;
	}

	// 进行父亲结点与待插入节点的键值的比较
	if (NULL == tree->comp)
	{
		// ipv4比较
		diff = ip4cmp(new->key, node->key);
	}
	else
	{
		// ipv6比较
		diff = (*tree->comp)(new->key, node->key);
	}

	// 如果相等,则表示与父亲节点的键值一样,再根据是否支持存储相同键值,若支持,则插入到双链表的最后一个位置
	if (diff == 0)
	{
		// 不支持存储重复键值,直接返回,表示插入失败
		if (allow_duplicates == AVL_DUP_NO)
		{
			return -1;
		}

		// 支持存储重复键值,进行尾插
		new->leader = 0;
		avl_insert_after(tree, last, new);
		return 0;
	}

	// 待插入节点的键值小于父亲节点,插到父亲的左孩子中？
	// 如果左边高度已经比右边高一了
	if (node->balance == 1)
	{
		// 这里是完成方便非递归遍历整棵树的前后指针所指
		avl_insert_before(tree, node, new);

		// 这部分是完成树的指针所指,即维持avl树的结构
		node->balance = 0;
		new->parent = node;
		node->left = new;
		return 0;
	}

	// 待插入节点的键值大于父亲节点,插到父亲的右孩子中？
	// 如果右边高度已经比左边高一了
	if (node->balance == -1)
	{
		// 这里是完成方便非递归遍历整棵树的前后指针所指
		avl_insert_after(tree, last, new);

		// 这部分是完成树的指针所指,即维持avl树的结构
		node->balance = 0;
		new->parent = node;
		node->right = new;
		return 0;
	}

	if (diff < 0)
	{
		avl_insert_before(tree, node, new);

		node->balance = -1;
		new->parent = node;
		node->left = new;
		post_insert(tree, node);
		return 0;
	}

	avl_insert_after(tree, last, new);

	node->balance = 1;
	new->parent = node;
	node->right = new;
	post_insert(tree, node);
	return 0;
}

static void
avl_post_delete(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *parent;

	if ((parent = node->parent) == NULL)
		return;

	if (node == parent->left)
	{
		parent->balance++;

		if (parent->balance == 0)
		{
			avl_post_delete(tree, parent);
			return;
		}

		if (parent->balance == 1)
			return;

		if (parent->right->balance == 0)
		{
			avl_rotate_left(tree, parent);
			return;
		}

		if (parent->right->balance == 1)
		{
			avl_rotate_left(tree, parent);
			avl_post_delete(tree, parent->parent);
			return;
		}

		avl_rotate_right(tree, parent->right);
		avl_rotate_left(tree, parent);
		avl_post_delete(tree, parent->parent);
		return;
	}

	parent->balance--;

	if (parent->balance == 0)
	{
		avl_post_delete(tree, parent);
		return;
	}

	if (parent->balance == -1)
		return;

	if (parent->left->balance == 0)
	{
		avl_rotate_right(tree, parent);
		return;
	}

	if (parent->left->balance == -1)
	{
		avl_rotate_right(tree, parent);
		avl_post_delete(tree, parent->parent);
		return;
	}

	avl_rotate_left(tree, parent->left);
	avl_rotate_right(tree, parent);
	avl_post_delete(tree, parent->parent);
}

static struct avl_node *
avl_local_min(struct avl_node *node)
{
	while (node->left != NULL)
		node = node->left;

	return node;
}

static void
avl_delete_worker(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *parent, *min;

	parent = node->parent;

	if (node->left == NULL && node->right == NULL)
	{
		if (parent == NULL)
		{
			tree->root = NULL;
			return;
		}

		if (parent->left == node)
		{
			parent->left = NULL;
			parent->balance++;

			if (parent->balance == 1)
				return;

			if (parent->balance == 0)
			{
				avl_post_delete(tree, parent);
				return;
			}

			if (parent->right->balance == 0)
			{
				avl_rotate_left(tree, parent);
				return;
			}

			if (parent->right->balance == 1)
			{
				avl_rotate_left(tree, parent);
				avl_post_delete(tree, parent->parent);
				return;
			}

			avl_rotate_right(tree, parent->right);
			avl_rotate_left(tree, parent);
			avl_post_delete(tree, parent->parent);
		}
		else
		{
			parent->right = NULL;
			parent->balance--;

			if (parent->balance == -1)
				return;

			if (parent->balance == 0)
			{
				avl_post_delete(tree, parent);
				return;
			}

			if (parent->left->balance == 0)
			{
				avl_rotate_right(tree, parent);
				return;
			}

			if (parent->left->balance == -1)
			{
				avl_rotate_right(tree, parent);
				avl_post_delete(tree, parent->parent);
				return;
			}

			avl_rotate_left(tree, parent->left);
			avl_rotate_right(tree, parent);
			avl_post_delete(tree, parent->parent);
		}
		return;
	}

	if (node->left == NULL)
	{
		if (parent == NULL)
		{
			tree->root = node->right;
			node->right->parent = NULL;
			return;
		}

		node->right->parent = parent;

		if (parent->left == node)
			parent->left = node->right;

		else
			parent->right = node->right;

		avl_post_delete(tree, node->right);
		return;
	}

	if (node->right == NULL)
	{
		if (parent == NULL)
		{
			tree->root = node->left;
			node->left->parent = NULL;
			return;
		}

		node->left->parent = parent;

		if (parent->left == node)
			parent->left = node->left;

		else
			parent->right = node->left;

		avl_post_delete(tree, node->left);
		return;
	}

	min = avl_local_min(node->right);
	avl_delete_worker(tree, min);
	parent = node->parent;

	min->balance = node->balance;
	min->parent = parent;
	min->left = node->left;
	min->right = node->right;

	if (min->left != NULL)
		min->left->parent = min;

	if (min->right != NULL)
		min->right->parent = min;

	if (parent == NULL)
	{
		tree->root = min;
		return;
	}

	if (parent->left == node)
	{
		parent->left = min;
		return;
	}

	parent->right = min;
}

void avl_delete(struct avl_tree *tree, struct avl_node *node)
{
	struct avl_node *next;
	struct avl_node *parent;
	struct avl_node *left;
	struct avl_node *right;

	if (node->leader != 0)
	{
		next = node->next;

		if (next != NULL && next->leader == 0)
		{
			next->leader = 1;
			next->balance = node->balance;

			parent = node->parent;
			left = node->left;
			right = node->right;

			next->parent = parent;
			next->left = left;
			next->right = right;

			if (parent == NULL)
				tree->root = next;

			else
			{
				if (node == parent->left)
					parent->left = next;

				else
					parent->right = next;
			}

			if (left != NULL)
				left->parent = next;

			if (right != NULL)
				right->parent = next;
		}

		else
			avl_delete_worker(tree, node);
	}

	avl_remove(tree, node);
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
