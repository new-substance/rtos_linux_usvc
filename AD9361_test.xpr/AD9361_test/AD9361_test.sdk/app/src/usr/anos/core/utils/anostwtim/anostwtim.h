//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-13 13:35:43
 * File Name: anostwtim.h
 * Module Name: ANOS 时间轮软件计时器
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-13
 * ------------------
 * Description:
 * 基于时间轮驱动的软件计时器API,支持软件中断
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTWTIM_H_PROTECT
#define __ANOSTWTIM_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anostime.h"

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

#define anos_twtim_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_twtim_t, m_twTimNode)
#define anos_twtim_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_twtim_t, m_twTimNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_twtim_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry((l_head_ptr), anos_twtim_t, m_twTimNode, (c_iterator_ptr))
#define anos_twtim_list_add_head(f_l_head_ptr, f_newNode_ptr) anos_list_add_head((f_l_head_ptr), (f_newNode_ptr))
#define anos_twtim_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_twtim_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_twtim_list_pop_tail(f_l_head_ptr) anos_list_pop_tail((f_l_head_ptr))
#define anos_twtim_list_del_all(f_l_head_ptr) anos_list_clear((f_l_head_ptr))
#define anos_twtim_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_twtim_list_is_empty(f_l_head_ptr) anos_list_is_empty((f_l_head_ptr))
#define anos_twtim_list_count(f_l_head_ptr) anos_list_count((f_l_head_ptr))
#define anos_twtim_list_find_node(f_l_head_ptr, f_node_ptr) anos_list_find_node((f_l_head_ptr), (f_node_ptr))

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 定时器计数模式枚举
	 * @param
	 *        有效参数:
	 *        - \b e_twtimCountMode_up   递增计数(从0到重装载值)
	 *        - \b e_twtimCountMode_down 递减计数(从重装载值到0)
	 * @note 模式切换需在定时器停止状态下进行
	 */
	typedef enum
	{
		e_twtimCountMode_up = 0,  // 上计数模式
		e_twtimCountMode_down = 1 // 下计数模式
	} anos_twtim_count_mode_t;

	/**
	 * @brief 软件计时器结构
	 * @param
	 *        有效参数:
	 *        - \b m_twTimNode 定时器链表节点,用于挂接到时间轮
	 *        - \b m_thisTim_ptr 自指向指针,用于验证定时器对象有效性
	 *        - \b m_loadVal 定时器重装载值(自动重载时的周期值)
	 *        - \b m_curCntVal 当前剩余计数值(递减计数)
	 *        - \b m_callbackFun_ptr 定时器超时回调函数指针
	 *        - \b m_callbackPara_ptr 回调函数用户上下文参数
	 *        - \b m_flags_5b 标志位域(按位存储状态信息)
	 *        -	- \b ms_itEnable_1b 中断使能标志(1:使能超时中断)
	 *        -	- \b ms_countMode_1b 计数模式 anos_twtim_count_mode_t
	 *        -	- \b ms_itPending_1b 中断挂起标志(1:等待处理超时中断)
	 *        -	- \b ms_autoReload_1b 自动重装载模式(1:周期模式,0:单次模式)
	 *        -	- \b ms_isRunning_1b 运行状态标志(1:正在运行,0:已停止)
	 * @return None
	 * @note 未测试
	 */
	typedef struct anos_twtim anos_twtim_t;

	/**
	 * @brief 软件计时器类型枚举
	 * @details 定义软件计时器(anos_twtim_t)的用途或绑定对象类型,用于标识计时器在 ANOS 系统或 OLSR 协议中的角色.
	 *          包括系统管理类型 ANOS 系统计时器 OLSR 协议定时任务类型和用户自定义扩展类型.
	 *
	 * @note - 管理类型(e_twtim_ctype_pool, e_twtim_ctype_unreged)由系统内部使用,用户不可直接指定.
	 *       - e_twtim_ctype_float 为系统专用浮动计时器.
	 *       - OLSR 类型(e_twtim_ctype_olsr*)用于优化链路状态路由协议(RFC 3626)的定时任务,如邻居管理 拓扑控制.
	 *       - e_twtim_other 允许用户自定义计时器类型,适合扩展场景.
	 *       - 类型与 anos_twtim_reg 的 f_usrCType 和 m_usrC_ptr 配合,绑定计时器到特定对象(如 OLSR 条目).
	 *       - 枚举值范围为 0 到 255(uint8_t),确保无溢出.
	 *
	 * @see anos_twtim_reg, anos_twtim_alloc, anos_twtim_t
	 */
	typedef enum
	{
		/* 系统管理类型(内部使用) */
		e_twtim_ctype_pool = 0, /**< 计时器在内存池中,未分配(由 anos_twtim_alloc 使用) */
		e_twtim_ctype_unreged,	/**< 计时器已分配但未注册(分配后 注册前状态) */

		/* ANOS 系统计时器类型 */
		e_twtim_ctype_float, /**< 系统浮动计时器,内部单独使用,禁止用户注册 */

		/* OLSR 协议计时器类型(优化链路状态路由协议) */
		e_twtim_ctype_olsrHNA,				  /**< OLSR 主机和网络关联(HNA)计时器,用于网络关联更新 */
		e_twtim_ctype_olsrInterface,		  /**< OLSR 接口计时器,管理接口状态或定时任务 */
		e_twtim_ctype_olsrLinkEntry,		  /**< OLSR 链路条目计时器,处理邻居链路超时 */
		e_twtim_ctype_olsrMidEntry,			  /**< OLSR 中间条目计时器,管理中间节点信息 */
		e_twtim_ctype_olsrMPRSelector,		  /**< OLSR 多点中继(MPR)选择器计时器,控制 MPR 选择 */
		e_twtim_ctype_olsrNeighbor2ListEntry, /**< OLSR 二跳邻居条目计时器,管理二跳邻居超时 */
		e_twtim_ctype_olsrTCEntry,			  /**< OLSR 拓扑控制(TC)条目计时器,处理拓扑更新 */

		/* 用户扩展类型 */
		e_twtim_other = 255 /**< 用户自定义计时器类型,适用于扩展场景 */
	} anos_twtim_ctype;

	/**
	 * @brief 软件计时器回调函数指针类型
	 * @details 定义计时器超时时的回调函数原型,接收计时器对象和用户上下文参数.
	 *
	 * @param f_thisTimer_ptr 指向触发超时的计时器对象
	 * @param f_usrPara_ptr 用户上下文参数,由 m_callbackPara_ptr 提供
	 */
	typedef void (*anos_twtim_callback_fun_ptr_t)(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);

	/**
	 * @brief ANOS 软件计时器结构(续)
	 * @details 定义 ANOS 系统中软件计时器的核心数据结构,用于时间轮机制的定时管理.
	 *          支持递增/递减计数 单次/周期模式 用户回调和容器绑定.
	 *
	 * @note - 计时器由时间轮任务管理器(It),由主线程任务执行(Main)
	 *       - m_curCntVal 使用 volatile 修饰,适合多线程或中断环境.
	 *       - 回调函数执行时,需确保线程安全(可能需要临界区保护).
	 *       - m_isDeleting_1b 用于标记正在删除,避免并发操作.
	 *       - m_itEnable_1b 和 m_itPending_1b 的"中断"指超时事件触发,非硬件中断.
	 */
	struct anos_twtim
	{
		anos_list_t m_twTimNode;		  // 定时器链表节点,用于挂接到时间轮
		anos_twtim_t *m_thisTim_ptr;	  // 自指向指针,用于验证定时器对象有效性
		anos_tick_t m_loadVal;			  // 定时器重装载值(自动重载时的周期值)
		volatile anos_tick_t m_curCntVal; // 当前剩余计数值(递减计数)

		anos_twtim_ctype m_usrCtype;					 // 用户容器类型
		void *m_usrC_ptr;								 // 用户容器指针,可以为 NULL
		anos_twtim_callback_fun_ptr_t m_callbackFun_ptr; // 定时器超时回调函数指针
		void *m_callbackPara_ptr;						 // 回调函数用户上下文参数

		struct
		{
			uint8_t m_itEnable_1b : 1;	 // 中断使能标志(1:使能超时中断)
			uint8_t m_isDeleting_1b : 1; // 正在删除中标志(1:正在删除)
			uint8_t m_countMode_1b : 1;	 // 计数模式 anos_twtim_count_mode_t
			uint8_t m_itPending_1b : 1;	 // 中断挂起标志(1:等待处理超时中断)
			uint8_t m_autoReload_1b : 1; // 自动重装载模式(1:周期模式,0:单次模式)
			uint8_t m_isRunning_1b : 1;	 // 运行状态标志(1:正在运行,0:已停止)
		} ms_flags;						 // 标志位域(按位存储状态信息)
	};

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t ANOS_Twtim_Init(anos_tick_t f_twTimDriverTicks);
	extern anos_err_t anos_twtim_set_callback_per_sch(uint32_t f_callbackPerSch);

	anos_twtim_t *anos_twtim_alloc(void);
	anos_err_t anos_twtim_free(anos_twtim_t *f_twtim_ptr);

	extern anos_err_t anos_twtim_reg(anos_twtim_t *f_twtim_ptr,
									 anos_tick_t f_loadVal,
									 anos_twtim_count_mode_t f_cntMode,
									 anos_twtim_ctype f_usrCType,
									 void *f_usrC_ptr,
									 anos_twtim_callback_fun_ptr_t f_callbackFun_ptr,
									 void *f_callbackPara_ptr);
	extern anos_err_t anos_twtim_add(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_del(anos_twtim_t *f_twtim_ptr);

	extern anos_err_t anos_twtim_autoreload_enable(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_autoreload_disable(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_it_enable(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_it_disable(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_it_clear(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_it_set(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_start(anos_twtim_t *f_twtim_ptr);
	extern anos_err_t anos_twtim_stop(anos_twtim_t *f_twtim_ptr);

	extern anos_err_t anos_twtim_set_mode(anos_twtim_t *f_twtim_ptr, anos_twtim_count_mode_t f_cntMode);
	extern anos_err_t anos_twtim_set_load(anos_twtim_t *f_twtim_ptr, anos_tick_t f_loadVal);
	extern anos_err_t anos_twtim_set_cur(anos_twtim_t *f_twtim_ptr, anos_tick_t f_curVal);

	extern anos_tick_t anos_twtim_get_cur(const anos_twtim_t *f_twtim_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTWTIM_H_PROTECT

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
