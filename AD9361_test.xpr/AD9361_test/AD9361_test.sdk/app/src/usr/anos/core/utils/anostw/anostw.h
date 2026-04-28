//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:18:57
 * File Name: anostw.h
 * Module Name: anos timewhell
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * 时间轮调度器
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_TW_H_PROTECT
#define __ANOS_TW_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "xparameters.h"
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
	//* 小圈参数,用于调试
	// #define ANOS_TW_MAIN_WHEEL_SIZE_POW (4U)							// 主轮Size次幂
	// #define ANOS_TW_SUB_WHEEL_MAXNUM (2U)								// 子轮级数
	// #define ANOS_TW_SUB_WHEEL_SIZE_POW (3U)								// 子轮Size次幂
	// #define ANOS_TW_MAIN_WHEEL_SIZE (1U << ANOS_TW_MAIN_WHEEL_SIZE_POW) // 主轮Size
	// #define ANOS_TW_SUB_WHEEL_SIZE (1U << ANOS_TW_SUB_WHEEL_SIZE_POW)	// 子轮Size
	//* 大圈参数
#define ANOS_TW_MAIN_WHEEL_SIZE_POW (6U)							// 主轮Size次幂
#define ANOS_TW_SUB_WHEEL_MAXNUM (7U)								// 子轮级数
#define ANOS_TW_SUB_WHEEL_SIZE_POW (6U)								// 子轮Size次幂
#define ANOS_TW_MAIN_WHEEL_SIZE (1U << ANOS_TW_MAIN_WHEEL_SIZE_POW) // 主轮Size
#define ANOS_TW_SUB_WHEEL_SIZE (1U << ANOS_TW_SUB_WHEEL_SIZE_POW)	// 子轮Size

#define ANOS_TW_PER_SLOT_TIME_VAL ANOS_KTIM_LOAD_VAL_DEFAULT   // 时间轮插槽时间设定值
#define ANOS_TW_PER_SLOT_TIME_UNIT ANOS_KTIM_LOAD_UNIT_DEFAULT // 时间轮插槽时间设定单位

#define ANOS_TW_TASK_NAME_MAXLEN ANOS_TASK_NAME_MAXLEN // 时间轮任务名最大长度

//* list ctr for tw taskd
#define anos_tw_taskd_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_tw_taskd_t, m_twTaskdNode)
#define anos_tw_taskd_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_tw_taskd_t, m_twTaskdNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_tw_taskd_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry((l_head_ptr), anos_tw_taskd_t, m_twTaskdNode, (c_iterator_ptr))
#define anos_tw_taskd_list_add_head(f_l_head_ptr, f_newNode_ptr) anos_list_add_head((f_l_head_ptr), (f_newNode_ptr))
#define anos_tw_taskd_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_tw_taskd_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_tw_taskd_list_pop_tail(f_l_head_ptr) anos_list_pop_tail((f_l_head_ptr))
#define anos_tw_taskd_list_del_all(f_l_head_ptr) anos_list_clear((f_l_head_ptr))
#define anos_tw_taskd_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_tw_taskd_list_is_empty(f_l_head_ptr) anos_list_is_empty((f_l_head_ptr))
#define anos_tw_taskd_list_count(f_l_head_ptr) anos_list_count((f_l_head_ptr))

//* list ctr for tw taskmd
#define anos_tw_taskmd_list_pop_head(f_l_head_ptr) anos_list_pop_head((f_l_head_ptr))
#define anos_tw_taskmd_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), anos_tw_taskmd_t, m_twTaskmdNode)
#define anos_tw_taskmd_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_tw_taskmd_t, m_twTaskmdNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_tw_taskmd_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_tw_taskmd_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 时间轮插槽准确位置(slot position)
	 * @note 用于ANOS时间任务调度器,0 为主轮,1 ~ ANOS_TW_SUB_WHEEL_MAXNUM为各级辅轮
	 * 		其本质是一个 ANOS_TW_SUB_WHEEL_MAXNUM + 1 维坐标
	 */
	typedef uint32_t anos_tw_slot_pos_t[ANOS_TW_SUB_WHEEL_MAXNUM + 1];
	typedef uint32_t *anos_tw_slot_pos_ptr_t;

	/**
	 * @brief 时间轮结构体
	 * @param m_twCurTick 基于KTim的时间轮tick
	 * @param m_twlLastTick 基于KTim的上一次时间轮tick
	 * @param m_curSlot_ptr 现在运行Slot指针
	 * @param m_curSlotPos 现在Slot准确位置
	 * @param m_twTimePerTickInUs 每Tick所对应的时间(us)
	 * @param m_twValPerTick 每Tick所对应的计数值(/)
	 * @param m_subWheelMaxNum const = ANOS_TW_SUB_WHEEL_MAXNUM
	 * @param m_mainWheelSize const = ANOS_TW_MAIN_WHEEL_SIZE
	 * @param m_subWheelSize const = ANOS_TW_SUB_WHEEL_SIZE
	 * @param m_mainWheelPow const = ANOS_TW_MAIN_WHEEL_SIZE_POW
	 * @param m_subWheelPow const = ANOS_TW_SUB_WHEEL_SIZE_POW
	 * @param m_slotsTickSize const 为一个[ANOS_TW_SUB_WHEEL_MAXNUM + 1]
	 * 							的32无符号数组, 记录了各级时间轮每个Slot的所
	 * 							包含的Tick数目,ix = 0对应主轮,其他对应各级子轮
	 * @param m_maxTickMask const = 2^(ANOS_TW_MAIN_WHEEL_SIZE_POW + ANOS_TW_SUB_WHEEL_MAXNUM * ANOS_TW_SUB_WHEEL_SIZE_POW)
	 * 						最大 Tick 掩码,用来防止时间轮套圈出错
	 * @param m_mainWheel 主轮链表头
	 * @param m_subWheel 辅轮链表头
	 * @param m_twTaskdListSuspend anos_list_t 时间轮任务挂起链表
	 * @param m_twTaskdListSuspend_ptr anos_list_t* 时间轮任务挂起链表
	 * @param m_twTaskmdManageList anos_list_t 时间轮任务管理链表
	 * @param m_twTaskmdManageList_ptr anos_list_t* 时间轮任务管理链表
	 * @param m_twTaskmdCtrlList anos_list_t 时间轮任务控制链表
	 * @param m_twTaskmdCtrlList_ptr anos_list_t* 时间轮任务控制链表
	 * @note 时间轮的时间调度不精确,但是其误差在可接受范围内
	 */
	typedef struct
	{
		volatile anos_tick_t m_twCurTick;
		volatile anos_tick_t m_twLastTick;
		volatile anos_list_t *m_curSlot_ptr;
		volatile anos_tw_slot_pos_t m_curSlotPos; // 一维数组,每个数组元素代表相应轮子的slot索引下表
		anos_time_t m_twTimePerTickInUs;
		anos_time_t m_twValPerTick;
		const uint32_t m_subWheelMaxNum;
		const uint32_t m_mainWheelSize;
		const uint32_t m_subWheelSize;
		const uint32_t m_mainWheelPow;
		const uint32_t m_subWheelPow;
		const anos_time_t m_slotsTickSize[ANOS_TW_SUB_WHEEL_MAXNUM + 1]; // 该数组每个元素代表各级时间轮的slot所对应的tick数量,主轮每个slot为1个tick,1级子轮每个slot为64个tick,2级子轮每个slot为64*64个tick,以此类推
		const anos_tick_t m_maxTickMask;

		anos_list_t m_mainWheel[ANOS_TW_MAIN_WHEEL_SIZE];
		anos_list_t m_subWheel[ANOS_TW_SUB_WHEEL_MAXNUM][ANOS_TW_SUB_WHEEL_SIZE];

		// 时间轮任务挂起链表
		anos_list_t m_twTaskdListSuspend;
		anos_list_t *m_twTaskdListSuspend_ptr;
		// 时间轮任务管理链表
		anos_list_t m_twTaskmdManageList;
		anos_list_t *m_twTaskmdManageList_ptr;
		// 时间轮任务控制链表
		anos_list_t m_twTaskmdCtrlList;
		anos_list_t *m_twTaskmdCtrlList_ptr;

	} anos_time_wheel_t;

	/**
	 * @brief 时间轮任务描述符
	 * @param m_twTaskdNode 时间轮任务描述符链表节点,用于任务管理
	 * @param m_thisTwTaskmd_ptr 时间轮任务管理描述符指针,指向用户可用的任务管理描述符
	 * @param m_thisCurSlot_ptr 当前任务所在时间轮槽的链表指针,便于快速定位任务
	 * @param m_tName 时间轮任务名称(用于调试,无管理功能)
	 * @param m_tid 时间轮任务唯一标识ID,同时用作哈希键
	 * @param m_slotPos 任务在时间轮中的槽坐标(加入时的坐标,每次重新加入需刷新)
	 * @param m_type 时间轮任务类型
	 *        有效参数:
	 *        - \b e_twtType_none – 无特定类型
	 *        - \b e_twtType_autoDelete – 自动删除任务,运行后自动移除
	 *        - \b e_twtType_resident – 常驻任务,持续运行
	 * @param m_tTimer 时间轮任务计时器参数,定义任务的定时行为
	 * @param m_tInfo 时间轮任务运行信息
	 * @param m_tCtrl 时间轮任务控制状态
	 *        有效参数:
	 *        - \b e_twtCtrl_none – 无控制状态
	 *        - \b e_twtCtrl_waitSuspend – 等待挂起
	 *        - \b e_twtCtrl_waitResume – 等待恢复
	 *        - \b e_twtCtrl_waitDelete – 等待删除
	 *        - \b e_twtCtrl_waitAdd – 等待添加
	 * @param m_tSvcFun_ptr 时间轮任务服务函数指针,定义任务核心逻辑
	 * @param m_tSvcFunPara_ptr 时间轮任务服务函数参数指针
	 * @param m_tInitFun_ptr 时间轮任务初始化函数指针,用于任务初始化逻辑
	 * @param m_tInitFunPara_ptr 时间轮任务初始化函数参数指针
	 * @param m_tDeinitFun_ptr 时间轮任务逆初始化函数指针,用于资源释放
	 * @param m_tDeinitFunPara_ptr 时间轮任务逆初始化函数参数指针
	 */
	typedef struct anos_tw_taskd anos_tw_taskd_t;

	/**
	 * @brief 时间轮任务控制枚举
	 * @param e_twtCtrl_none 不需要进行控制
	 * @param e_twtCtrl_waitSuspend 等待挂起
	 * @param e_twtCtrl_waitResume 等待恢复
	 * @param e_twtCtrl_waitDelete 等待删除
	 * @param e_twtCtrl_waitAdd 等待加入
	 * @param e_twtCtrl_waitAdd 等待复位
	 */
	typedef enum
	{
		e_twtCtrl_none = 0,
		e_twtCtrl_waitSuspend,
		e_twtCtrl_waitResume,
		e_twtCtrl_waitDelete,
		e_twtCtrl_waitAdd,
		e_twtCtrl_waitReset
	} anos_tw_task_ctrl_t;

	/**
	 * @brief 时间轮任务状态
	 * @param e_twtStatus_pool 无状态
	 * @param e_twtStatus_float (初始化后状态)
	 * @param e_twtStatus_running 正在运行(调度且运行)
	 * @param e_twtStatus_suspend 已挂起(调度但不运行)
	 */
	typedef enum
	{
		e_twtStatus_pool = 0,
		e_twtStatus_float,
		e_twtStatus_suspend,
		e_twtStatus_running
	} anos_tw_task_status_t;

	/**
	 * @brief 时间轮任务位置枚举
	 * @param e_twtLocation_pool 处于taskd内存池中
	 * @param e_twtLocation_float 处于float位置(刚申请出来)
	 * @param e_twtLocation_tw 处于时间轮调度中
	 * @param e_twtLocation_suspend 处于挂起队列中
	 */
	typedef enum
	{
		e_twtLocation_pool = 0,
		e_twtLocation_float,
		e_twtLocation_tw,
		e_twtLocation_suspend
	} anos_tw_task_location_t;

	/**
	 * @brief 时间轮任务信息结构体
	 * @param m_runCnt  服务运行次数
	 * @param m_start_time  任务开始时间(us)
	 * @param m_runtime  任务运行总时间(us)
	 * @param m_tLocation 时间轮任务描述符位置
	 *        有效参数:
	 *        - \b e_twtLocation_pool
	 *        - \b e_twtLocation_float
	 *        - \b e_twtLocation_tw
	 * @param m_tStatus  任务状态
	 *        有效参数:
	 *        - \b e_twtStatus_pool
	 *        - \b e_twtStatus_float
	 *        - \b e_twtStatus_suspend
	 *        - \b e_twtStatus_running
	 */
	typedef struct
	{
		uint32_t m_runCnt;
		anos_time_t m_start_time;
		anos_time_t m_runtime;
		anos_tw_task_location_t m_tLocation;
		anos_tw_task_status_t m_tStatus;
	} anos_tw_task_info_t;

	/**
	 * @brief 时间轮任务计时器参数结构体
	 * @param m_execOffsetInTick 时间轮任务执行偏移时间 (ticks)
	 * @param m_periodInTick 时间轮任务执行周期 (ticks)
	 * @param m_residueInTick 时间轮任务过期剩余时间 (ticks)
	 * @param m_expireInTick 时间轮任务下次执行的过期时间 (ticks)
	 * @note m_execOffsetInUs 指:从任务加入调度到第一此执行时的时间
	 */
	typedef struct
	{
		anos_time_t m_execOffsetInTick;
		anos_time_t m_periodInTick;
		// anos_time_t m_residueInTick;
		// anos_time_t m_expireInTick;
	} anos_tw_task_timer_t;

	/**
	 * @brief 时间轮任务管理描述符
	 * @param m_twTaskmdNode
	 * @param m_twTaskd_ptr
	 * @param m_tCtrl
	 * @note //! 用户可以使用此 taskmd 管理任务,但是禁止直接用
	 * 		-//! 此管理描述符加入自定义链表,因为一旦调用 del 用户
	 * 		-//! 的 taskmd 就会被重新初始化,这会造成自定义链表
	 * 		-//! 出现野指针,如果用户一定要建立自己的任务链表建议使用
	 * 		-//! User Taskmd Information (anostminfo.c/h) 管理
	 *
	 * 		-//! 此外对于调用控制函数内申请的 tw_taskmd, m_tCtrl 用
	 * 		-//! 于记录控制消息并最终由时间轮调度器处理释放;对于用户
	 * 		-//! 手中的 tw_taskmd, m_tCtrl 用于记录上一次控制状态
	 * 		-//! 此状态用于防止用户任务流程调用错误
	 */
	typedef struct
	{
		anos_list_t m_twTaskmdNode;

		anos_tw_taskd_t *m_twTaskd_ptr;
		anos_tw_task_ctrl_t m_tCtrl;

	} anos_tw_taskmd_t;

	/**
	 * @brief 时间轮任务服务函数指针
	 * @param f_thisTwTaskmd_ptr 本任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义时间轮任务的主要服务逻辑函数
	 */
	typedef void (*anos_tw_task_svc_fun_ptr_t)(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief 时间轮任务初始化函数指针类型
	 * @param f_thisTwTaskmd_ptr 本时间轮任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义时间轮任务初始化逻辑的函数
	 */
	typedef void (*anos_tw_task_init_fun_ptr_t)(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

	/**
	 * @brief 时间轮任务逆初始化函数指针类型
	 * @param f_thisTwTaskmd_ptr 本时间轮任务管理描述符指针,由调度器传递
	 * @param f_usrPara_ptr 用户自定义参数指针
	 * @return None
	 * @note 用于定义时间轮任务资源释放和逆初始化逻辑的函数
	 */
	typedef void (*anos_tw_task_deinit_fun_ptr_t)(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

	// 时间轮任务描述符(续)
	struct anos_tw_taskd
	{
		anos_list_t m_twTaskdNode;						// 时间轮任务描述符链表节点
		anos_tw_taskmd_t *m_thisTwTaskmd_ptr;			// 本任务对应的用户可用管理描述符指针
		anos_list_t *m_thisCurSlot_ptr;					// 当前任务所在时间轮槽的链表指针
		uint8_t m_tName[ANOS_TW_TASK_NAME_MAXLEN];		// 时间轮任务名称,调试用
		uint32_t m_tid;									// 时间轮任务唯一标识ID,兼作哈希键
		volatile anos_tw_slot_pos_t m_slotPos;			// 任务在时间轮中的槽坐标,加入时设置
		anos_tw_task_timer_t m_tTimer;					// 时间轮任务计时器参数
		anos_tw_task_info_t m_tInfo;					// 时间轮任务运行信息
		anos_tw_task_svc_fun_ptr_t m_tSvcFun_ptr;		// 时间轮任务服务函数指针
		void *m_tSvcFunPara_ptr;						// 时间轮任务服务函数参数指针
		anos_tw_task_init_fun_ptr_t m_tInitFun_ptr;		// 时间轮任务初始化函数指针
		void *m_tInitFunPara_ptr;						// 时间轮任务初始化函数参数指针
		anos_tw_task_deinit_fun_ptr_t m_tDeinitFun_ptr; // 时间轮任务逆初始化函数指针
		void *m_tDeinitFunPara_ptr;						// 时间轮任务逆初始化函数参数指针
	};
	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_time_wheel_t g_anos_sysTW;
	extern anos_time_wheel_t *g_anos_sysTW_ptr;

	extern anos_err_t ANOS_Tw_Task_Init(void);
	extern anos_tw_taskmd_t *ANOS_Tw_Task_Reg(uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
											  anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
											  void *f_task_fun_param_ptr,
											  anos_tick_t f_execOffsetInTick,
											  anos_tick_t f_periodInTick,
											  anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
											  void *f_tInitFunPara_ptr,
											  anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
											  void *f_tDeinitFunPara_ptr);
	extern anos_tw_taskmd_t *ANOS_Tw_Task_Reg_ItMask(uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
													 anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
													 void *f_task_fun_param_ptr,
													 anos_tick_t f_execOffsetInTick,
													 anos_tick_t f_periodInTick,
													 anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
													 void *f_tInitFunPara_ptr,
													 anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
													 void *f_tDeinitFunPara_ptr);
	extern anos_err_t ANOS_Tw_Task_Add(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Add_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Del(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Del_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Suspend(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Suspend_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Resume(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Resume_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr);
	extern anos_err_t ANOS_Tw_Task_Reset(anos_tw_taskmd_t *const f_twTaskmd_ptr,
										 anos_time_t f_execOffsetInTick,
										 anos_time_t f_periodInTick);
	extern anos_err_t ANOS_Tw_Task_Reset_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr,
												anos_time_t f_execOffsetInTick,
												anos_time_t f_periodInTick);

	extern anos_err_t ANOS_Tw_Task_Dispatch(anos_time_wheel_t *const f_tw_ptr); // Only In Scu Timer IRQ Function
	extern void ANOS_Tw_Task_Full_Info_Dump(const anos_tw_taskd_t *const f_tw_taskd_ptr);
	extern void ANOS_Tw_Task_Sample_Info_Print(const anos_tw_taskd_t *const f_tw_taskd_ptr);
	extern void ANOS_Tw_Task_SuspendList_Info_Print(void);
	extern void ANOS_Tw_Task_ManageList_Info_Print(void);
	// debug
	extern void ANOS_Tw_TaskList_Info_Print(void);

/**/ #define ANOS_TW_TIME_TO_TICK_US(f_val) anos_tw_time_to_tick_ceil(f_val, e_timeUnit_us)
/**/ #define ANOS_TW_TIME_TO_TICK_MS(f_val) anos_tw_time_to_tick_ceil(f_val, e_timeUnit_ms)
/**/ #define ANOS_TW_TIME_TO_TICK_S(f_val) anos_tw_time_to_tick_ceil(f_val, e_timeUnit_s)
/**/ #define ANOS_TW_TIME_TO_TICK_0(f_val) ((anos_time_t)0)

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_TW_H_PROTECT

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