//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-25 17:08:44
 * File Name: anoshash.h
 * Module Name: anos hash list
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-25
 * ------------------
 * Description:
 * 哈希结构
 *
 * eg1:
 * 	anos_hash_node_t *itHashNode_ptr;
 * 	anos_usvcd_t *itSvc_ptr;
 * 	anos_hash_node_t *tmpHashNode_ptr;
 * 	anos_hash_table_foreach_safe(g_anos_usvc_ht_ptr, itHashNode_ptr, tmpHashNode_ptr)
 * 	{
 * 		itSvc_ptr = (anos_usvcd_t *)itHashNode_ptr->m_key_ptr;
 * 		...
 * 	}
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_HASH_H_PROTECT
#define __ANOS_HASH_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/
//* 哈希算法相关
#define ANOS_HASH_KNUTH_FACTOR 2654435761U // Knuth哈希常数
// #define ANOS_HASH_KNUTH_FACTOR 2654435769U // Knuth哈希常数
#define ANOS_HASH_CAPACITY_MAXNUM 4096 // 最大桶容量

//* hash 节点操作

/**
 * @brief 初始化哈希节点
 * @note m_hashNodeNext_ptr 设置为 NULL
 * 		m_key_ptr 设置为 NULL
 *		m_val_ptr 设置为 NULL
 */
#define anos_hash_node_init(f_hashNode_ptr)                 \
	do                                                      \
	{                                                       \
		((f_hashNode_ptr)->m_hashNodeNext_ptr = ANOS_NULL); \
		(f_hashNode_ptr)->m_key_ptr = ANOS_NULL;            \
		(f_hashNode_ptr)->m_val_ptr = ANOS_NULL;            \
	} while (0)

/**
 * @brief hash节点到entry
 * @param f_hashNode_ptr 哈希节点指针
 * @param c_type 包含哈希节点的容器名
 * @param memb_name 位于容器中的哈希节点成员名
 */
#define anos_hash_list_entry(f_hashNode_ptr, c_type, memb_name) \
	anos_list_entry((f_hashNode_ptr),                           \
					(c_type),                                   \
					(memb_name))

/**
 * @brief 在哈希表中找到特定桶指针
 * @param f_hashTable_ptr  哈希表实例指针
 * @param f_bucket_ix 需要找到的桶索引
 * @return buckets_ix_ptr 第ix个桶指针
 * @note f_bucket_ix 需要小于 f_hashTableCap!
 */
#define anos_hash_find_bucket_p(f_hashTable_ptr, f_bucket_ix) (((uint32_t)(f_bucket_ix) < (f_hashTable_ptr)->m_cap) ? (anos_hash_node_t *)(*((f_hashTable_ptr)->m_buckets_pp + (f_bucket_ix))) : ANOS_NULL)

	typedef uint32_t (*anos_hash_func_ptr)(const void *f_key, uint32_t f_hashTableCap);		  // 哈希函数指针
	typedef anos_bool_t (*anos_hash_keycmp_func_ptr)(const void *f_key1, const void *f_key2); // 键比较函数指针

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 哈希节点
	 * @param m_hashNodeNext_ptr 下一节点指针
	 * @param m_key 键
	 * @param m_val 值
	 */
	typedef struct anos_hash_node anos_hash_node_t;
	struct anos_hash_node
	{
		anos_hash_node_t *m_hashNodeNext_ptr;
		void *m_key_ptr;
		void *m_val_ptr;
	};

	/**
	 * @brief 哈希表结构
	 * @param m_buckets 桶链表
	 * @param m_hash_func_ptr 哈希函数
	 * @param m_keycmp_func_ptr 键比较函数
	 * @param m_init_func_ptr 哈希表初始化函数
	 * @param m_initFunUsrPara_ptr 哈希表初始化函数参数
	 */
	typedef struct anos_hash_table anos_hash_table_t;

	typedef anos_err_t (*anos_hash_init_fuc_ptr)(anos_hash_table_t *f_hashTable, void *usrPara_ptr); // 哈希初始化函数

	struct anos_hash_table
	{
		anos_hash_node_t **m_buckets_pp;			 // 桶数组
		uint32_t m_cap;								 // 桶数(表头容量)
		anos_hash_func_ptr m_hash_func_ptr;			 // 哈希函数指针
		anos_hash_keycmp_func_ptr m_keycmp_func_ptr; // 键比较函数指针
		anos_hash_init_fuc_ptr m_init_func_ptr;		 // 哈希表初始化函数
		void *m_initFunUsrPara_ptr;					 // 哈希表初始化函数参数
	};

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_hash_table_t *anos_hash_table_create(uint32_t f_hashTableCap,
													 anos_hash_func_ptr f_hash_fun_ptr,
													 anos_hash_keycmp_func_ptr f_keycmp_func_ptr,
													 anos_hash_init_fuc_ptr f_init_func_ptr,
													 void *f_initFunUsrPara_ptr);
	extern anos_err_t anos_hash_table_destroy(anos_hash_table_t *f_hash_table_ptr);
	extern anos_err_t anos_hash_table_add(anos_hash_table_t *f_hash_table_ptr, const void *f_key_ptr, const void *f_val_ptr);
	extern anos_err_t anos_hash_table_del(anos_hash_table_t *f_hash_table_ptr, const void *f_key_ptr);
	extern void *anos_hash_table_find(anos_hash_table_t *f_hash_table_ptr, const void *f_key_ptr);

/**
 * @brief 安全遍历哈希表中的所有键值对
 * @param f_hash_table_ptr (anos_hash_table_t*) 指向哈希表的指针
 * @param itHashNode_ptr (anos_hash_node_t *) 迭代节点指针,用于访问当前键值对
 * @param tmpHashNode_ptr (anos_hash_node_t *) 临时节点指针,用于安全遍历(保存下一个节点)
 * @note 遍历所有桶及其链表,支持在循环体内删除节点,使用者需确保先Creat哈希表
 */
#define anos_hash_table_foreach_safe(f_hash_table_ptr, itHashNode_ptr, tmpHashNode_ptr)                                                                          \
	for (uint32_t ix = 0; ix < (f_hash_table_ptr)->m_cap; ix++)                                                                                                  \
		for ((itHashNode_ptr) = (f_hash_table_ptr)->m_buckets_pp[ix], (tmpHashNode_ptr) = ((itHashNode_ptr) ? (itHashNode_ptr)->m_hashNodeNext_ptr : ANOS_NULL); \
			 (itHashNode_ptr) != ANOS_NULL;                                                                                                                      \
			 (itHashNode_ptr) = (tmpHashNode_ptr), (tmpHashNode_ptr) = ((itHashNode_ptr) ? (itHashNode_ptr)->m_hashNodeNext_ptr : ANOS_NULL))

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_HASH_H_PROTECT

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