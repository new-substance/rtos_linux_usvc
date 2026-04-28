//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-25 17:11:02
 * File Name: anoshash.c
 * Module Name: anoshash.h
 * Target Devices: anos hash list
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-25
 * ------------------
 * Description:
 * ANOS_HASH 隐式哨兵哈希表库
 * 基于链式冲突解决策略的高效哈希表实现
 *
 * ## 设计特性
 * 1. 自动容量对齐 - 强制哈希表容量为2的次幂,优化哈希计算性能
 * 2. 双模式哈希支持:
 *    - 默认模式:整型键快速哈希 (Knuth乘法哈希)
 *    - 扩展模式:支持自定义键类型和哈希算法
 * 3. 隐式哨兵设计 - 通过链表头指针实现快速插入/删除
 * 4. 线程安全策略 - 需用户自行实现互斥锁机制
 *
 * ## 内存管理规范
 * - 键/值内存:由调用方管理生命周期
 * - 节点内存:库内部自动管理
 * - 哈希表实例:必须通过anos_hash_table_destroy()释放
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "stdlib.h"
#include "anoscore.h"
#include "anossmm.h"
#include "anoshash.h"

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
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static uint32_t anos_hash_fun_default(const void *f_key_ptr, uint32_t f_hashTableCap);
	static anos_bool_t anos_hash_keycmp_func_default(const void *f_key1_ptr, const void *f_key2_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	/**
	 * @brief Knuth乘法哈希方法
	 * @param f_key_ptr 键指针 (直接取 uint32_t 值)
	 *
	 * @param f_hashTableCap 哈希表桶数
	 * @return (uint32_t) 桶索引
	 * @note 算出前导零个数并移位,这样比求模快,但是要求桶个数是2的次幂
	 */
	static uint32_t anos_hash_fun_default(const void *f_key_ptr, uint32_t f_hashTableCap)
	{
		uint32_t r_bucketIx;
		r_bucketIx = (((*((uint32_t *)f_key_ptr)) * ANOS_HASH_KNUTH_FACTOR) >>
					  (32 - __builtin_clz(f_hashTableCap))) &
					 (f_hashTableCap - 1);
		return (r_bucketIx);
	}

	/**
	 * @brief "数值比较" 键比较方法 (直接比较 uint32_t 值)
	 * @param f_key1_ptr 键1指针
	 * @param f_key2_ptr 键2指针
	 * @return (anos_bool_t) ANOS_TRUE 匹配, ANOS_FALSE 不匹配
	 */
	static anos_bool_t anos_hash_keycmp_func_default(const void *f_key1_ptr, const void *f_key2_ptr)
	{
		return ((*((uint32_t *)f_key1_ptr)) == (*((uint32_t *)f_key2_ptr)) ? ANOS_TRUE : ANOS_FALSE);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 创建一个新的哈希表
	 * @param f_hashTableCap 桶数
	 * @param f_hash_fun_ptr 用户自定义哈希函数,输入键和模数,返回桶索引;若为 NULL,使用默认函数
	 * @param f_keycmp_func_ptr 用户自定义键比较函数,返回 0 表示相等,非 0 表示不相等;若为 NULL,使用默认函数
	 * @param f_init_func_ptr 用户自定义键哈希表初始化函数,为NULL只报警告不执行函数
	 * @param f_initFunUsrPara_ptr 用户自定义键哈希表初始化函数参数,为NULL只报警告不执行函数
	 * @return anos_hash_table_t * 成功返回哈希表指针,失败返回 ANOS_NULL
	 * @note 默认使用 "Knuth乘法哈希方法" 与 "数值比较" 键比较方法,另外//!哈希表容量会被强制上对齐到2的次幂
	 */
	anos_hash_table_t *anos_hash_table_create(uint32_t f_hashTableCap,
											  anos_hash_func_ptr f_hash_fun_ptr,
											  anos_hash_keycmp_func_ptr f_keycmp_func_ptr,
											  anos_hash_init_fuc_ptr f_init_func_ptr,
											  void *f_initFunUsrPara_ptr)
	{
		anos_hash_node_t *tmpBucket_ptr;
		anos_hash_table_t *r_hashTable_ptr;
		anos_err_t r;

		// 初始化哈希表
		r_hashTable_ptr = (anos_hash_table_t *)anos_calloc(1, sizeof(anos_hash_table_t));
		if (r_hashTable_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Failed to allocate HashTable!\n\r");
			return ANOS_NULL;
		}

		// 初始化桶
		r_hashTable_ptr->m_cap = _anos_next_pow2(f_hashTableCap);
		if (r_hashTable_ptr->m_cap > ANOS_HASH_CAPACITY_MAXNUM)
		{
			anos_free(r_hashTable_ptr);
			LOCAL_PRINTF("ERR: Too Large HashTable Capacity!\n\r");
			return ANOS_NULL;
		}

		r_hashTable_ptr->m_buckets_pp = (anos_hash_node_t **)anos_calloc(r_hashTable_ptr->m_cap,
																		 sizeof(anos_hash_node_t *));
		if (r_hashTable_ptr->m_buckets_pp == ANOS_NULL)
		{
			anos_free(r_hashTable_ptr);
			r_hashTable_ptr = ANOS_NULL;
			LOCAL_PRINTF("ERR: Failed to allocate Hash Buckets!\n\r");
			return ANOS_NULL;
		}

		// 初始化相关操作函数
		r_hashTable_ptr->m_hash_func_ptr = f_hash_fun_ptr ? f_hash_fun_ptr : anos_hash_fun_default;
		r_hashTable_ptr->m_keycmp_func_ptr = f_keycmp_func_ptr ? f_keycmp_func_ptr : anos_hash_keycmp_func_default;
		r_hashTable_ptr->m_init_func_ptr = f_init_func_ptr;
		r_hashTable_ptr->m_initFunUsrPara_ptr = f_initFunUsrPara_ptr;

		if (r_hashTable_ptr->m_init_func_ptr != ANOS_NULL)
		{
			r = r_hashTable_ptr->m_init_func_ptr(r_hashTable_ptr, f_initFunUsrPara_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: Failed to init Hash Table!\n\r");
				return ANOS_NULL;
			}
		}
		else
		{
			LOCAL_PRINTF("WAR: Hash Table[%p] No Init Function!\n\r", r_hashTable_ptr);
		}

		return r_hashTable_ptr;
	}

	/**
	 * @brief 销毁哈希链表
	 * @param f_hash_table_ptr 待销毁哈希链表指针
	 * @return anos_err_t
	 * @note 所有桶内的所有节点也会被 free
	 */
	anos_err_t anos_hash_table_destroy(anos_hash_table_t *f_hash_table_ptr)
	{
		uint32_t ix;
		anos_hash_node_t *tmphashNode_ptr;
		anos_hash_node_t *tmphashNodeNext_ptr;

		if (f_hash_table_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_destroy NULL!\n\r");
			return ANOS_ERROR;
		}

		if (f_hash_table_ptr->m_buckets_pp == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_destroy Free m_buckets_pp NULL!\n\r");
			return ANOS_ERROR;
		}
		//* free桶内节点
		for (ix = 0; ix < f_hash_table_ptr->m_cap; ix++)
		{
			tmphashNode_ptr = f_hash_table_ptr->m_buckets_pp[ix];
			while (tmphashNode_ptr != ANOS_NULL)
			{
				tmphashNodeNext_ptr = tmphashNode_ptr->m_hashNodeNext_ptr;
				anos_free(tmphashNode_ptr);
				tmphashNode_ptr = tmphashNodeNext_ptr;
			}
		}
		//* 释放桶
		anos_free(f_hash_table_ptr->m_buckets_pp);
		//* 释放哈希表
		anos_free(f_hash_table_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 将键值对加入哈希表
	 * @param f_hash_table_ptr 哈希表指针
	 * @param f_key_ptr 键指针
	 * @param f_val_ptr 值指针
	 * @return anos_err_t
	 * @note 可能会申请对应哈希节点,如果相关键值已经存在则会直接替
	 * 		换,但是此时不会释放 f_val_ptr 相关内存
	 */
	anos_err_t anos_hash_table_add(anos_hash_table_t *f_hash_table_ptr,
								   const void *f_key_ptr,
								   const void *f_val_ptr)
	{
		uint32_t bucketIx;
		anos_hash_node_t *tmpHashNode_ptr;
		anos_hash_node_t *newHashNode_ptr;

		if (f_hash_table_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_add NULL!\n\r");
			return ANOS_ERROR;
		}
		if (f_key_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_add f_key_ptr NULL!\n\r");
			return ANOS_ERROR;
		}
		if (f_val_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_add f_val_ptr NULL!\n\r");
			return ANOS_ERROR;
		}

		//* 哈希找桶
		bucketIx = f_hash_table_ptr->m_hash_func_ptr(f_key_ptr, f_hash_table_ptr->m_cap);

		if (bucketIx >= f_hash_table_ptr->m_cap)
		{
			LOCAL_PRINTF("ERR: hash_table_add bucketIx overflow!\n\r");
			return ANOS_ERROR;
		}

		tmpHashNode_ptr = f_hash_table_ptr->m_buckets_pp[bucketIx];

		//* 查找并更新已有键值
		while (tmpHashNode_ptr != ANOS_NULL)
		{
			if (f_hash_table_ptr->m_keycmp_func_ptr(tmpHashNode_ptr->m_key_ptr, f_key_ptr) == ANOS_TRUE)
			{
				tmpHashNode_ptr->m_val_ptr = f_val_ptr;
				//LOCAL_PRINTF("CWR: hash_table_add Key Readded!\n\r"); // 如果重复添加键可能会出现内存泄漏问题
				return ANOS_EOK;
			}
			tmpHashNode_ptr = tmpHashNode_ptr->m_hashNodeNext_ptr;
		}

		//* 如果没有已有键值则新建键值并加入桶中
		newHashNode_ptr = (anos_hash_node_t *)anos_calloc(1, sizeof(anos_hash_node_t));
		if (newHashNode_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_add newHashNode_ptr NULL!\n\r");
			return ANOS_ERROR;
		}
		// 入桶(头插)
		newHashNode_ptr->m_key_ptr = f_key_ptr;
		newHashNode_ptr->m_val_ptr = f_val_ptr;
		newHashNode_ptr->m_hashNodeNext_ptr = f_hash_table_ptr->m_buckets_pp[bucketIx];
		f_hash_table_ptr->m_buckets_pp[bucketIx] = newHashNode_ptr;
		return ANOS_EOK;
	}

	/**
	 * @brief 从哈希表中删除指定键及其值
	 * @param f_hash_table_ptr 哈希表指针
	 * @param f_key_ptr 键指针
	 * @return anos_err_t
	 * @note 对应哈希节点会被释放
	 */
	anos_err_t anos_hash_table_del(anos_hash_table_t *f_hash_table_ptr, const void *f_key_ptr)
	{
		uint32_t bucketIx;
		anos_hash_node_t *cur_ptr;
		anos_hash_node_t *pre_ptr;

		if (f_hash_table_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_del NULL!\n\r");
			return ANOS_ERROR;
		}
		if (f_key_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_del f_key_ptr NULL!\n\r");
			return ANOS_ERROR;
		}

		//* 哈希找桶
		bucketIx = f_hash_table_ptr->m_hash_func_ptr(f_key_ptr, f_hash_table_ptr->m_cap);
		if (bucketIx >= f_hash_table_ptr->m_cap)
		{
			LOCAL_PRINTF("ERR: hash_table_del bucketIx overflow!\n\r");
			return ANOS_ERROR;
		}
		cur_ptr = f_hash_table_ptr->m_buckets_pp[bucketIx];
		pre_ptr = ANOS_NULL;
		//* 查找并删除待删除键值
		while (cur_ptr != ANOS_NULL)
		{
			if (f_hash_table_ptr->m_keycmp_func_ptr(cur_ptr->m_key_ptr, f_key_ptr) == ANOS_TRUE)
			{
				if (pre_ptr == ANOS_NULL) // 如果头节点就匹配那就删除头结点
				{
					f_hash_table_ptr->m_buckets_pp[bucketIx] = cur_ptr->m_hashNodeNext_ptr;
				}
				else // 如果是非头结点匹配那么就删除匹配节点
				{
					pre_ptr->m_hashNodeNext_ptr = cur_ptr->m_hashNodeNext_ptr;
				}
				anos_free(cur_ptr);
				return ANOS_EOK;
			}
			pre_ptr = cur_ptr;
			cur_ptr = cur_ptr->m_hashNodeNext_ptr;
		}
		//* 未找到键
		//LOCAL_PRINTF("ERR: hash_table_del no Such Key!\n\r");
		return ANOS_ERROR;
	}

	/**
	 * @brief 在哈希表中查找键对应的值
	 * @param f_hash_table_ptr 哈希表指针
	 * @param f_key_ptr 键指针
	 * @return (void *) m_val_ptr , 返回对应的值指针
	 * @note 错误或无键值时返回NULL
	 */
	void *anos_hash_table_find(anos_hash_table_t *f_hash_table_ptr, const void *f_key_ptr)
	{
		uint32_t bucketIx;
		anos_hash_node_t *tmpHashNode_ptr;
		if (f_hash_table_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_find NULL!\n\r");
			return ANOS_NULL;
		}
		if (f_key_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: hash_table_find f_key_ptr NULL!\n\r");
			return ANOS_NULL;
		}
		//* 哈希找桶
		bucketIx = f_hash_table_ptr->m_hash_func_ptr(f_key_ptr, f_hash_table_ptr->m_cap);
		if (bucketIx >= f_hash_table_ptr->m_cap)
		{
			LOCAL_PRINTF("ERR: hash_table_find bucketIx overflow!\n\r");
			return ANOS_NULL;
		}
		tmpHashNode_ptr = f_hash_table_ptr->m_buckets_pp[bucketIx];

		//* 对比键并返回值
		while (tmpHashNode_ptr != ANOS_NULL)
		{
			if (f_hash_table_ptr->m_keycmp_func_ptr(tmpHashNode_ptr->m_key_ptr, f_key_ptr) == ANOS_TRUE)
			{
				return (tmpHashNode_ptr->m_val_ptr);
			}
			tmpHashNode_ptr = tmpHashNode_ptr->m_hashNodeNext_ptr;
		}
		// 未找到键//!(某些情况下也允许查空,因此这里不再报错)
		// LOCAL_PRINTF("WAR: hash_table_find no Such Key!\n\r");
		return ANOS_NULL;
	}

#ifdef __cplusplus
}
#endif // Compatible C++