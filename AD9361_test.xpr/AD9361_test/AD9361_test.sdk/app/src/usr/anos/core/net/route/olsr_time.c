/*---------------------------*\
		Include
\*---------------------------*/
#include "olsr_time.h"
#include "anostwtim.h"
#include "anostime.h"
#include "olsr_cookie.h"
#include "hna_set.h"
#include "interfaces.h"
#include "link_set.h"
#include "mid_set.h"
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

	uint32_t g_olsrNowTime;

	/*-------------------------------------------------------*\
	Static PV
	\*-------------------------------------------------------*/

	// 	static anos_list_t fg_olsr_run_timer_head_node;
	// 	// 这里的头指针是用来在软件定时器里的在主线程执行任务的调度链表指针
	// 	static anos_list_t *fg_olsr_run_timer_head_node_ptr = ANOS_NULL;
	// 	static anos_twtim_t *fg_twtim_olsr_timer_ptr = ANOS_NULL;

	// 	/*-------------------------------------------------------*\
// 					Static fun declaration
	// 	\*-------------------------------------------------------*/

	// 	static anos_err_t anos_olsr_timer_list_init(void);
	// 	static anos_err_t anos_olsr_timer_free_backptr_src(anos_twtim_t *const f_pending_reg_olsr_timer_ptr);

	// 	/*-------------------------------------------------------*\
// 					Static function body
	// 	\*-------------------------------------------------------*/

	// 	// 初始化管理运行的全局olsr定时器链表
	// 	static anos_err_t anos_olsr_timer_list_init(void)
	// 	{
	// 		anos_err_t r;

	// 		fg_olsr_run_timer_head_node_ptr = &fg_olsr_run_timer_head_node;
	// 		anos_list_init(fg_olsr_run_timer_head_node_ptr);

	// 		if (ANOS_NULL == fg_olsr_run_timer_head_node_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR: olsr_timer_list init failed.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		return ANOS_EOK;
	// 	}

	// 	static anos_err_t anos_olsr_timer_free_backptr_src(software_olsr_timer_t *const f_pending_reg_olsr_timer_ptr)
	// 	{
	// 		if (ANOS_NULL == f_pending_reg_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR: anos_olsr_timer_free_backptr_src:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		olsr_backptr_type backPtrType = f_pending_reg_olsr_timer_ptr->m_backptr_info.m_backptr_type;
	// 		switch (backPtrType)
	// 		{
	// 		case e_olsr_interface_olsr:
	// 		{
	// 			struct interface_olsr *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.if_olsr_ptr;
	// 			if (tmpBackPtr->timer_count >= 4)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr interface_olsr type is wrong.\n\r");

	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count -= 1;
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_link_entry:
	// 		{
	// 			struct link_entry *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.link_entry_ptr;
	// 			if (tmpBackPtr->timer_count >= 4)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr link_entry  is wrong.\n\r");

	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count -= 1;
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_tc_entry:
	// 		{
	// 			struct tc_entry *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.tc_entry_ptr;
	// 			if (tmpBackPtr->timer_count >= 2)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr tc_entry  is wrong.\n\r");

	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count -= 1;
	// 			}
	// 			break;
	// 		}
	// 		default:
	// 		{
	// 			// None
	// 			break;
	// 		}
	// 		}

	// 		switch (f_pending_reg_olsr_timer_ptr->m_backptr_info.m_backptr_type)
	// 		{
	// 		case e_olsr_hna_net:
	// 		{
	// 			if (ANOS_NULL != f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.hna_net_ptr)
	// 			{
	// 				olsr_cookie_free(hna_net_mem_cookie, f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.hna_net_ptr);
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_interface_olsr:
	// 		{
	// 			struct interface_olsr *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.if_olsr_ptr;

	// 			if (0 == tmpBackPtr->timer_count)
	// 			{
	// 				if (ANOS_NULL != tmpBackPtr)
	// 				{
	// 					free(tmpBackPtr->int_name);
	// 					free(tmpBackPtr);
	// 				}
	// 			}

	// 			break;
	// 		}
	// 		case e_olsr_link_entry:
	// 		{
	// 			struct link_entry *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.link_entry_ptr;

	// 			if (0 == tmpBackPtr->timer_count)
	// 			{
	// 				if (ANOS_NULL != tmpBackPtr)
	// 				{
	// 					tmpBackPtr->link_timer.m_backptr_info.mu_back_ptr.link_entry_ptr = ANOS_NULL;
	// 					tmpBackPtr->link_sym_timer.m_backptr_info.mu_back_ptr.link_entry_ptr = ANOS_NULL;
	// 					tmpBackPtr->link_hello_timer.m_backptr_info.mu_back_ptr.link_entry_ptr = ANOS_NULL;
	// 					tmpBackPtr->link_loss_timer.m_backptr_info.mu_back_ptr.link_entry_ptr = ANOS_NULL;

	// 					free(tmpBackPtr->if_name);
	// 					free(tmpBackPtr);
	// 				}
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_mid_entry:
	// 		{
	// 			if (ANOS_NULL != f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mid_entry_ptr)
	// 			{
	// 				free(f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mid_entry_ptr);
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_mpr_selector:
	// 		{
	// 			if (ANOS_NULL != f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mpr_selector)
	// 			{
	// 				free(f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mpr_selector);
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_neighbor_2_list_entry:
	// 		{
	// 			if (ANOS_NULL != f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.neighbor_2_list_entry_ptr)
	// 			{
	// 				free(f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.neighbor_2_list_entry_ptr);
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_tc_entry:
	// 		{
	// 			struct tc_entry *tmpBackPtr = f_pending_reg_olsr_timer_ptr->m_backptr_info.mu_back_ptr.tc_entry_ptr;

	// 			if (0 == tmpBackPtr->timer_count)
	// 			{
	// 				if (ANOS_NULL != tmpBackPtr)
	// 				{
	// 					tmpBackPtr->edge_gc_timer.m_backptr_info.mu_back_ptr.tc_entry_ptr = ANOS_NULL;
	// 					tmpBackPtr->validity_timer.m_backptr_info.mu_back_ptr.tc_entry_ptr = ANOS_NULL;
	// 					olsr_cookie_free(tc_mem_cookie, tmpBackPtr);
	// 				}
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_other:
	// 		{
	// 			// None
	// 			break;
	// 		}
	// 		default:
	// 		{
	// 			LOCAL_PRINTF("ERR: anos_olsr_timer_free_backptr_src:The backpointer type is incorrect.\n\r");
	// 			return ANOS_ERROR;
	// 			break;
	// 		}
	// 		}

	// 		return ANOS_EOK;
	// 	}
	// 	/*-------------------------------------------------------*\
// 					Extern function body
	// 	\*-------------------------------------------------------*/

	// 	//
	// 	anos_err_t ANOS_Olsr_Timer_Reg(software_olsr_timer_t *f_pending_reg_olsr_timer_ptr,
	// 								   olsr_timer_func_ptr f_taskServiceFun_ptr,
	// 								   void *f_task_fun_param_ptr,
	// 								   anos_tick_t f_tick,
	// 								   anos_bool_t f_is_period,
	// 								   void *f_backptr,
	// 								   olsr_backptr_type f_backptr_type)
	// 	{
	// 		software_olsr_timer_t *tmp_olsr_timer_ptr;

	// 		if (ANOS_NULL == f_pending_reg_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Reg:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}
	// 		_critical_sec_start();
	// 		tmp_olsr_timer_ptr = f_pending_reg_olsr_timer_ptr;

	// 		if (ANOS_NULL == f_taskServiceFun_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Reg:task ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		tmp_olsr_timer_ptr->m_ocallbackFun_ptr = f_taskServiceFun_ptr;
	// 		tmp_olsr_timer_ptr->m_ocallbackPara_ptr = f_task_fun_param_ptr;
	// 		tmp_olsr_timer_ptr->m_oloadVal = f_tick;
	// 		tmp_olsr_timer_ptr->m_ocurCntVal = f_tick;
	// 		tmp_olsr_timer_ptr->m_is_period = f_is_period;
	// 		tmp_olsr_timer_ptr->m_status = e_olsr_timer_float;
	// 		tmp_olsr_timer_ptr->m_flag = e_olsr_timer_mgmt_default;
	// 		tmp_olsr_timer_ptr->m_resetVal.m_reset_is_period = 0;
	// 		tmp_olsr_timer_ptr->m_resetVal.m_reset_loadVal = 0;
	// 		switch (f_backptr_type)
	// 		{
	// 		case e_olsr_hna_net:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.hna_net_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_interface_olsr:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.if_olsr_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_link_entry:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.link_entry_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_mid_entry:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mid_entry_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_mpr_selector:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.mpr_selector = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_neighbor_2_list_entry:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.neighbor_2_list_entry_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_tc_entry:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.tc_entry_ptr = f_backptr;
	// 			break;
	// 		}
	// 		case e_olsr_other:
	// 		{
	// 			tmp_olsr_timer_ptr->m_backptr_info.mu_back_ptr.no_struct_ptr = f_backptr;
	// 			break;
	// 		}
	// 		default:
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Reg:The registered backpointer type is incorrect.\n\r");
	// 			return ANOS_ERROR;
	// 			break;
	// 		}
	// 		}

	// 		tmp_olsr_timer_ptr->m_backptr_info.m_backptr_type = f_backptr_type;
	// 		anos_list_init(&(tmp_olsr_timer_ptr->m_ortNode));
	// 		_critical_sec_end();
	// 		return ANOS_EOK;
	// 	}

	// 	anos_err_t ANOS_Olsr_Timer_Add(software_olsr_timer_t *const f_olsr_timer_ptr)
	// 	{

	// 		if (ANOS_NULL == f_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Add:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}
	// 		_critical_sec_start();
	// 		if (e_olsr_timer_float != f_olsr_timer_ptr->m_status)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Add:olsr timer is unregistered.\n\r");
	// 			_critical_sec_end();
	// 			return ANOS_ERROR;
	// 		}

	// 		f_olsr_timer_ptr->m_status = e_olsr_timer_running;
	// 		anos_olsr_run_timer_list_add_tail(fg_olsr_run_timer_head_node_ptr, &(f_olsr_timer_ptr->m_ortNode));
	// #ifdef OLSR_DEBUG
	// 		LOCAL_PRINTF("\n\r");
	// 		LOCAL_PRINTF("has add a node\n\r");
	// 		ANOS_Olsr_Timer_Node_Dump(f_olsr_timer_ptr);
	// 		LOCAL_PRINTF("\n\r");
	// #endif

	// 		olsr_backptr_type backPtrType = f_olsr_timer_ptr->m_backptr_info.m_backptr_type;
	// 		switch (backPtrType)
	// 		{
	// 		case e_olsr_interface_olsr:
	// 		{
	// 			struct interface_olsr *tmpBackPtr = f_olsr_timer_ptr->m_backptr_info.mu_back_ptr.if_olsr_ptr;
	// 			if (tmpBackPtr->timer_count >= 4)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr interface_olsr type is wrong.\n\r");
	// 				_critical_sec_end();
	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count += 1;
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_link_entry:
	// 		{
	// 			struct link_entry *tmpBackPtr = f_olsr_timer_ptr->m_backptr_info.mu_back_ptr.link_entry_ptr;
	// 			if (tmpBackPtr->timer_count >= 4)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr link_entry  is wrong.\n\r");
	// 				_critical_sec_end();
	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count += 1;
	// 			}
	// 			break;
	// 		}
	// 		case e_olsr_tc_entry:
	// 		{
	// 			struct tc_entry *tmpBackPtr = f_olsr_timer_ptr->m_backptr_info.mu_back_ptr.tc_entry_ptr;
	// 			if (tmpBackPtr->timer_count >= 2)
	// 			{
	// 				LOCAL_PRINTF("ERR:the olsr timer's backptr tc_entry  is wrong.\n\r");
	// 				_critical_sec_end();
	// 				return ANOS_ERROR;
	// 			}
	// 			else
	// 			{
	// 				tmpBackPtr->timer_count += 1;
	// 			}
	// 			break;
	// 		}
	// 		default:
	// 		{
	// 			// None
	// 			break;
	// 		}
	// 		}
	// 		_critical_sec_end();

	// 		return ANOS_EOK;
	// 	}

	// 	// 从运行链表中删除
	// 	anos_err_t ANOS_Olsr_Timer_Del(software_olsr_timer_t *const f_olsr_timer_ptr)
	// 	{
	// 		software_olsr_timer_t zero_timer;

	// 		if (ANOS_NULL == f_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Del:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		memset(&zero_timer, 0, sizeof(zero_timer));

	// 		// 有可能是类似于olsr_delete_link_entry中删除带有LQ的定时器,但由于没启用LQ,所以LQ的定时器数据是全0了的
	// 		if (0 == memcmp(f_olsr_timer_ptr, &zero_timer, sizeof(software_olsr_timer_t)))
	// 		{
	// 			return ANOS_EOK;
	// 		}

	// 		if (e_olsr_timer_deleted == ((*f_olsr_timer_ptr).m_status) || e_olsr_timer_float == ((*f_olsr_timer_ptr).m_status))
	// 		{

	// 			return ANOS_EOK;
	// 		}

	// 		if (e_olsr_timer_running == f_olsr_timer_ptr->m_status || e_olsr_timer_stop == f_olsr_timer_ptr->m_status)
	// 		{
	// 			_critical_sec_start();
	// 			anos_olsr_run_timer_list_del(fg_olsr_run_timer_head_node_ptr, &(f_olsr_timer_ptr->m_ortNode));
	// 			f_olsr_timer_ptr->m_status = e_olsr_timer_deleted;
	// 			_critical_sec_end();
	// 			return ANOS_EOK;
	// 		}
	// 		else
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Del:olsr timer ptr status is wrong.\n\r");
	// 			return ANOS_ERROR;
	// 		}
	// 	}

	// 	anos_err_t ANOS_Olsr_Timer_Stop(software_olsr_timer_t *const f_olsr_timer_ptr)
	// 	{
	// 		if (ANOS_NULL == f_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Stop:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		if (e_olsr_timer_stop == f_olsr_timer_ptr->m_status)
	// 		{
	// 			return ANOS_EOK;
	// 		}

	// 		if (e_olsr_timer_running == f_olsr_timer_ptr->m_status)
	// 		{
	// 			_critical_sec_start();
	// 			f_olsr_timer_ptr->m_status = e_olsr_timer_stop;
	// 			_critical_sec_end();

	// 			return ANOS_EOK;
	// 		}
	// 		else
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Stop:olsr timer's status is wrong.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		return ANOS_ERROR;
	// 	}

	// 	anos_err_t ANOS_Olsr_Timer_Resume(software_olsr_timer_t *const f_olsr_timer_ptr)
	// 	{
	// 		if (ANOS_NULL == f_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Resume:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		if (e_olsr_timer_stop == f_olsr_timer_ptr->m_status)
	// 		{
	// 			_critical_sec_start();
	// 			f_olsr_timer_ptr->m_status = e_olsr_timer_running;
	// 			_critical_sec_end();
	// 		}
	// 		else
	// 		{
	// 			if (e_olsr_timer_running == f_olsr_timer_ptr->m_status)
	// 			{
	// 				return ANOS_EOK;
	// 			}
	// 			else
	// 			{
	// 				LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Resume:olsr timer's status is wrong.\n\r");
	// 				return ANOS_ERROR;
	// 			}
	// 		}
	// 	}

	// 	anos_err_t ANOS_Olsr_Timer_Reset(software_olsr_timer_t *const f_olsr_timer_ptr,
	// 									 anos_tick_t f_tick,
	// 									 anos_bool_t f_is_period)
	// 	{
	// 		_critical_sec_start();
	// 		if (ANOS_NULL == f_olsr_timer_ptr)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Reset:olsr timer ptr is a nullptr.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		if (f_olsr_timer_ptr->m_status != e_olsr_timer_running && f_olsr_timer_ptr->m_status != e_olsr_timer_stop)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Reset:not running list.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		f_olsr_timer_ptr->m_flag = e_olsr_timer_mgmt_pending_reset;
	// 		f_olsr_timer_ptr->m_resetVal.m_reset_loadVal = f_tick;
	// 		f_olsr_timer_ptr->m_resetVal.m_reset_is_period = f_is_period;

	// 		_critical_sec_end();

	// 		return ANOS_EOK;
	// 	}

	// 	// 该函数作为callback放在软件定时器中,软件定时器每进来执行一次,for_each对每个olsr timer加特定数量的tick,
	// 	// 并检查每个timer是否超时,若超时则执行任务,并根据是否是周期的,恢复m_ocurCntVal,亦或是oneshot的直接从此删除
	// 	anos_err_t ANOS_Olsr_Timer_Dispatch(void)
	// 	{
	// 		software_olsr_timer_t *itOlsrTimerd_ptr;
	// 		software_olsr_timer_t *tmpCOlsrTimerd_ptr;

	// #ifdef OLSR_DEBUG
	// 		ANOS_Olsr_Timer_List_Print();
	// #endif

	// 		_critical_sec_start();
	// 		anos_olsr_run_timer_list_foreach_entry_safe(fg_olsr_run_timer_head_node_ptr, itOlsrTimerd_ptr, tmpCOlsrTimerd_ptr)
	// 		{
	// 			olsr_timer_mgmt_flag itOlsrMgmt;

	// 			if (itOlsrTimerd_ptr->m_status == e_olsr_timer_running)
	// 			{
	// 				itOlsrMgmt = itOlsrTimerd_ptr->m_flag;
	// 				switch (itOlsrMgmt)
	// 				{
	// 				case e_olsr_timer_mgmt_default:
	// 				{
	// 					itOlsrTimerd_ptr->m_ocurCntVal -= OLSR_TIMER_DISPATCH_PERIOD_TICK;
	// 					if (itOlsrTimerd_ptr->m_ocurCntVal <= 0)
	// 					{

	// 						itOlsrTimerd_ptr->m_ocallbackFun_ptr(itOlsrTimerd_ptr, itOlsrTimerd_ptr->m_ocallbackPara_ptr);

	// 						if (ANOS_FALSE == itOlsrTimerd_ptr->m_is_period)
	// 						{

	// 							// anos_olsr_run_timer_list_del(fg_olsr_run_timer_head_node_ptr, &(itOlsrTimerd_ptr->m_ortNode));
	// 							ANOS_Olsr_Timer_Del(itOlsrTimerd_ptr);
	// 						}

	// 						// 是周期olsr定时器,重新装载倒计时
	// 						itOlsrTimerd_ptr->m_ocurCntVal = itOlsrTimerd_ptr->m_oloadVal;
	// 						itOlsrTimerd_ptr->m_flag = e_olsr_timer_mgmt_default;
	// 					}
	// 					break;
	// 				}
	// 				case e_olsr_timer_mgmt_pending_reset:
	// 				{

	// 					itOlsrTimerd_ptr->m_oloadVal = itOlsrTimerd_ptr->m_resetVal.m_reset_loadVal;
	// 					itOlsrTimerd_ptr->m_ocurCntVal = itOlsrTimerd_ptr->m_oloadVal;
	// 					itOlsrTimerd_ptr->m_is_period = itOlsrTimerd_ptr->m_resetVal.m_reset_is_period;
	// 					itOlsrTimerd_ptr->m_ocurCntVal -= OLSR_TIMER_DISPATCH_PERIOD_TICK;

	// 					// if (itOlsrTimerd_ptr->m_ocurCntVal <= 0)
	// 					// {
	// 					//     LOCAL_PRINTF("WAR:ANOS_Olsr_Timer_Dispatch:The task was triggered immediately after refresh.\n\r");
	// 					//     // 如果在该任务中会删除甚至释放该olsr定时器描述符所在大的描述符资源(在释放前,就应该先调ANOS_Olsr_Timer_Del,从这个调度链表中删除),那在执行函数前就应该将这个输出型参数置true,

	// 					//     itOlsrTimerd_ptr->m_ocallbackFun_ptr(itOlsrTimerd_ptr, itOlsrTimerd_ptr->m_ocallbackPara_ptr);

	// 					//     if (ANOS_FALSE == itOlsrTimerd_ptr->m_is_period)
	// 					//     {

	// 					//         anos_olsr_run_timer_list_del(fg_olsr_run_timer_head_node_ptr, &(itOlsrTimerd_ptr->m_ortNode));
	// 					//     }
	// 					//     // 是周期olsr定时器,重新装载倒计时
	// 					//     itOlsrTimerd_ptr->m_ocurCntVal = itOlsrTimerd_ptr->m_oloadVal;

	// 					// }
	// 					// 清除标志位
	// 					itOlsrTimerd_ptr->m_flag = e_olsr_timer_mgmt_default;

	// 					break;
	// 				}
	// 				default:
	// 				{
	// 					LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Dispatch:the olsr timer's flag is wrong.\n\r");
	// 					return ANOS_ERROR;
	// 					break;
	// 				}
	// 				}
	// 			}
	// 			else if (itOlsrTimerd_ptr->m_status == e_olsr_timer_stop)
	// 			{
	// 				if (itOlsrTimerd_ptr->m_flag == e_olsr_timer_mgmt_pending_reset)
	// 				{
	// 					itOlsrTimerd_ptr->m_oloadVal = itOlsrTimerd_ptr->m_resetVal.m_reset_loadVal;
	// 					itOlsrTimerd_ptr->m_ocurCntVal = itOlsrTimerd_ptr->m_oloadVal;
	// 					itOlsrTimerd_ptr->m_is_period = itOlsrTimerd_ptr->m_resetVal.m_reset_is_period;
	// 					itOlsrTimerd_ptr->m_ocurCntVal -= OLSR_TIMER_DISPATCH_PERIOD_TICK;

	// 					// 清除标志位
	// 					itOlsrTimerd_ptr->m_flag = e_olsr_timer_mgmt_default;
	// 				}
	// 				continue;
	// 			}
	// 			else if (itOlsrTimerd_ptr->m_status == e_olsr_timer_deleted)
	// 			{
	// 				anos_olsr_run_timer_list_del(fg_olsr_run_timer_head_node_ptr, &(itOlsrTimerd_ptr->m_ortNode));
	// 			}
	// 			else
	// 			{
	// 				LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Dispatch:the olsr timer's status is wrong.\n\r");
	// 				return ANOS_ERROR;
	// 			}
	// 		}
	// 		_critical_sec_end();
	// 		return ANOS_EOK;
	// 	}

	// 	/**
	// 	 * @brief olsr 定时器 调度初始化
	// 	 * @param
	// 	 * @return anos_err_t
	// 	 * @note 初始化调度定时器链表,将olsr定时器调度函数注册进软件定时器中,并进行相关olsr定时器调度配置
	// 	 */
	// 	anos_err_t ANOS_Olsr_Timer_Init()
	// 	{
	// 		anos_err_t r = ANOS_EOK;

	// 		//
	// 		r = anos_olsr_timer_list_init();
	// 		if (ANOS_ERROR == r)
	// 		{
	// 			LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Init:olsr timer run list init failed.\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		fg_twtim_olsr_timer_ptr = anos_twtim_alloc();
	// 		anos_twtim_reg(fg_twtim_olsr_timer_ptr,
	// 					   anos_time_twtim_set_abs_ms(100),
	// 					   e_twtimCountMode_down,
	// 					   e_twtim_ctype_float,
	// 					   ANOS_NULL,
	// 					   ANOS_Olsr_Timer_Dispatch,
	// 					   ANOS_NULL);
	// 		r |= anos_twtim_add(fg_twtim_olsr_timer_ptr);
	// 		r |= anos_twtim_it_enable(fg_twtim_olsr_timer_ptr);
	// 		r |= anos_twtim_autoreload_enable(fg_twtim_olsr_timer_ptr);
	// 		r |= anos_twtim_start(fg_twtim_olsr_timer_ptr);

	// 		if (r != ANOS_EOK)
	// 		{
	// 			LOCAL_PRINTF("ERR: ANOS_Olsr_Timer_Init Error\n\r");
	// 			return ANOS_ERROR;
	// 		}

	// 		return ANOS_EOK;
	// 	}

	// 	void ANOS_Olsr_Timer_Node_Dump(software_olsr_timer_t *f_itOlsrTimerd_ptr)
	// 	{
	// 		LOCAL_PRINTF("\n\r");

	// 		if (f_itOlsrTimerd_ptr->m_status != e_olsr_timer_float && f_itOlsrTimerd_ptr->m_status != e_olsr_timer_running && f_itOlsrTimerd_ptr->m_status != e_olsr_timer_stop)
	// 		{
	// 			int i = 0;
	// 			i = 1;
	// 		}
	// 		LOCAL_PRINTF("| flag | loadVal |         curCntVal       | status  | backptr_type|\n\r");
	// 		LOCAL_PRINTF("%-10d ", f_itOlsrTimerd_ptr->m_flag);
	// 		LOCAL_PRINTF("%-10d ", (uint32_t)f_itOlsrTimerd_ptr->m_oloadVal);
	// 		LOCAL_PRINTF("%-10d ", (uint32_t)f_itOlsrTimerd_ptr->m_ocurCntVal);
	// 		LOCAL_PRINTF("%-10d ", f_itOlsrTimerd_ptr->m_status);
	// 		LOCAL_PRINTF("%-10d ", f_itOlsrTimerd_ptr->m_backptr_info.m_backptr_type);

	// 		LOCAL_PRINTF("\n\r");
	// 	}

	// 	void ANOS_Olsr_Timer_List_Print(void)
	// 	{
	// 		software_olsr_timer_t *itOlsrTimerd_ptr;
	// 		software_olsr_timer_t *tmpCOlsrTimerd_ptr;

	// 		anos_olsr_run_timer_list_foreach_entry_safe(fg_olsr_run_timer_head_node_ptr, itOlsrTimerd_ptr, tmpCOlsrTimerd_ptr)
	// 		{
	// 			ANOS_Olsr_Timer_Node_Dump(itOlsrTimerd_ptr);
	// 		}
	// 	}

	/**
	 * 返回当前时间加上 s 秒后的时间戳.
	 */
	uint32_t anos_olsr_getTimestamp(uint32_t s)
	{
		// g_olsrNowTime = nos_get_sys_ms();

		return g_olsrNowTime + s;
	}

	/**
	 * 返回从当前时间到目标时间戳 s 的剩余毫秒数.
	 * 如果 s 在未来,返回正值.
	 * 如果 s 在过去,返回负值.
	 */
	int32_t anos_olsr_getTimeDue(uint32_t s)
	{
		uint32_t diff;
		// g_olsrNowTime = nos_get_sys_ms;
		if (s > g_olsrNowTime)
		{
			diff = s - g_olsrNowTime;

			/* overflow ? */
			if (diff > (1u << 31))
			{
				return -(int32_t)(0xffffffff - diff);
			}
			return (int32_t)(diff);
		}

		diff = g_olsrNowTime - s;
		/* overflow ? */
		if (diff > (1u << 31))
		{
			return (int32_t)(0xffffffff - diff);
		}
		return -(int32_t)(diff);
	}

	// 判断一个时间戳 s 是否已经超时,基于当前时间 g_olsrNowTime 和一个时间范围阈值(2^31)
	anos_bool_t anos_olsr_isTimedOut(uint32_t s)
	{

		// g_olsrNowTime = nos_get_sys_ms;

		if (s > g_olsrNowTime)
		{
			return s - g_olsrNowTime > (1u << 31);
		}

		return g_olsrNowTime - s <= (1u << 31);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
