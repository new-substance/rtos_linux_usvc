
//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-28 17:02:02
 * File Name: anossem.h
 * Module Name: ANOS Semaphore
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-28
 * ------------------
 * Description:
 * ANOS 信号量API
 * //! 此信号量是为单核应用设计
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
#ifndef __ANOSSEM_H_PROTECT
#define __ANOSSEM_H_PROTECT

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/
	/* 错误码定义 */
	typedef enum
	{
		ANOS_SEMEOK = 0,	// 操作成功
		ANOS_SEMERROR = -1, // 操作失败
		ANOS_SEMTOUT = -2	// 等待超时
	} anos_sem_err_t;

	/* 信号量结构体 */
	typedef struct
	{
		volatile int32_t m_count; // 信号量计数
	} anos_sem_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_sem_err_t anos_sem_init(anos_sem_t *f_sem_ptr, int32_t f_initCnt);
	extern anos_sem_err_t anos_sem_get(anos_sem_t *f_sem_ptr, int32_t f_timeout);
	extern anos_sem_err_t anos_sem_set(anos_sem_t *f_sem_ptr);
	extern anos_sem_err_t anos_sem_clear(anos_sem_t *f_sem_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSSEM_H_PROTECT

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
