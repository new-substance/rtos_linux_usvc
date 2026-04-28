//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-03 11:01:02
 * File Name: anossmm.h
 * Module Name: ANOS Safe Memory Manage
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-03
 * ------------------
 * Description:
 * 轻量化的 带有哨兵 校验 毒化的 ANOS安全内存分配库
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSSMM_H_PROTECT
#define __ANOSSMM_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "stdlib.h"
#include "anosdef.h"
#include "anoscore.h"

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

#ifndef ANOS_SMM_ENABLE
/**
 * @brief 是否启用安全内存检测(默认关闭)
 */
#define ANOS_SMM_ENABLE 1
#endif

#ifndef ANOS_SMM_ENABLE_SENTINEL
/**
 * @brief 哨兵模式(默认关闭)
 */
#define ANOS_SMM_ENABLE_SENTINEL 1
#endif

#ifndef ANOS_SMM_ENABLE_POISON
/**
 * @brief 毒化模式(默认关闭)
 */
#define ANOS_SMM_ENABLE_POISON 1
#endif

/**
 * @brief 内存对齐字节数(默认为4)
 */
#define ANOS_SMM_ALIGNMENT (4U)

	/**
	 * @brief 哨兵值和毒化值定义
	 */

#define ANOS_SMM_SENT_VALUE1 0xDEADBEEF // 哨兵值1 Dead Beef
#define ANOS_SMM_SENT_VALUE2 0xABADF00D // 哨兵值2 A Bad Food
#define ANOS_SMM_POISON_ALLOC 0xBA		// 分配时的毒化值 BAD
#define ANOS_SMM_POISON_FREE 0xDE		// 释放时的毒化值 DEAD

	/**
	 * @brief 内存状态定义
	 */

#define ANOS_SMM_MEM_STATE_UNINIT 0x00 // 未初始化
#define ANOS_SMM_MEM_STATE_INIT 0x01   // 已初始化
#define ANOS_SMM_MEM_STATE_FREED 0x02  // 已释放

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 内存错误码定义
	 * @param anos_smm_err_t
	 *        有效参数:
	 *        - \b e_smm_ok 无错误
	 *        - \b e_smm_null 空指针错误
	 *        - \b e_smm_sentHead 头部哨兵值损坏
	 *        - \b e_smm_sentTail 尾部哨兵值损坏
	 *        - \b e_smm_stateErr 状态错误(未初始化使用或双重释放)
	 *        - \b e_smm_poisonErr 毒化值破坏
	 */
	typedef enum
	{
		e_smm_ok = 0,		 // 无错误
		e_smm_null = -1,	 // 空指针错误
		e_smm_sentHead = -2, // 头部哨兵值损坏
		e_smm_sentTail = -3, // 尾部哨兵值损坏
		e_smm_stateErr = -4, // 状态错误(未初始化使用或双重释放)
		e_smm_poisonErr = -5 // 毒化值破坏
	} anos_smm_err_t;

	/**
	 * @brief 内存块头部结构
	 * @param anos_smm_hdr_t
	 *        有效参数:
	 *        - \b m_headSent1 头部哨兵值1(仅在哨兵模式下存在)
	 *        - \b m_headSent2 头部哨兵值2(仅在哨兵模式下存在)
	 *        - \b m_size 分配的内存大小(B)
	 *        - \b m_state 内存状态
	 */
	typedef struct
	{
#if ANOS_SMM_ENABLE_SENTINEL
		uint32_t m_headSent1;
		uint32_t m_headSent2;
#endif
		uint32_t m_size;
		uint8_t m_state;
	} anos_smm_hdr_t; // hdr

	/**
	 * @brief 内存块尾部结构
	 * @param anos_smm_ftr_t
	 *        有效参数:
	 *        - \b m_tailSent1 尾部哨兵值1(仅在哨兵模式下存在)
	 *        - \b m_tailSent2 尾部哨兵值2(仅在哨兵模式下存在)
	 */
#if ANOS_SMM_ENABLE_SENTINEL
	typedef struct
	{
		uint32_t m_tailSent1;
		uint32_t m_tailSent2;
	} anos_smm_ftr_t; // footer
#endif

	/**
	 * @brief 错误回调函数类型
	 */
	typedef void (*anos_smm_err_fun_ptr)(void *f_ptr, anos_smm_err_t f_err, const char *f_msg);

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern uint32_t fg_usrAllocSize;
	extern uint32_t fg_totalAllocSize;
	extern uint32_t fg_allocBlockNum;

	extern void ANOS_SMM_Info(void);
	extern anos_smm_err_t anos_smm_validate(void *f_ptr);
	extern uint32_t anos_smm_get_size(void *f_ptr);
	extern void *_anos_malloc(uint32_t f_size);
	extern anos_err_t anos_smm_set_used(void *f_ptr);
	extern void *_anos_calloc(uint32_t f_num, uint32_t f_size);
	extern void _anos_free(void *f_ptr);

	/**
	 * @brief 不建议使用,使用此函数需要手动设置初始化位,否则会释放失败
	 */
	ANOS_INLINE void *anos_malloc(uint32_t f_size)
	{
#if (ANOS_SMM_ENABLE)
		return (_anos_malloc(f_size));
#else
	return (malloc(f_size));
#endif
	}

	/**
	 * @brief 建议使用此函数申请内存
	 */
	ANOS_INLINE void *anos_calloc(uint32_t f_num, uint32_t f_size)
	{
#if (ANOS_SMM_ENABLE)
		return (_anos_calloc(f_num, f_size));
#else
	return (calloc(f_num, f_size));
#endif
	}

	/**
	 * @brief ANOS内存释放函数
	 * @note 建议free完后将指针值置NULL
	 */
	ANOS_INLINE void anos_free(void *f_ptr)
	{
#if (ANOS_SMM_ENABLE)
		_anos_free(f_ptr);
#else
	free(f_ptr);
#endif
	}

	/**
	 * @brief 不建议使用,使用此函数需要手动设置初始化位,否则会释放失败
	 * @note 带中断屏蔽
	 */
	ANOS_INLINE void *anos_malloc_itmask(uint32_t f_size)
	{
		_critical_sec_start();
		return (anos_malloc(f_size));
		_critical_sec_end();
	}

	/**
	 * @brief 建议使用此函数申请内存
	 * @note 带中断屏蔽
	 */
	ANOS_INLINE void *anos_calloc_itmask(uint32_t f_num, uint32_t f_size)
	{
		_critical_sec_start();
		return (anos_calloc(f_num, f_size));
		_critical_sec_end();
	}

	/**
	 * @brief ANOS内存释放函数
	 * @note 带中断屏蔽,建议free完后将指针值置NULL
	 */
	ANOS_INLINE void anos_free_itmask(void *f_ptr)
	{
		_critical_sec_start();
		anos_free(f_ptr);
		_critical_sec_end();
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSSMM_H_PROTECT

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
