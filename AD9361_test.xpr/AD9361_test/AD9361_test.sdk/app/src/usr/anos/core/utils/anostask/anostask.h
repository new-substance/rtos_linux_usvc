//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-14 16:42:43
 * File Name: anostask.h
 * Module Name: anos task
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-14
 * ------------------
 * Description:
 * ANOS 主进程 链式任务表
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTASK_H_PROTECT
#define __ANOSTASK_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anostime.h"
#include "anoslist.h"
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

	/**
	 * @brief 任务运行状态枚举
	 * @param e_tStatus_pool 无状态(在池子里)
	 * @param e_tStatus_float 处于float状态(未进入调度)
	 * @param e_tStatus_waiting 处于等待状态(未挂起等待断言成功)
	 * @param e_tStatus_suspend 处于挂起状态(不进行断言)
	 * @param e_tStatus_running 处于运行状态(正在运行中)
	 */
	typedef enum
	{
		e_tStatus_pool = 0,
		e_tStatus_float,
		e_tStatus_waiting,
		e_tStatus_suspend,
		e_tStatus_running
	} anos_task_status_t;

	/**
	 * @brief 任务位置枚举
	 * @param e_tLocation_pool 处于taskd内存池中
	 * @param e_tLocation_float 处于float位置
	 * @param e_tLocation_p0 处于P0任务队列中
	 * @param e_tLocation_p1 处于P1任务队列中
	 * @param e_tLocation_p2 处于P2任务队列中
	 * @param e_tLocation_p3 处于P3任务队列中
	 * @param e_tLocation_suspend 处于挂起队列中
	 * @note 未测试
	 */
	typedef enum
	{
		e_tLocation_pool = 0,
		e_tLocation_float,
		e_tLocation_p0,
		e_tLocation_p1,
		e_tLocation_p2,
		e_tLocation_p3,
		e_tLocation_suspend
		// e_tLocation_Other
	} anos_task_location_t;

	/**
	 * @brief 任务断言状态枚举
	 * @param e_tAssert_run 任务运行
	 * @param e_tAssert_wait 任务等待
	 */
	typedef enum
	{
		e_tAssert_err = -1,
		e_tAssert_run,
		e_tAssert_wait
	} anos_task_assert_t;

	/**
	 * @brief 任务类型枚举(任务初始化就将类型确定)
	 * @param e_tType_none 未分配类型任务
	 * @param e_tType_autoSuspend 自动挂起任务
	 * @param e_tType_autoDelete 自动删除任务(无法挂起)
	 * @param e_tType_resident 常驻任务(可以挂起)
	 */
	typedef enum
	{
		e_tType_none = 0,
		e_tType_autoSuspend,
		e_tType_autoDelete,
		e_tType_resident
	} anos_task_type_t;

	/**
	 * @brief 任务控制枚举
	 * @param e_tCtrl_none 不需要进行控制
	 * @param e_tCtrl_waitSuspend 等待挂起
	 * @param e_tCtrl_waitResume 等待恢复
	 * @param e_tCtrl_waitDelete 等待删除
	 * @param e_tCtrl_waitAdd 等待加入
	 */
	typedef enum
	{
		e_tCtrl_none = 0,
		e_tCtrl_waitSuspend,
		e_tCtrl_waitResume,
		e_tCtrl_waitDelete,
		e_tCtrl_waitAdd
	} anos_task_ctrl_t;

	/**
	 * @brief 任务优先级枚举
	 * @param e_tPriority_none 无优先级
	 * @param e_tPriority_0 Priority 0
	 * @param e_tPriority_1 Priority 1
	 * @param e_tPriority_2 Priority 2
	 * @param e_tPriority_3 Priority 3
	 * @note 优先级 0 为最高
	 */
	typedef enum
	{
		e_tPriority_none = 0,
		e_tPriority_0,
		e_tPriority_1,
		e_tPriority_2,
		e_tPriority_3
	} anos_task_priority_t;

	/**
	 * @brief 任务信息结构体
	 * @param m_runCnt  运行次数
	 * @param m_start_time  任务开始时间(us) GTIM驱动
	 * @param m_runtime  任务运行时间(us) GTIM驱动
	 * @param m_tStatus  任务状态
	 * @param m_tLocation  任务位置
	 */
	typedef struct
	{
		uint32_t m_runCnt;
		anos_time_t m_start_time;
		anos_time_t m_runtime;
		anos_task_status_t m_tStatus;
		anos_task_location_t m_tLocation;
	} anos_task_info_t;

	/**
	 * @brief ANOS 任务描述符
	 * @param m_taskdNode 任务描述符链表节点,用于任务管理
	 * @param m_thisTaskmd_ptr 本任务的管理描述符指针
	 * @param m_tName 任务名称(非唯一性)
	 * @param m_tid 任务唯一标识ID (唯一性)
	 * @param m_tType 任务类型
	 *        有效参数:
	 *        - \b e_tType_resident – 常驻任务,持续运行
	 *        - \b e_tType_suspend – 单次任务,运行一次后挂起
	 *        - \b e_tType_delete – 单次删除任务,运行一次后自动删除
	 * @param m_tPriority 任务优先级
	 *        有效参数:
	 *        - \b e_tPriority_0 – 优先级 0(最高优先级)
	 *        - \b e_tPriority_1 – 优先级 1
	 *        - \b e_tPriority_2 – 优先级 2
	 *        - \b e_tPriority_3 – 优先级 3(最低优先级)
	 * @param m_tInfo 任务运行信息
	 * @param m_tSvcFun_ptr 任务服务函数指针,定义任务核心逻辑
	 * @param m_tSvcFunPara_ptr 任务服务函数参数指针
	 * @param m_tAssertFun_ptr 任务断言函数指针,用于运行条件检查
	 * @param m_tAssertFunPara_ptr 任务断言函数参数指针
	 * @param m_tInitFun_ptr 任务初始化函数指针,用于任务初始化逻辑
	 * @param m_tInitFunPara_ptr 任务初始化函数参数指针
	 * @param m_tDeinitFun_ptr 任务逆初始化函数指针,用于资源释放
	 * @param m_tDeinitFunPara_ptr 任务逆初始化函数参数指针
	 */
	typedef struct anos_taskd anos_taskd_t;

	/**
	 * @brief ANOS 任务管理描述符
	 * @param m_taskmdNode 任务管理描述符节点
	 * @param m_taskd_ptr 所管理的 任务描述符 指针
	 * @param m_tCtrl 任务控制
	 *        有效参数:
	 *        - \b e_tCtrl_none – 无动作
	 *        - \b e_tCtrl_waitSuspend – 等待挂起
	 *        - \b e_tCtrl_waitResume – 等待恢复
	 *        - \b e_tCtrl_waitDelete – 等待删除
	 *        - \b e_tCtrl_waitAdd – 等待添加
	 * @note 用户的静态 taskmd 一般是不会释放的(也就是用户
	 * 		自上电申请后就一直拿在手里)
	 * @note //! 用户可以使用此 taskmd 管理任务,但是禁止直接用
	 * 		-//! 此管理描述符加入自定义链表,因为一旦调用 del 用户
	 * 		-//! 的 taskmd 就会被重新初始化,这会造成自定义链表
	 * 		-//! 出现野指针,如果用户一定要建立自己的任务链表建议使用
	 * 		-//! User Taskmd Information (anostinfo.c/h) 管理
	 */
	typedef struct
	{
		anos_list_t m_taskmdNode;

		anos_taskd_t *m_taskd_ptr;
		anos_task_ctrl_t m_tCtrl;

	} anos_taskmd_t;

	/**
	 * @brief 任务服务函数指针类型
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义任务的主要服务逻辑函数
	 */
	typedef void (*anos_task_svc_fun_ptr_t)(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief 任务断言函数指针类型
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return anos_task_assert_t 任务断言状态
	 * @note 用于定义任务运行条件检查的断言函数
	 */
	typedef anos_task_assert_t (*anos_task_assert_fun_ptr_t)(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief 任务初始化函数指针类型
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义任务初始化逻辑的函数
	 */
	typedef void (*anos_task_init_fun_ptr_t)(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief 任务逆初始化函数指针类型
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义任务资源释放和逆初始化逻辑的函数
	 */
	typedef void (*anos_task_deinit_fun_ptr_t)(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	// ANOS 任务描述符(续)
	struct anos_taskd
	{
		anos_list_t m_taskdNode;					 // 任务描述符链表节点
		anos_taskmd_t *m_thisTaskmd_ptr;			 // 本任务管理描述符指针
		uint8_t m_tName[ANOS_TASK_NAME_MAXLEN];		 // 任务名称
		uint32_t m_tid;								 // 任务唯一标识ID
		anos_task_type_t m_tType;					 // 任务类型
		anos_task_priority_t m_tPriority;			 // 任务优先级
		anos_task_info_t m_tInfo;					 // 任务运行信息
		anos_task_svc_fun_ptr_t m_tSvcFun_ptr;		 // 任务服务函数指针
		void *m_tSvcFunPara_ptr;					 // 任务服务函数参数指针
		anos_task_assert_fun_ptr_t m_tAssertFun_ptr; // 任务断言函数指针
		void *m_tAssertFunPara_ptr;					 // 任务断言函数参数指针
		anos_task_init_fun_ptr_t m_tInitFun_ptr;	 // 任务初始化函数指针
		void *m_tInitFunPara_ptr;					 // 任务初始化函数参数指针
		anos_task_deinit_fun_ptr_t m_tDeinitFun_ptr; // 任务逆初始化函数指针
		void *m_tDeinitFunPara_ptr;					 // 任务逆初始化函数参数指针
	};

//* list ctr for taskd
#define anos_taskd_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_taskd_t, m_taskdNode)
#define anos_taskd_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_taskd_t, m_taskdNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_taskd_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry((l_head_ptr), anos_taskd_t, m_taskdNode, (c_iterator_ptr))
#define anos_taskd_list_add_head(f_l_head_ptr, f_newNode_ptr) anos_list_add_head((f_l_head_ptr), (f_newNode_ptr))
#define anos_taskd_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_taskd_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_taskd_list_pop_tail(f_l_head_ptr) anos_list_pop_tail((f_l_head_ptr))
#define anos_taskd_list_del_all(f_l_head_ptr) anos_list_clear((f_l_head_ptr))
#define anos_taskd_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_taskd_list_is_empty(f_l_head_ptr) anos_list_is_empty((f_l_head_ptr))

//* list ctr for taskmd
#define anos_taskmd_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_taskmd_t, m_taskmdNode)
#define anos_taskmd_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_taskmd_t, m_taskmdNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_taskmd_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_taskmd_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))

//* list ctr for taskmdListManage
#define anos_taskmd_manage_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_taskmd_t, m_taskmdNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_taskmd_manage_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_taskmd_manage_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_err_t ANOS_Task_Init(void);
	extern anos_err_t ANOS_Task_Init_Test(void);
	extern anos_taskmd_t *ANOS_Task_Reg(uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
										anos_task_type_t f_taskType,
										anos_task_priority_t f_priority,
										anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
										void *f_task_fun_param_ptr,
										anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
										void *f_task_assert_fun_param_ptr,
										anos_task_init_fun_ptr_t f_tInitFun_ptr,
										void *f_tInitFunPara_ptr,
										anos_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
										void *f_tDeinitFunPara_ptr);
	extern anos_taskmd_t *ANOS_Task_Reg_ItMask(uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
											   anos_task_type_t f_taskType,
											   anos_task_priority_t f_priority,
											   anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
											   void *f_task_fun_param_ptr,
											   anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
											   void *f_task_assert_fun_param_ptr,
											   anos_task_init_fun_ptr_t f_tInitFun_ptr,
											   void *f_tInitFunPara_ptr,
											   anos_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
											   void *f_tDeinitFunPara_ptr);
	extern anos_err_t ANOS_Task_Add(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Add_ItMask(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Del(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Del_ItMask(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Suspend(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Suspend_ItMask(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Resume(anos_taskmd_t *const f_taskmd_ptr);
	extern anos_err_t ANOS_Task_Resume_ItMask(anos_taskmd_t *const f_taskmd_ptr);

	extern anos_err_t ANOS_Task_Dispatch(void);		  // Only In main() Function

	extern void ANOS_Task_Full_Info_Dump(const anos_taskd_t *const f_taskd_ptr);
	extern void ANOS_Task_Sample_Info_Print(const anos_taskd_t *const f_taskd_ptr);
	extern void ANOS_Task_Sample_Info_Dump_All(void);
	extern void ANOS_Task_ManageList_Info_Print(void);
	extern void ANOS_Task_SuspendList_Info_Print(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSTASK_H_PROTECT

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
