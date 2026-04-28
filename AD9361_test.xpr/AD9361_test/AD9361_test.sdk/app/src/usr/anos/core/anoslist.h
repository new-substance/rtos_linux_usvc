//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-19 19:04:46
 * File Name: anoslist.h
 * Module Name: anos list
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-19
 * ------------------
 * Description:
 * 基本双链表数据结构以及操作
 *	head0(tail)  node1	  node2     node2     node3     node4
 * 		O   <->   *   <->   *   <->   *   <->   *   <->   *
 * 		^				 		     					  ^
 * 		|						     					  |
 * 		.--------------------------------------------------
 * 前向:沿next路径
 * 后向:沿pre路径
 *
 * eg: (使用链表前务必初始化 链表头 和 所有节点)
 * 1. ANOS_LIST_CREAT_INST_AND_PTR(anos_list_t, g_testList, g_testList_ptr);
 * 2. anos_list_init(g_testList_ptr);
 * 3. for (ix = 0; ix < 16; ix++)
 *		{
 *			ANOS_LIST_INIT_NODE(&(g_testC[ix].m_listNode));
 *		}
 * 4. anos_list_add_head()...
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSLIST_H_PROTECT
#define __ANOSLIST_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
#ifdef DEBUG_LOCAL_LOG_OUTPUT
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#ifdef LOCAL_PRINTF
#undef LOCAL_PRINTF
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
				ANOS List Define Enum/Union/Struct
	\*-------------------------------------------------------*/

	// 系统提供的双链表节点数据结构
	typedef struct anos_list_node anos_list_node_t;
	struct anos_list_node
	{
		anos_list_node_t *m_pre_ptr;
		anos_list_node_t *m_next_ptr;
	};

	// 系统提供的双链表数据结构
	typedef anos_list_node_t anos_list_t;

/**
 * @brief ANOS_LIST_CREAT_INST_AND_PTR
 * @param l_type 链表类型
 * @param l_head 链表头名
 * @param l_head_ptr 链表头指针
 * @note 生成空链表头节点 l_head 和 对应头指针 l_head_ptr
 */
#define ANOS_LIST_CREAT_INST_AND_PTR(l_type, l_head, l_head_ptr) \
	l_type l_head;                                               \
	l_type *l_head_ptr = &l_head;
/**
 * @brief ANOS_LIST_INIT_NODE
 * @param l_node_ptr 链表节点指针
 * @note 初始化链表节点
 */
#define ANOS_LIST_INIT_NODE(l_node_ptr)        \
	{                                          \
		(l_node_ptr)->m_pre_ptr = l_node_ptr;  \
		(l_node_ptr)->m_next_ptr = l_node_ptr; \
	}

	extern void anos_list_init(anos_list_t *f_l_head_ptr);
	extern void anos_list_clear(anos_list_t *f_l_head_ptr);
	extern uint32_t anos_list_count(anos_list_t *f_l_head_ptr);
	extern void anos_list_add_head(anos_list_t *f_l_head_ptr, anos_list_t *f_newNode_ptr);
	extern void anos_list_add_tail(anos_list_t *f_l_head_ptr, anos_list_t *f_newNode_ptr);
	extern void anos_list_del(anos_list_t *f_l_head_ptr, anos_list_t *f_delNode_ptr);
	extern anos_list_t *anos_list_pop_head(anos_list_t *f_l_head_ptr);
	extern anos_list_t *anos_list_pop_tail(anos_list_t *f_l_head_ptr);
	extern void anos_list_insert_after(anos_list_t *f_l_head_ptr, anos_list_t *f_refNode_ptr, anos_list_t *f_newNode_ptr);
	extern void anos_list_insert_before(anos_list_t *f_l_head_ptr, anos_list_t *f_refNode_ptr, anos_list_t *f_newNode_ptr);
	extern void anos_list_replace(anos_list_t *f_l_head_ptr, anos_list_t *f_oldNode_ptr, anos_list_t *f_newNode_ptr);
	extern int32_t anos_list_find_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr);

	extern anos_bool_t anos_list_is_empty(anos_list_t *f_l_head_ptr);
	extern anos_bool_t anos_list_is_first_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr);
	extern anos_bool_t anos_list_is_last_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr);
	// extern anos_bool_t anos_list_is_head(anos_list_t *f_node_ptr); //! 不建议使用
	extern anos_bool_t anos_list_is_singular(anos_list_t *f_l_head_ptr);
	extern anos_bool_t anos_list_is_float_node(anos_list_t *f_node_ptr);

/**
 * @brief anos_list_entry 获取链表容器
 * @param l_ptr 链表指针(指向mb)
 * @param c_type 容器指针
 * @param l_name 成员名(这里就是链表节点成员名)
 * @return 指向 c_type 结构的指针
 * @note
 * eg:
 * struct container {
 * 		type oth...;
 *      anos_list_t m_l;
 * 		type oth...;
 * };
 * struct container *tmpC_ptr; 	// User object
 * anos_list_t *l_ptr;        		// List pointer, should already be initialized.
 *		tmpC_ptr = anos_list_entry(l_ptr, struct container, m_l);
 */
#define anos_list_entry(l_ptr, c_type, l_name) anos_get_container(l_ptr, c_type, l_name)

/**
 * @brief anos_list_foreach 不安全链表遍历(后向)
 * @param l_head_ptr 链表头指针
 * @param iterator_ptr 迭代器(tmpIterator)指针
 * @note
 * eg:
 * struct container {
 * 		type oth...;
 *      anos_list_t m_l;
 * 		type oth...;
 * };
 *
 * struct container *tmpC_ptr; 	// User object
 * anos_list_t *l_head_ptr;        		// List pointer, should already be initialized.
 * anos_list_t *iterator_ptr;    			// Iterator
 *
 * anos_list_foreach (l_head_ptr, iterator_ptr) {
 *       tmpC_ptr = anos_list_entry(iterator_ptr, struct container, m_l);
 * }
 */
#define anos_list_foreach(l_head_ptr, iterator_ptr) \
	for ((iterator_ptr) = (l_head_ptr)->m_next_ptr; (iterator_ptr) != (l_head_ptr); (iterator_ptr) = (iterator_ptr)->m_next_ptr)

/**
 * @brief anos_list_foreach_safe 安全链表遍历(后向)
 * @param l_head_ptr 链表头指针
 * @param iterator_ptr 迭代器(tmpIterator)指针
 * @param tmpNode_ptr 暂用链表指针(禁止用户更改)
 * @note
 * 在for循环中tmpNode_ptr暂存pos下一个节点的地址,避免因pos节点被释放而造成的断链
 * 也就是说你可以遍历完当前节点后将其删除,同时可以接着访问下一个节点,遍
 * 历完毕后就只剩下一个头节点,这就叫safe
 * 典型用途是多个进程等待在同一个等待队列上,若事件发生时唤醒所有进程,则
 * 可以唤醒后将其一次从等待队列中删除
 * eg:
 * struct container {
 * 		type oth...;
 *      anos_list_t m_l;
 * 		type oth...;
 * };
 *
 * struct container *tmpC_ptr; 	// User object
 * anos_list_t *l_head_ptr;        		// List pointer, should already be initialized.
 * anos_list_t *iterator_ptr;    			// Iterator
 * anos_list_t *tmpNode_ptr;    			// temp list
 *
 * anos_list_foreach (l_head_ptr, iterator_ptr, tmpNode_ptr) {
 *       tmpC_ptr = anos_list_entry(iterator_ptr, struct container, m_l);
 * 		 anos_list_del(l_head_ptr, &(tmpC_ptr->m_l));
 * }
 */
#define anos_list_foreach_safe(l_head_ptr, iterator_ptr, tmpNode_ptr)                           \
	for ((iterator_ptr) = (l_head_ptr)->m_next_ptr, (tmpNode_ptr) = (iterator_ptr)->m_next_ptr; \
		 (iterator_ptr) != (l_head_ptr);                                                        \
		 (iterator_ptr) = (tmpNode_ptr), (tmpNode_ptr) = (iterator_ptr)->m_next_ptr)

/**
 * @brief anos_list_foreach_r 不安全链表遍历(前向) r = Reverse
 * @param l_head_ptr 链表头指针
 * @param iterator_ptr 迭代器(tmpIterator)指针
 * @note
 * eg:
 * struct container {
 * 		type oth...;
 *      anos_list_t m_l;
 * 		type oth...;
 * };
 *
 * struct container *tmpC_ptr; 	// User object
 * anos_list_t *l_head_ptr;        		// List pointer, should already be initialized.
 * anos_list_t *iterator_ptr;    			// Iterator
 *
 * anos_list_foreach_r (l_head_ptr, iterator_ptr) {
 *       tmpC_ptr = anos_list_entry(iterator_ptr, struct container, m_l);
 * }
 */
#define anos_list_foreach_r(l_head_ptr, iterator_ptr) \
	for ((iterator_ptr) = l_head_ptr->m_pre_ptr; iterator_ptr != l_head_ptr; iterator_ptr = iterator_ptr->m_pre_ptr)

/**
 * @brief anos_list_foreach_safe_r 安全链表遍历(前向) r = Reverse
 * @param l_head_ptr 链表头指针
 * @param iterator_ptr 迭代器(tmpIterator)指针
 * @param tmpNode_ptr 暂用链表指针(禁止用户更改)
 * @note
 * 在for循环中tmpNode_ptr暂存pos上一个节点的地址,避免因pos节点被释放而造成的断链
 * 也就是说你可以遍历完当前节点后将其删除,同时可以接着访问上一个节点,遍
 * 历完毕后就只剩上一个头节点,这就叫safe
 * 典型用途是多个进程等待在同一个等待队列上,若事件发生时唤醒所有进程,则
 * 可以唤醒后将其一次从等待队列中删除
 * eg:
 * struct container {
 * 		type oth...;
 *      anos_list_t m_l;
 * 		type oth...;
 * };
 *
 * struct container *tmpC_ptr; 	// User object
 * anos_list_t *l_head_ptr;        		// List pointer, should already be initialized.
 * anos_list_t *iterator_ptr;    			// Iterator
 * anos_list_t *tmpNode_ptr;    			// temp list
 *
 * anos_list_foreach_safe_r (l_head_ptr, iterator_ptr, tmpNode_ptr) {
 *       tmpC_ptr = anos_list_entry(iterator_ptr, struct container, m_l);
 * 		 anos_list_del(l_head_ptr, &(tmpC_ptr->m_l));
 * }
 */
#define anos_list_foreach_safe_r(l_head_ptr, iterator_ptr, tmpNode_ptr)                       \
	for ((iterator_ptr) = (l_head_ptr)->m_pre_ptr, (tmpNode_ptr) = (iterator_ptr)->m_pre_ptr; \
		 (iterator_ptr) != (l_head_ptr);                                                      \
		 (iterator_ptr) = (tmpNode_ptr), (tmpNode_ptr) = (iterator_ptr)->m_pre_ptr)
/**
 * @brief anos_list_first_entry
 * @param l_head_ptr 链表头指针 (如果链表头错误传参为节点  或 链表为空 则没有安全性保证)
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return 链表内第一个容器指针
 * @note 获取链表内第一个容器指针(建议使用safe版本)
 */
#define anos_list_first_entry(l_head_ptr, c_type, l_name) \
	anos_list_entry((l_head_ptr->m_next_ptr), c_type, l_name)
/**
 * @brief anos_list_first_entry_safe
 * @param l_head_ptr 链表头指针 (如果链表头错误传参为节点则没有安全性保证)
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return NULL(空链表) 或 链表内第一个容器指针
 * @note 获取链表内第一个容器指针
 */
#define anos_list_first_entry_safe(l_head_ptr, c_type, l_name) \
	(l_head_ptr->m_next_ptr == l_head_ptr->m_pre_ptr) ? ANOSNULL : anos_list_entry((l_head_ptr->m_next_ptr), c_type, l_name)

/**
 * @brief anos_list_last_entry
 * @param l_head_ptr 链表头指针 (如果链表头错误传参为节点 或 链表为空 则没有安全性保证)
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return 链表内最一后个容器指针
 * @note 获取链表内最后个容器指针(建议使用safe版本)
 */
#define anos_list_last_entry(l_head_ptr, c_type, l_name) \
	anos_list_entry((l_head_ptr->m_pre_ptr), c_type, l_name)

/**
 * @brief anos_list_last_entry_safe
 * @param l_head_ptr 链表头指针 (如果链表头错误传参为节点则没有安全性保证)
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return NULL(空链表) 或 链表内最后一个容器指针
 * @note 获取链表内最后一个容器指针
 */
#define anos_list_last_entry_safe(l_head_ptr, c_type, l_name) \
	(l_head_ptr->m_pre_ptr == l_head_ptr->m_next_ptr) ? ANOSNULL : anos_list_entry((l_head_ptr->m_pre_ptr), c_type, l_name)

/**
 * @brief anos_list_pre_entry
 * @param l_node_ptr 节点指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return 节点(l_node_ptr)上一个容器指针
 * @note 获取节点上一个容器指针
 */
#define anos_list_pre_entry(l_node_ptr, c_type, l_name) \
	anos_list_entry((l_node_ptr->m_pre_ptr), c_type, l_name)

/**
 * @brief anos_list_next_entry
 * @param l_node_ptr 节点指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @return 节点(l_node_ptr)下一个容器指针
 * @note 获取节点下一个容器指针
 */
#define anos_list_next_entry(l_node_ptr, c_type, l_name) \
	anos_list_entry((l_node_ptr->m_next_ptr), c_type, l_name)

/**
 * @brief anos_list_foreach_entry 不安全遍历(前向)
 * @param l_head_ptr 链表头指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @param c_iterator_ptr 容器迭代器指针
 * @note 链表容器遍历
 */
#define anos_list_foreach_entry(l_head_ptr, c_type, l_name, c_iterator_ptr)  \
	for (c_iterator_ptr = anos_list_first_entry(l_head_ptr, c_type, l_name); \
		 (&(c_iterator_ptr->l_name)) != l_head_ptr;                          \
		 c_iterator_ptr = anos_list_next_entry((&(c_iterator_ptr->l_name)), c_type, l_name))

/**
 * @brief anos_list_foreach_entry_r 不安全遍历(后向)
 * @param l_head_ptr 链表头指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @param c_iterator_ptr 容器迭代器指针
 * @note 链表容器遍历
 */
#define anos_list_foreach_entry_r(l_head_ptr, c_type, l_name, c_iterator_ptr) \
	for (c_iterator_ptr = anos_list_last_entry(l_head_ptr, c_type, l_name);   \
		 (&(c_iterator_ptr->l_name)) != l_head_ptr;                           \
		 c_iterator_ptr = anos_list_pre_entry((&(c_iterator_ptr->l_name)), c_type, l_name))

/**
 * @brief anos_list_foreach_entry_safe 安全遍历(前向)
 * @param l_head_ptr 链表头指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @param c_iterator_ptr 容器迭代器指针
 * @param tmpC_ptr 暂用容器指针(禁止用户更改)
 * @note 链表容器遍历
 */
#define anos_list_foreach_entry_safe(l_head_ptr, c_type, l_name, c_iterator_ptr, tmpC_ptr)                                                                 \
	for (c_iterator_ptr = anos_list_first_entry(l_head_ptr, c_type, l_name), tmpC_ptr = anos_list_next_entry((&(c_iterator_ptr->l_name)), c_type, l_name); \
		 (&(c_iterator_ptr->l_name)) != l_head_ptr;                                                                                                        \
		 c_iterator_ptr = tmpC_ptr, tmpC_ptr = anos_list_next_entry((&(tmpC_ptr->l_name)), c_type, l_name))

/**
 * @brief anos_list_foreach_entry_safe_r 安全遍历(后向)
 * @param l_head_ptr 链表头指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @param c_iterator_ptr 容器迭代器指针
 * @param tmpC_ptr 暂用容器指针(禁止用户更改)
 * @note 链表容器遍历
 */
#define anos_list_foreach_entry_safe_r(l_head_ptr, c_type, l_name, c_iterator_ptr, tmpC_ptr)                                                             \
	for (c_iterator_ptr = anos_list_last_entry(l_head_ptr, c_type, l_name), tmpC_ptr = anos_list_pre_entry((&(c_iterator_ptr->l_name)), c_type, l_name); \
		 (&(c_iterator_ptr->l_name)) != l_head_ptr;                                                                                                      \
		 c_iterator_ptr = tmpC_ptr, tmpC_ptr = anos_list_pre_entry((&(tmpC_ptr->l_name)), c_type, l_name))

/**
 * @brief anos_list_dump_entry_member
 * @param f_l_head_ptr anos_list_t* 链表头指针
 * @param c_type 容器类型
 * @param l_name 容器内链表成员名
 * @param memb_name 容器内待输出成员名
 * @param format 输出格式
 * @note 以 format 格式输出成员信息
 * eg:
 * 	anos_list_dump_entry_member(f_pktdList_ptr,anos_pktd_t,m_list_node,m_uid,"%d");
 */
#define anos_list_dump_entry_member(l_head_ptr, c_type, l_name, memb_name, format) \
	do                                                                             \
	{                                                                              \
		c_type *c_it_ptr = ANOS_NULL;                                              \
		anos_list_foreach_entry(l_head_ptr, c_type, l_name, c_it_ptr)              \
		{                                                                          \
			LOCAL_PRINTF(#c_type "." #memb_name " = ");                            \
			LOCAL_PRINTF(#format "\n\r", c_it_ptr->memb_name);                     \
		}                                                                          \
	} while (0);

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSLIST_H_PROTECT

/*-------------------------------------------------------*\
					Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/