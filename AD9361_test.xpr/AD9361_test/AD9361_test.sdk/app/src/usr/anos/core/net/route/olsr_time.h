#ifndef __OLSR_TIME_H
#define __OLSR_TIME_H

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anostw.h"
#include "defs.h"
#include "anossmm.h"
#include "anostime_ex.h"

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
					Define/Enum/Union/Struct
	\*-------------------------------------------------------*/
	// 调试用
	//  #define OLSR_DEBUG

#define anos_olsr_run_timer_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_olsr_run_timer_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_olsr_run_timer_list_del_all(f_l_head_ptr) anos_list_clear((f_l_head_ptr))
#define anos_olsr_run_timer_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), software_olsr_timer_t, m_ortNode, (c_iterator_ptr), (tmpC_ptr))
#define OLSR_TIMER_DISPATCH_PERIOD_TICK (anos_time_twtim_set_abs_ms(100))

	typedef enum
	{
		e_olsr_timer_float = 1,
		e_olsr_timer_running,
		e_olsr_timer_stop,
		e_olsr_timer_deleted
	} olsr_timer_status;

	typedef enum
	{
		e_olsr_timer_mgmt_default = 1,
		e_olsr_timer_mgmt_pending_reset
	} olsr_timer_mgmt_flag;

	typedef struct olsr_timer_reset_val
	{
		uint64_t m_reset_loadVal;
		anos_bool_t m_reset_is_period;
	} olsr_timer_reset_val_t;

	typedef union olsr_timer_backptr
	{
		struct hna_net *hna_net_ptr;
		struct interface_olsr *if_olsr_ptr;
		struct link_entry *link_entry_ptr;
		struct mid_entry *mid_entry_ptr;
		struct mpr_selector *mpr_selector;
		struct neighbor_2_list_entry *neighbor_2_list_entry_ptr;
		struct tc_entry *tc_entry_ptr;
		void *no_struct_ptr;
	} olsr_timer_backptr_t;

	typedef enum
	{
		e_olsr_hna_net = 1,
		e_olsr_interface_olsr,
		e_olsr_link_entry,
		e_olsr_mid_entry,
		e_olsr_mpr_selector,
		e_olsr_neighbor_2_list_entry,
		e_olsr_tc_entry,
		e_olsr_other = 13
	} olsr_backptr_type;

	typedef struct olsr_timer_backptr_info
	{
		olsr_timer_backptr_t mu_back_ptr;
		olsr_backptr_type m_backptr_type;
	} olsr_timer_backptr_info_t;

	typedef struct software_olsr_timer software_olsr_timer_t;
	// olsr定时器任务服务函数指针
	typedef void (*olsr_timer_func_ptr)(software_olsr_timer_t *f_thisOlsrTimerd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief olsr 定时器管理描述符
	 * @param m_ortNode 定时器节点
	 * @param m_is_period 是否是周期
	 * @param m_status 定时器状态
	 *        有效参数:
	 *        - \b e_olsr_timer_float– 注册后状态
	 *        - \b e_olsr_timer_running – 运行状态(在olsr定时器链表中正常执行)
	 *        - \b e_olsr_timer_stop – 暂停状态(在olsr定时器中暂停,不执行)
	 *        - \b e_olsr_timer_deleted – 删除状态(因为当前olsr定时器是依附在外层的数据结构中,故从链表中删除后并不会单独清理,只会将该状态位设置为此删除状态)
	 * @param m_flag 管理标志
	 * 		  有效参数:
	 *        - \b e_olsr_timer_mgmt_default 默认标志
	 *        - \b e_olsr_timer_mgmt_pending_reset – 重置标志
	 * @param m_oloadVal 定时器装载值
	 * @param m_ocurCntVal 当前定时器到期剩余装载值
	 * @param m_resetVal 存储定时器reset信息
	 * @param m_ocallbackFun_ptr 定时器回调函数
	 * @param m_ocallbackPara_ptr 定时器回调函数参数
	 * @param m_backptr_info 回指信息
	 */
	struct software_olsr_timer
	{
		// olsr定时器链表节点,用于存储在全局的链表中,并且该描述符所依附在的外层描述符中存有相应的指针,
		// 如果某些olsr描述符要删除自己管理的定时器,可以通过自己的相应的指针,从olsr定时器全局链表中删除
		anos_list_t m_ortNode;
		anos_bool_t m_is_period;
		olsr_timer_status m_status;
		olsr_timer_mgmt_flag m_flag;
		uint64_t m_oloadVal;		   // 定时器重装载值(自动重载时的周期值)
		volatile int64_t m_ocurCntVal; // 当前剩余计数值(递减计数)
		olsr_timer_reset_val_t m_resetVal;
		olsr_timer_func_ptr m_ocallbackFun_ptr; // 定时器超时回调函数指针
		void *m_ocallbackPara_ptr;				// 回调函数用户上下文参数
		olsr_timer_backptr_info_t m_backptr_info;
	};

	/*-------------------------------------------------------*\
			Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t ANOS_Olsr_Timer_Init(void);
	extern anos_err_t ANOS_Olsr_Timer_Reg(software_olsr_timer_t *f_pending_reg_olsr_timer_ptr,
										  olsr_timer_func_ptr f_taskServiceFun_ptr,
										  void *f_task_fun_param_ptr,
										  anos_tick_t f_tick,
										  anos_bool_t f_is_period,
										  void *f_backptr,
										  olsr_backptr_type f_backptr_type);
	extern anos_err_t ANOS_Olsr_Timer_Add(software_olsr_timer_t *const f_olsr_timer_ptr);
	extern anos_err_t ANOS_Olsr_Timer_Del(software_olsr_timer_t *const f_olsr_timer_ptr);
	extern anos_err_t ANOS_Olsr_Timer_Stop(software_olsr_timer_t *const f_olsr_timer_ptr);
	extern anos_err_t ANOS_Olsr_Timer_Resume(software_olsr_timer_t *const f_olsr_timer_ptr);
	extern anos_err_t ANOS_Olsr_Timer_Reset(software_olsr_timer_t *const f_olsr_timer_ptr,
											anos_tick_t f_tick,
											anos_bool_t f_is_period);
	extern void ANOS_Olsr_Timer_Node_Dump(software_olsr_timer_t *f_itOlsrTimerd_ptr);
	extern void ANOS_Olsr_Timer_List_Print(void);

	extern anos_err_t ANOS_Olsr_Timer_Dispatch(void);
	extern uint32_t anos_olsr_getTimestamp(uint32_t s);
	extern int32_t anos_olsr_getTimeDue(uint32_t s);
	extern anos_bool_t anos_olsr_isTimedOut(uint32_t s);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // #endif __OLSR_TIME_H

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
