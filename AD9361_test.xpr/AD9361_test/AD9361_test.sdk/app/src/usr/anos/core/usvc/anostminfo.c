//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-24 20:35:24
 * File Name: anostminfo.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-24
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anostminfo.h"
#include "anosmp.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS 任务管理描述符信息池子
	 */
	anos_list_t fg_anosTminfoPoolList;
	anos_list_t *fg_anosTminfoPoolList_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化用户任务管理描述符信息存储.
	 * @return anos_err_t 返回操作结果,成功返回 ANOS_EOK,失败返回错误码.
	 * @note 该函数初始化任务信息池链表和内存块,并将所有任务信息节点加入池中.
	 */
	anos_err_t ANOS_Tminfo_Init(void)
	{
		ANOS_DASSERT(sizeof(anos_taskmd_t) < ANOS_TMINFO_PER_SIZE,
					 "ERR: taskmd Size is too Large !\n\r", ANOS_EASSERT); // 要求任务管理描述符不能超过其信息存放内存大小
		ANOS_DASSERT(sizeof(anos_tw_taskmd_t) < ANOS_TMINFO_PER_SIZE,
					 "ERR: tw_taskmd Size is too Large !\n\r", ANOS_EASSERT); // 要求时间轮任务管理描述符不能超过其信息存放内存大小

		//* 初始化池子链表
		fg_anosTminfoPoolList_ptr = &fg_anosTminfoPoolList;
		anos_list_init(fg_anosTminfoPoolList_ptr);

		//* 初始化Tm Info内存
		uint8_t *u8Tmp_ptr;
		anos_tminfo_t *tmpTminfo_ptr;

		u8Tmp_ptr = g_anosTminfo_mpd.m_baseAddr;
		memset(u8Tmp_ptr, 0, g_anosTminfo_mpd.m_totalSize);

		uint32_t ix;
		for (ix = 0; ix < g_anosTminfo_mpd.m_blockTotalNum; ix++)
		{
			tmpTminfo_ptr = u8Tmp_ptr;
			tmpTminfo_ptr->m_tminfoType = e_tminfoType_float;
			tmpTminfo_ptr->u.m_taskmd_ptr = ANOS_NULL;
			tmpTminfo_ptr->u.m_twTaskmd_ptr = ANOS_NULL;
			ANOS_LIST_INIT_NODE(&(tmpTminfo_ptr->m_tminfoNode));
			// 加入池子
			anos_list_add_tail(fg_anosTminfoPoolList_ptr, &(tmpTminfo_ptr->m_tminfoNode));
			u8Tmp_ptr += sizeof(anos_tminfo_t);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 从任务信息池中分配一个任务信息节点.
	 * @return anos_tminfo_t* 返回分配的任务信息节点指针,失败返回 ANOS_NULL.
	 */
	anos_tminfo_t *anos_tminfo_alloc(void)
	{
		anos_tminfo_t *r_tminfo_ptr;
		anos_list_t *tmpNode_ptr;
		tmpNode_ptr = anos_list_pop_head(fg_anosTminfoPoolList_ptr);
		if (tmpNode_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Tminfo Runs Out!\n\r");
			return ANOS_NULL;
		}
		r_tminfo_ptr = anos_list_entry(tmpNode_ptr, anos_tminfo_t, m_tminfoNode);
		r_tminfo_ptr->m_tminfoType = e_tminfoType_alloc;
		return r_tminfo_ptr;
	}

	/**
	 * @brief 释放一个任务信息节点回任务信息池.
	 * @param f_tminfo_ptr 要释放的任务信息节点指针.
	 * @return anos_err_t 返回操作结果,成功返回 ANOS_EOK,失败返回 ANOS_ERROR.
	 */
	anos_err_t anos_tminfo_free(anos_tminfo_t *f_tminfo_ptr)
	{
		if (f_tminfo_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_free Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (f_tminfo_ptr->m_tminfoType != e_tminfoType_taskmd &&
			f_tminfo_ptr->m_tminfoType != e_tminfoType_twTaskmd &&
			f_tminfo_ptr->m_tminfoType != e_tminfoType_alloc)
		{
			LOCAL_PRINTF("ERR: anos_tminfo_free Invalid Type!\n\r");
			return ANOS_ERROR;
		}

		if (f_tminfo_ptr->m_tminfoType == e_tminfoType_alloc)
		{
			LOCAL_PRINTF("CWR: anos_tminfo_free Unused Type!\n\r");
			return ANOS_ERROR;
		}

		f_tminfo_ptr->m_tminfoType = e_tminfoType_float;
		f_tminfo_ptr->u.m_taskmd_ptr = ANOS_NULL;
		f_tminfo_ptr->u.m_twTaskmd_ptr = ANOS_NULL;
		anos_list_add_tail(fg_anosTminfoPoolList_ptr, &(f_tminfo_ptr->m_tminfoNode));
		return ANOS_EOK;
	}

	/**
	 * @brief 在临界区内从任务信息池中分配一个任务信息节点.
	 * @return anos_tminfo_t* 返回分配的任务信息节点指针,失败返回 ANOS_NULL.
	 * @note 使用临界区保护,确保线程安全.
	 */
	anos_tminfo_t *anos_tminfo_alloc_itmask(void)
	{
		anos_tminfo_t *r_tminfo_ptr = ANOS_NULL;
		_critical_sec_start();
		r_tminfo_ptr = anos_tminfo_alloc();
		_critical_sec_end();
		return r_tminfo_ptr;
	}

	/**
	 * @brief 在临界区内释放一个任务信息节点回任务信息池.
	 * @param f_tminfo_ptr 要释放的任务信息节点指针.
	 * @return anos_err_t 返回操作结果,成功返回 ANOS_EOK,失败返回 ANOS_ERROR.
	 * @note 使用临界区保护,确保线程安全.
	 */
	anos_err_t anos_tminfo_free_itmask(anos_tminfo_t *f_tminfo_ptr)
	{
		anos_err_t r = ANOS_EOK;
		_critical_sec_start();
		r = anos_tminfo_free(f_tminfo_ptr);
		_critical_sec_end();
		return r;
	}

	/**
	 * @brief 将任务描述符信息复制到任务管理信息结构体中.
	 * @param fr_tminfo_ptr 目标任务管理信息结构体指针,用于存储复制后的信息.
	 * @param f_md_ptr 源任务描述符指针,指向待复制的任务描述符数据.
	 * @param f_type 任务信息类型,用于指定复制的任务描述符类型.
	 *        有效参数:
	 *         - \b e_tminfoType_float: 表示浮空类型(不复制任何数据并报错).
	 *         - \b e_tminfoType_alloc: 表示分配类型(不复制任何数据并报错).
	 *         - \b e_tminfoType_taskmd: 表示普通任务管理描述符,将 f_md_ptr 视为 anos_taskmd_t 类型.
	 *         - \b e_tminfoType_twTaskmd: 表示时间轮任务管理描述符,将 f_md_ptr 视为 anos_tw_taskmd_t 类型.
	 * @return anos_err_t 返回操作结果,成功返回 ANOS_EOK,失败返回错误码.
	 * @note 调用者需确保指针有效性及类型匹配,否则可能导致未定义行为.
	 */
	anos_err_t anos_tminfo_copy(anos_tminfo_t *fr_tminfo_ptr,
								void *f_md_ptr,
								anos_tminfo_type_t f_type)
	{
		if ((f_md_ptr == ANOS_NULL) || (fr_tminfo_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: tminfo_copy Invalid!\n\r");
			return ANOS_ERROR;
		}
		if (fr_tminfo_ptr->m_tminfoType != e_tminfoType_alloc)
		{
			LOCAL_PRINTF("ERR: tminfo_copy Invalid Type!\n\r");
			return ANOS_ERROR;
		}

		if (f_type == e_tminfoType_taskmd)
		{
			fr_tminfo_ptr->u.m_taskmd_ptr = f_md_ptr;
			fr_tminfo_ptr->m_tminfoType = e_tminfoType_taskmd;
		}
		else if (f_type == e_tminfoType_twTaskmd)
		{
			fr_tminfo_ptr->u.m_twTaskmd_ptr = f_md_ptr;
			fr_tminfo_ptr->m_tminfoType = e_tminfoType_twTaskmd;
		}
		else
		{
			LOCAL_PRINTF("ERR: tminfo_copy Invalid Copy Type!\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++