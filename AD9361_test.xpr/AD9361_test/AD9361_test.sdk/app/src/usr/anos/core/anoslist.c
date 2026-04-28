//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-19 19:09:22
 * File Name: anoslist.c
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

/*---------------------------*\
			Include
\*---------------------------*/
#include "anoslist.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#undef LOCAL_PRINTF
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF printf
#else
#define LOCAL_PRINTF
#endif
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void _list_del_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr);
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief _list_del_node
	 * @param f_l_head_ptr 链表头指针(可以为空不传此参数)
	 * @param f_node_ptr 节点指针
	 * @note 删除节点并初始化被删除节点
	 */
	static void _list_del_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr)
	{
		(void)f_l_head_ptr;
		f_node_ptr->m_pre_ptr->m_next_ptr = f_node_ptr->m_next_ptr;
		f_node_ptr->m_next_ptr->m_pre_ptr = f_node_ptr->m_pre_ptr;
		// 初始化
		f_node_ptr->m_next_ptr = f_node_ptr;
		f_node_ptr->m_pre_ptr = f_node_ptr;
	}
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief anos_list_init
	 * @param f_l_head_ptr anos_list_t* 链表头指针
	 * @note 链表初始化
	 */
	void anos_list_init(anos_list_t *f_l_head_ptr)
	{
		f_l_head_ptr->m_next_ptr = f_l_head_ptr;
		f_l_head_ptr->m_pre_ptr = f_l_head_ptr;
	}

	/**
	 * @brief anos_list_clear
	 * @param f_l_head_ptr anos_list_t* 链表头指针
	 * @note 清空链表
	 */
	void anos_list_clear(anos_list_t *f_l_head_ptr)
	{
		anos_list_t *it_ptr;
		anos_list_t *tmp_node_ptr;
		anos_list_foreach_safe(f_l_head_ptr, it_ptr, tmp_node_ptr)
		{
			_list_del_node(f_l_head_ptr, it_ptr);
		}
	}

	/**
	 * @brief anos_list_count
	 * @param f_l_head_ptr anos_list_t* 链表头指针
	 * @return rCntNum
	 * @note 返回链表节点数(不包含头结点)
	 */
	uint32_t anos_list_count(anos_list_t *f_l_head_ptr)
	{
		uint32_t rCntNum = 0;
		anos_list_t *it_ptr;

		anos_list_foreach(f_l_head_ptr, it_ptr)
		{
			rCntNum++;
		}
		return (rCntNum);
	}

	/**
	 * @brief anos_list_add_head
	 * @param f_l_head_ptr anos_list_t * 链表头指针
	 * @param f_newNode_ptr anos_list_t * 新节点
	 * @note 在头节点后增加节点
	 */
	void anos_list_add_head(anos_list_t *f_l_head_ptr, anos_list_t *f_newNode_ptr)
	{
		anos_list_t *tmpNode_ptr;

		_list_del_node(f_l_head_ptr, f_newNode_ptr);

		tmpNode_ptr = f_l_head_ptr->m_next_ptr;
		f_l_head_ptr->m_next_ptr = f_newNode_ptr;
		f_newNode_ptr->m_pre_ptr = f_l_head_ptr;
		f_newNode_ptr->m_next_ptr = tmpNode_ptr;
		tmpNode_ptr->m_pre_ptr = f_newNode_ptr;
	}

	/**
	 * @brief anos_list_add_tail
	 * @param f_l_head_ptr anos_list_t * 链表头指针
	 * @param f_newNode_ptr anos_list_t * 新节点
	 * @note 在链表末尾(头结点前)增加节点
	 */
	void anos_list_add_tail(anos_list_t *f_l_head_ptr, anos_list_t *f_newNode_ptr)
	{
		anos_list_t *tmpNode_ptr;

		_list_del_node(f_l_head_ptr, f_newNode_ptr);

		tmpNode_ptr = f_l_head_ptr->m_pre_ptr;
		f_l_head_ptr->m_pre_ptr = f_newNode_ptr;
		f_newNode_ptr->m_next_ptr = f_l_head_ptr;
		f_newNode_ptr->m_pre_ptr = tmpNode_ptr;
		tmpNode_ptr->m_next_ptr = f_newNode_ptr;
	}

	/**
	 * @brief anos_list_del
	 * @param f_l_head_ptr anos_list_t * 链表头指针
	 * @param f_delNode_ptr anos_list_t * 待删除节点指针
	 * @note 删除链表中某节点(不在此函数内做安全性保障)
	 */
	void anos_list_del(anos_list_t *f_l_head_ptr, anos_list_t *f_delNode_ptr)
	{
		_list_del_node(f_l_head_ptr, f_delNode_ptr);
	}

	/**
	 * @brief anos_list_pop_head
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @return anos_list_t * / ANOS_NULL
	 * @note pop出头结点后的第一个节点 (head -> nextNode)
	 */
	anos_list_t *anos_list_pop_head(anos_list_t *f_l_head_ptr)
	{
		if (__anos_unlikely(anos_list_is_empty(f_l_head_ptr)))
		{
			return ANOS_NULL;
		}
		anos_list_t *firstNode_ptr;
		firstNode_ptr = f_l_head_ptr->m_next_ptr;
		_list_del_node(f_l_head_ptr, firstNode_ptr);
		return (firstNode_ptr);
	}
	/**
	 * @brief anos_list_pop_tail
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @return anos_list_t * / ANOS_NULL
	 * @note pop出尾(头)结点前的第一个节点 (preNode <- head)
	 */
	anos_list_t *anos_list_pop_tail(anos_list_t *f_l_head_ptr)
	{
		if (__anos_unlikely(anos_list_is_empty(f_l_head_ptr)))
		{
			return ANOS_NULL;
		}
		anos_list_t *lastNode_ptr;
		lastNode_ptr = f_l_head_ptr->m_pre_ptr;
		_list_del_node(f_l_head_ptr, lastNode_ptr);
		return (lastNode_ptr);
	}

	/**
	 * @brief anos_list_insert_after
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_refNode_ptr anos_list_t *参考结点指针
	 * @param f_newNode_ptr anos_list_t *新节点指针
	 * @note 将新节点插入参考节点之后(next)(参考节点可以是头结点)
	 */
	void anos_list_insert_after(anos_list_t *f_l_head_ptr, anos_list_t *f_refNode_ptr, anos_list_t *f_newNode_ptr)
	{
		anos_list_t *tmpNode_ptr;

		_list_del_node(f_l_head_ptr, f_newNode_ptr);

		tmpNode_ptr = f_refNode_ptr->m_next_ptr;
		f_refNode_ptr->m_next_ptr = f_newNode_ptr;
		f_newNode_ptr->m_pre_ptr = f_refNode_ptr;
		f_newNode_ptr->m_next_ptr = tmpNode_ptr;
		tmpNode_ptr->m_pre_ptr = f_newNode_ptr;
	}

	/**
	 * @brief anos_list_insert_before
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_refNode_ptr anos_list_t *参考结点指针
	 * @param f_newNode_ptr anos_list_t *新节点指针
	 * @note 将新节点插入参考节点之前(pre)(参考节点可以是头结点)
	 */
	void anos_list_insert_before(anos_list_t *f_l_head_ptr, anos_list_t *f_refNode_ptr, anos_list_t *f_newNode_ptr)
	{
		anos_list_t *tmpNode_ptr;

		_list_del_node(f_l_head_ptr, f_newNode_ptr);

		tmpNode_ptr = f_refNode_ptr->m_pre_ptr;
		f_refNode_ptr->m_pre_ptr = f_newNode_ptr;
		f_newNode_ptr->m_next_ptr = f_refNode_ptr;
		f_newNode_ptr->m_pre_ptr = tmpNode_ptr;
		tmpNode_ptr->m_next_ptr = f_newNode_ptr;
	}

	/**
	 * @brief anos_list_replace
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_oldNode_ptr anos_list_t *旧节点指针
	 * @param f_newNode_ptr anos_list_t *新节点指针
	 * @note 替换节点,如果替换的节点是头结点则直接返回,旧节点直接被删除
	 */
	void anos_list_replace(anos_list_t *f_l_head_ptr, anos_list_t *f_oldNode_ptr, anos_list_t *f_newNode_ptr)
	{
		if (__anos_unlikely(f_oldNode_ptr == f_l_head_ptr))
		{
			return;
		}

		anos_list_t *tmpNode_ptr;

		tmpNode_ptr = f_oldNode_ptr->m_pre_ptr;
		_list_del_node(f_l_head_ptr, f_oldNode_ptr);
		anos_list_insert_after(f_l_head_ptr, tmpNode_ptr, f_newNode_ptr);
	}

	/**
	 * @brief anos_list_find_node
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_node_ptr anos_list_t *待寻找节点
	 * @return int32_t nodePos: -1为未找到
	 * @note 前向查找节点位置(节点位置为0起始,即可以查找到头节点)
	 */
	int32_t anos_list_find_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr)
	{
		int32_t nodePos = 0;
		anos_list_t *it_ptr;

		if (__anos_unlikely(f_l_head_ptr == f_node_ptr))
		{
			return (nodePos);
		}

		anos_list_foreach(f_l_head_ptr, it_ptr)
		{
			nodePos = nodePos + 1;
			if (f_node_ptr == it_ptr)
			{
				return (nodePos);
			}
		}

		return (-1);
	}

	// ***  anos list assert function ***

	/**
	 * @brief anos_list_is_empty
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @return anos_bool_t
	 * @note 链表判空
	 */
	anos_bool_t anos_list_is_empty(anos_list_t *f_l_head_ptr)
	{
		return (!(!(f_l_head_ptr->m_next_ptr == f_l_head_ptr)));
	}

	/**
	 * @brief anos_list_is_first_node
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_node_ptr anos_list_t *节点指针
	 * @return anos_bool_t
	 * @note 判断是否为第一个节点(如果是浮空节点/头则返回 0)
	 */
	anos_bool_t anos_list_is_first_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr)
	{
		if (f_l_head_ptr == f_node_ptr)
		{
			// 无效节点或头自判断
			return 0;
		}
		return (!(!(f_node_ptr == f_l_head_ptr->m_next_ptr)));
	}

	/**
	 * @brief anos_list_is_last_node
	 * @param f_l_head_ptr anos_list_t *链表头指针
	 * @param f_node_ptr anos_list_t *节点指针
	 * @return anos_bool_t
	 * @note 判断是否为最后一个节点(如果是浮空节点/头则返回 0)
	 */
	anos_bool_t anos_list_is_last_node(anos_list_t *f_l_head_ptr, anos_list_t *f_node_ptr)
	{
		if (f_l_head_ptr == f_node_ptr)
		{
			// 无效节点或头自判断
			return 0;
		}
		return (!(!(f_node_ptr == f_l_head_ptr->m_pre_ptr)));
	}

	/**
	 * @brief 判断节点是否为头节点(哨兵节点)//!不建议使用此函数请使用 anos_list_is_float_node
	 * @param f_node_ptr anos_list_t *节点指针
	 * @return anos_bool_t
	 *         - 1: 是头节点
	 *         - 0: 不是头节点(包括无效输入)
	 * @note - 如果 f_node_ptr 为 NULL,返回 0
	 *       - 无法区分空链表和单节点链表(head + 1 * node),建议使用 anos_list_is_singular 检查单节点链表
	 *       - 由于存在局限性,不建议直接使用此函数
	 */
	// anos_bool_t anos_list_is_head(anos_list_t *f_node_ptr)
	// {
	// 	return (!(!(f_node_ptr->m_next_ptr == f_node_ptr->m_pre_ptr)));
	// }

	/**
	 * @brief anos_list_is_singular
	 * @param f_node_ptr anos_list_t *节点指针
	 * @return anos_bool_t
	 * @note 判断是否为单节点链表(head + 1 * node)
	 */
	anos_bool_t anos_list_is_singular(anos_list_t *f_l_head_ptr)
	{
		if (anos_list_is_empty(f_l_head_ptr))
		{
			return 0;
		}
		return (!(!(f_l_head_ptr->m_next_ptr == f_l_head_ptr->m_pre_ptr)));
	}

	/**
	 * @brief anos_list_is_float
	 * @param f_node_ptr anos_list_t *节点指针
	 * @return anos_bool_t
	 * @note 判断是否为初始化后的浮空单节点(头结点也适用)
	 */
	anos_bool_t anos_list_is_float_node(anos_list_t *f_node_ptr)
	{
		if ((f_node_ptr->m_next_ptr == f_node_ptr) && (f_node_ptr->m_pre_ptr == f_node_ptr))
		{
			return 1;
		}
		return 0;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
