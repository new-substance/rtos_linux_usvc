
//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-25 11:25:21
 * File Name: anosqueue.h
 * Module Name: anos queue
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-25
 * ------------------
 * Description:
 * 带有优先级标识的循环顺序队列(定长)模版
 *
 * 函数/宏调用顺序(以 int 队列为例)
 * 1. ANOS_QUEUE_CREAT_DEF(int, intQueue);
 * 2. ANOS_QUEUE_CREAT_INST_AND_PTR(intQueue, testQ, testQ_ptr);
 * 3. anos_queue_init(testQ_ptr, ANOS_QUEUE_TEST_MAXSIZE, ANOS_QUEUE_PRIORITY_2);
 * 4. 返回错误代码检查:
 * 			if (testQ_ptr->m_q_errCode != ANOS_QEOK)
 *			{
 *				printf("ERR: testQ_ptr errCode = %d\n\r", testQ_ptr->m_q_errCode);
 *			}
 * 5. user logic ...
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSQUEUE_H_PROTECT
#define __ANOSQUEUE_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "stdlib.h"
#include "anosdef.h"
#include "anossmm.h"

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

/**
 * @brief ANOS_QUEUE_MAXSIZE
 * @note ANOS队列长度,用户可以自行设计自己的队列长度,实际的队列容量是
 * 		传入队列 容量(f_cap) - 1,因为控制要求空缺一个队列元素位置
 */
#define ANOS_QUEUE_TEST_MAXSIZE 6U

#define _anos_queue_calloc anos_calloc
#define _anos_queue_free anos_free

/**
 * @brief ANOS_QUEUE_PRIORITY
 * @note ANOS 队列优先级(0-15被ANOS占用,0为最高优先级,用户
 * 		可用优先级为 16-127 共112个)
 */
#define ANOS_QUEUE_PRIORITY_NULL (-1)
#define ANOS_QUEUE_PRIORITY_0 (0)
#define ANOS_QUEUE_PRIORITY_1 (1)
#define ANOS_QUEUE_PRIORITY_2 (2)
#define ANOS_QUEUE_PRIORITY_3 (3)
#define ANOS_QUEUE_PRIORITY_4 (4)
#define ANOS_QUEUE_PRIORITY_5 (5)
#define ANOS_QUEUE_PRIORITY_6 (6)
#define ANOS_QUEUE_PRIORITY_7 (7)
// anos used priority...
#define ANOS_QUEUE_PRIORITY_USR0 (16)
	// user used priority...

/**
 * @brief anos queue error code
 * @note 队列错误代码
 */
#define ANOS_QEOK (0)	  // 无错误
#define ANOS_QERROR (-1)  // 队列错误
#define ANOS_QEFULL (-2)  // 队满错误
#define ANOS_QEEMPTY (-3) // 队空错误
#define ANOS_QEOOM (-4)	  // out of memory 内存溢出错误
#define ANOS_QEFREE (-5)  // 释放空指针错误
#define ANOS_QEAT (-5)	  // 查找特定位置元素错误

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

/**
 * @brief ANOS_QUEUE_CREAT_DEF 创建队列数据结构定义
 * @param _______para________
 * @param elem_type 排队数据类型
 * @param q_name 队列名组份
 * @param ______member_______
 * @param m_q_errCode 队列错误码
 *        有效参数:
 *        - \b ANOS_QEOK
 *        - \b ANOS_QERROR
 *        - \b ANOS_QEFULL
 *        - \b ANOS_QEEMPTY
 *        - \b ANOS_QEOOM
 *        - \b ANOS_QEFREE
 *        - \b ANOS_QEAT
 * @param m_cap int32_t capacity 容量
 * @param m_front_ix int32_t 队首下标
 * @param m_rear_ix int32_t 队尾下标
 * @param m_priority int8_t 队列优先级
 * @param m_elemArr_ptr elem_type * 队列数据数组指针
 * @note 顺序队列
 */
#define ANOS_QUEUE_CREAT_DEF(elem_type, q_name) \
	typedef struct anos_queue_##q_name          \
	{                                           \
		int8_t m_q_errCode;                     \
		int32_t m_cap;                          \
		int32_t m_front_ix;                     \
		int32_t m_rear_ix;                      \
		int8_t m_priority;                      \
		elem_type *m_elemArr_ptr;               \
	} anos_queue_##q_name##_t;

/**
 * @brief ANOS_QUEUE_CREAT_INST_AND_PTR
 * @param q_name 队列名组份
 * @param q_inst 队列实例
 * @param q_ptr 队列指针
 * @note 定义队列实例与对应指针
 */
#define ANOS_QUEUE_CREAT_INST_AND_PTR(q_name, q_inst, q_ptr) \
	anos_queue_##q_name##_t q_inst;                          \
	anos_queue_##q_name##_t *q_ptr = &q_inst;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

/**
 * @brief anos_queue_init
 * @param f_queue_ptr 队列指针
 * @param f_cap 队列容量
 * @param f_priority 队列优先级
 *        有效参数:
 *        - \b ANOS_QUEUE_PRIORITY_NULL
 *        - \b ANOS_QUEUE_PRIORITY_0
 *        - \b ...
 *        - \b ANOS_QUEUE_PRIORITY_15
 *        - \b ANOS_QUEUE_PRIORITY_USR0
 *        - \b ...
 * @return m_q_errCode:ANOS_QEOOM(队列元素内存申请失败),ANOS_QEOK
 */
#define anos_queue_init(f_queue_ptr, f_cap, f_priority)                                                                     \
	do                                                                                                                      \
	{                                                                                                                       \
		(f_queue_ptr)->m_q_errCode = ANOS_QEOK;                                                                             \
		(f_queue_ptr)->m_cap = f_cap;                                                                                       \
		(f_queue_ptr)->m_front_ix = 0;                                                                                      \
		(f_queue_ptr)->m_rear_ix = 0;                                                                                       \
		(f_queue_ptr)->m_priority = f_priority;                                                                             \
		(f_queue_ptr)->m_elemArr_ptr = _anos_queue_calloc(1, sizeof(*(f_queue_ptr)->m_elemArr_ptr) * (f_queue_ptr)->m_cap); \
		if ((f_queue_ptr)->m_elemArr_ptr == ANOS_NULL)                                                                      \
		{                                                                                                                   \
			(f_queue_ptr)->m_q_errCode = ANOS_QEOOM;                                                                        \
		}                                                                                                                   \
		else                                                                                                                \
		{                                                                                                                   \
			(f_queue_ptr)->m_q_errCode = ANOS_QEOK;                                                                         \
		}                                                                                                                   \
	} while (0)

/**
 * @brief anos_queue_set_priority
 * @param f_queue_ptr 队列指针
 * @param f_priority 队列优先级
 *        有效参数:
 *        - \b ANOS_QUEUE_PRIORITY_NULL
 *        - \b ANOS_QUEUE_PRIORITY_0
 *        - \b ...
 *        - \b ANOS_QUEUE_PRIORITY_15
 *        - \b ANOS_QUEUE_PRIORITY_USR0
 *        - \b ...
 * @note 设置队列优先级
 */
#define anos_queue_set_priority(f_queue_ptr, f_priority) ((f_queue_ptr)->m_priority = f_priority)

/**
 * @brief anos_queue_clean
 * @param f_queue_ptr 队列指针
 * @note 清空队列(保留 m_elemArr_ptr 内存)
 */
#define anos_queue_clean(f_queue_ptr)  \
	do                                 \
	{                                  \
		(f_queue_ptr)->m_front_ix = 0; \
		(f_queue_ptr)->m_rear_ix = 0;  \
	} while (0)
/**
 * @brief anos_queue_distory
 * @param f_queue_ptr 队列指针
 * @note 销毁队列(释放 m_elemArr_ptr 内存)
 * @return m_q_errCode:ANOS_QEFREE(对空指针free),ANOS_QEOK
 */
#define anos_queue_distory(f_queue_ptr)                     \
	do                                                      \
	{                                                       \
		anos_queue_clean(f_queue_ptr);                      \
		if ((f_queue_ptr)->m_elemArr_ptr != ANOS_NULL)      \
		{                                                   \
			(f_queue_ptr)->m_q_errCode = ANOS_QEOK;         \
			_anos_queue_free((f_queue_ptr)->m_elemArr_ptr); \
			(f_queue_ptr)->m_elemArr_ptr = ANOS_NULL;       \
		}                                                   \
		else                                                \
		{                                                   \
			(f_queue_ptr)->m_q_errCode = ANOS_QEFREE;       \
		}                                                   \
	} while (0)

/**
 * @brief anos_queue_get_cap
 * @param f_queue_ptr 队列指针
 * @note 获取队列容量
 */
#define anos_queue_get_cap(f_queue_ptr) ((f_queue_ptr)->m_cap)
/**
 * @brief anos_queue_get_used
 * @param f_queue_ptr 队列指针
 * @note 获取队列占用量
 */
#define anos_queue_get_used(f_queue_ptr) (((f_queue_ptr)->m_rear_ix - (f_queue_ptr)->m_front_ix + (f_queue_ptr)->m_cap) % (f_queue_ptr)->m_cap)
/**
 * @brief anos_queue_get_remain
 * @param f_queue_ptr 队列指针
 * @note 获取剩余可用队列容量
 */
#define anos_queue_get_remain(f_queue_ptr) (anos_queue_get_cap(f_queue_ptr) - anos_queue_get_used(f_queue_ptr) - 1)
/**
 * @brief anos_queue_peek_front
 * @param f_queue_ptr 队列指针
 * @note Peek队首元素,不真正出队
 * @return f_deqElem: 0(队空);队首元素
 * @return m_q_errCode: ANOS_QEEMPTY(队空);ANOS_QEOK
 */
#define anos_queue_peek_front(f_queue_ptr)                                             \
	(anos_queue_is_empty(f_queue_ptr) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEEMPTY, 0) \
									  : ((f_queue_ptr)->m_q_errCode = ANOS_QEOK,       \
										 f_queue_ptr->m_elemArr_ptr[(((f_queue_ptr)->m_front_ix + 1) % (f_queue_ptr)->m_cap)]))
/**
 * @brief anos_queue_peek_rear
 * @param f_queue_ptr 队列指针
 * @note Peek队尾元素,不真正出队
 * @return f_deqElem: 0(队空);队尾元素
 * @return m_q_errCode: ANOS_QEEMPTY(队空);ANOS_QEOK
 */
#define anos_queue_peek_rear(f_queue_ptr)                                              \
	(anos_queue_is_empty(f_queue_ptr) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEEMPTY, 0) \
									  : ((f_queue_ptr)->m_q_errCode = ANOS_QEOK,       \
										 (f_queue_ptr)->m_rear_ix))
/**
 * @brief anos_queue_peek_at
 * @param f_queue_ptr 队列指针
 * @param f_ix 寻找索引
 * @return 0(队长不足);整个队列中下标为 f_ix 处的元素(无关是否入队)
 * @note 返回整个队列中下标为 f_ix 处的元素,查看 front 时数据往往无效,应该 +1 才是队首数据, front 一般指向无效数据
 */
#define anos_queue_peek_at(f_queue_ptr, f_ix) ((anos_queue_get_used(f_queue_ptr) < (int32_t)f_ix) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEAT, 0) \
																								  : ((f_queue_ptr)->m_q_errCode = ANOS_QEOK, (f_queue_ptr)->m_elemArr_ptr[(f_ix) % (f_queue_ptr)->m_cap]))
/**
 * @brief anos_queue_is_empty
 * @param f_queue_ptr 队列指针
 * @note 队列空断言
 */
#define anos_queue_is_empty(f_queue_ptr) (!(!((f_queue_ptr)->m_front_ix == (f_queue_ptr)->m_rear_ix)))
/**
 * @brief anos_queue_is_full
 * @param f_queue_ptr 队列指针
 * @note 队列满断言
 */
#define anos_queue_is_full(f_queue_ptr) (!(!(((f_queue_ptr)->m_rear_ix + 1) % anos_queue_get_cap(f_queue_ptr) == (f_queue_ptr)->m_front_ix)))
/**
 * @brief anos_queue_enq
 * @param f_queue_ptr 队列指针
 * @param f_elem 入队元素
 * @return m_q_errCode:ANOS_QEFULL(队满),ANOS_QEOK
 * @note 元素入队
 */
#define anos_queue_enq(f_queue_ptr, f_elem)                                                                               \
	(anos_queue_is_full(f_queue_ptr) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEFULL, ANOS_QEFULL)                            \
									 : ((f_queue_ptr)->m_rear_ix = ((f_queue_ptr)->m_rear_ix + 1) % (f_queue_ptr)->m_cap, \
										(f_queue_ptr)->m_elemArr_ptr[(f_queue_ptr)->m_rear_ix] = f_elem,                  \
										(f_queue_ptr)->m_q_errCode = ANOS_QEOK, ANOS_QEOK))
/**
 * @brief anos_queue_jpq
 * @param f_queue_ptr 队列指针
 * @param f_elem 入队元素
 * @return m_q_errCode:ANOS_QEFULL(队满),ANOS_QEOK
 * @note 元素插队(从队首入队)
 */
#define anos_queue_jpq(f_queue_ptr, f_elem)                                                                                                        \
	(anos_queue_is_full(f_queue_ptr) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEFULL, ANOS_QEFULL)                                                     \
									 : ((f_queue_ptr)->m_elemArr_ptr[(f_queue_ptr)->m_front_ix] = f_elem,                                          \
										(f_queue_ptr)->m_front_ix = ((f_queue_ptr)->m_front_ix - 1 + (f_queue_ptr)->m_cap) % (f_queue_ptr)->m_cap, \
										(f_queue_ptr)->m_q_errCode = ANOS_QEOK, ANOS_QEOK))
/**
 * @brief anos_queue_deq
 * @param f_queue_ptr 队列指针
 * @return f_deqElem:  0(队空);出队元素
 * @return m_q_errCode:  ANOS_QEEMPTY(队空);ANOS_QEOK
 * @note 元素出队
 */
#define anos_queue_deq(f_queue_ptr)                                                                                          \
	(anos_queue_is_empty(f_queue_ptr) ? ((f_queue_ptr)->m_q_errCode = ANOS_QEEMPTY, 0)                                       \
									  : ((f_queue_ptr)->m_front_ix = ((f_queue_ptr)->m_front_ix + 1) % (f_queue_ptr)->m_cap, \
										 (f_queue_ptr)->m_q_errCode = ANOS_QEOK,                                             \
										 (f_queue_ptr)->m_elemArr_ptr[(f_queue_ptr)->m_front_ix]))
/**
 * @brief 获取对应位置下标宏
 */
#define anos_queue_get_front_ix(f_queue_ptr) ((f_queue_ptr)->m_front_ix)
#define _get_front_ix(f_queue_ptr) anos_queue_get_front_ix(f_queue_ptr)

#define anos_queue_get_rear_ix(f_queue_ptr) ((f_queue_ptr)->m_rear_ix)
#define _get_rear_ix(f_queue_ptr) anos_queue_get_rear_ix(f_queue_ptr)

#define anos_queue_get_next_ix(f_queue_ptr, f_refIx) ((f_refIx + 1) % (f_queue_ptr)->m_cap)
#define _get_next_ix(f_queue_ptr, f_refIx) anos_queue_get_next_ix(f_queue_ptr, f_refIx)

/**
 * @brief anos_queue_foreach
 * @param f_queue_ptr 队列指针
 * @param f_e_iterator 元素迭代器
 * @note 遍历队列有效元素((front + 1) % cap -> rear)
 */
#define anos_queue_foreach(f_queue_ptr, f_e_iterator)                                        \
	for (int32_t _lk = 1, _ix = ((_get_front_ix(f_queue_ptr) + 1) % ((f_queue_ptr)->m_cap)); \
		 (!(!(_lk))) && (_ix != ((_get_rear_ix(f_queue_ptr) + 1) % ((f_queue_ptr)->m_cap))); \
		 _lk = !_lk, _ix = _get_next_ix(f_queue_ptr, _ix))                                   \
		for (f_e_iterator = (f_queue_ptr)->m_elemArr_ptr[_ix]; _lk; _lk = !_lk)
	// printf("_ix = %d, _lk = %d, _get_front_ix = %d , _get_rear_ix = %d \n\r", _ix, _lk, _get_front_ix(f_queue_ptr), _get_rear_ix(f_queue_ptr))

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSQUEUE_H_PROTECT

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