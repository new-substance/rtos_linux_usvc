//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-24 20:28:11
 * File Name: anostminfo.h
 * Module Name: ANOS TASK Manage Info
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-24
 * ------------------
 * Description:
 * ANOS TASK Info
 * 本缓冲区主要给uSvc管理相关任务使用,上层用户一般使用不到
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTMINFO_H_PROTECT
#define __ANOSTMINFO_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anostask.h"
#include "anostw.h"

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

	/**
	 * @brief 定义任务管理信息的类型枚举.
	 * @param anos_tminfo_type_t
	 *        有效值:
	 *        - \b e_tminfoType_float: 表示浮空类型(默认值).
	 *        - \b e_tminfoType_alloc: 表示分配类型.
	 *        - \b e_tminfoType_taskmd: 表示普通任务管理描述符类型.
	 *        - \b e_tminfoType_twTaskmd: 表示时间轮任务管理描述符类型.
	 */
	typedef enum
	{
		e_tminfoType_float = 0, // 浮空类型
		e_tminfoType_alloc,		// 分配类型
		e_tminfoType_taskmd,	// 普通任务管理描述符类型
		e_tminfoType_twTaskmd	// 时间轮任务管理描述符类型
	} anos_tminfo_type_t;

	/**
	 * @brief 任务管理信息结构体,用于存储任务描述符相关信息.
	 * @param anos_tminfo_t
	 *        有效成员:
	 *        - \b m_tminfoNode: 任务信息链表节点,用于链接到任务池链表中.
	 *        - \b m_tminfoType: 任务信息类型,用于标识任务描述符的类型.
	 *              有效值:
	 *              - \b e_tminfoType_float (0): 表示浮空类型.
	 *              - \b e_tminfoType_alloc (1): 表示分配类型.
	 *              - \b e_tminfoType_taskmd (2): 表示普通任务管理描述符.
	 *              - \b e_tminfoType_twTaskmd (3): 表示时间轮任务管理描述符.
	 *        - \b u: 联合体,包含任务描述符指针或时间轮任务描述符指针.
	 *              有效成员:
	 *              - \b m_taskmd_ptr: 指向普通任务管理描述符的指针,当 m_tminfoType 为 e_tminfoType_taskmd 时有效.
	 *              - \b m_twTaskmd_ptr: 指向时间轮任务管理描述符的指针,当 m_tminfoType 为 e_tminfoType_twTaskmd 时有效.
	 * @note 此结构体方便用户操作任务管理描述符,仅当 m_tminfoType 为
	 * 		e_tminfoType_taskmd 或 e_tminfoType_twTaskmd 时支持 taskmd
	 * 		 (普通任务) 和 tw_taskmd (时间轮任务) 两种类型.
	 */
	typedef struct
	{
		anos_list_t m_tminfoNode;		 // 任务信息链表节点
		anos_tminfo_type_t m_tminfoType; // 任务信息类型
		union
		{
			anos_taskmd_t *m_taskmd_ptr;	  // 普通任务描述符指针
			anos_tw_taskmd_t *m_twTaskmd_ptr; // 时间轮任务描述符指针
		} u;

	} anos_tminfo_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

/**/ #define anos_tminfo_list_entry(f_l_head_ptr) anos_list_entry((f_l_head_ptr), anos_tminfo_t, m_tminfoNode)
/**/ #define anos_tminfo_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_tminfo_t, m_tminfoNode, (c_iterator_ptr), (tmpC_ptr))
/**/ #define anos_tminfo_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
/**/ #define anos_tminfo_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))

	extern anos_err_t ANOS_Tminfo_Init(void);
	extern anos_tminfo_t *anos_tminfo_alloc(void);
	extern anos_err_t anos_tminfo_free(anos_tminfo_t *f_tminfo_ptr);
	extern anos_tminfo_t *anos_tminfo_alloc_itmask(void);
	extern anos_err_t anos_tminfo_free_itmask(anos_tminfo_t *f_tminfo_ptr);
	extern anos_err_t anos_tminfo_copy(anos_tminfo_t *fr_tminfo_ptr,
									   void *f_md_ptr,
									   anos_tminfo_type_t f_type);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTMINFO_H_PROTECT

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