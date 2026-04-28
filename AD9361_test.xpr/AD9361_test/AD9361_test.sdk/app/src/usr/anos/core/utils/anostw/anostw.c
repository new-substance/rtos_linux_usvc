//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-23 12:43:48
 * File Name: anostw.c
 * Module Name: anos timewhell
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-01-23
 * ------------------
 * Description:
 * 时间轮调度器
 * 注意:
 * 	1. 时间轮的时间判断精度设定为 us (tick精度随硬件计时器而定)
 *  2. 时间轮受KTIM驱动,//!但时间轮无法直接影响KTIM的任何运行过程
 *  3. 任务周期为 0us 则为一次删除任务
 *  4. 任务操作流程图示:
 *	                     +------+
 *	                     |      |
 *	                     | Stop |
 *	                     |      |
 *	                     +----/-+
 *	                       ^  |
 *	             Suspend   |  |  Resume
 *	                       |  v
 *	+------+   +------+  +-/----+   +------+
 *	|      |   |      |  |      |   |      |
 *	| Reg  |-->|  Add |->| Run  |-->|  Del |
 *	|      |   |      |  |      |   |      |
 *	+------+   +------+  +------+   +---/--+
 *	    ^                               |
 *	    |                               |
 *	    |-------------------------------|
 * 5. 注意 ktick 值不可以回退或步进超过1,否则一旦漏掉任务或多次降级任务覆盖则错过
 * 		的任务几百上千年也执行不到了,这也侧面要求了在CPU中操作时间轮任务时间的属性
 * 		时尽量在获取Tick操作时屏蔽中断(ItMask)
 * 6. 除非重新初始化否则时间轮只能单向步进1运行
 * 7. 时间轮调度器运行流程:
 * 		(1).Tick获取和断言
 * 		(2).任务管理
 * 		(3).插槽定位和任务执行
 * 		(4).任务重入和辅轮加载
 * 8. 任务时间相关参数不做安全性保证
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anostw.h"
#include "anosmp.h"
#include "xbsp_scutimer.h"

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

/**
 * @brief 判断任务是否在池子内
 * @note e_twtLocation_pool:e_twtStatus_pool
 */
/**/ #define anos_tw_taskd_assert_pool(f_twTaskdToAssert_ptr) (((f_twTaskdToAssert_ptr)->m_tInfo.m_tLocation == e_twtLocation_pool && \
																(f_twTaskdToAssert_ptr)->m_tInfo.m_tStatus == e_twtStatus_pool)       \
																   ? ANOS_TRUE                                                        \
																   : ANOS_FALSE)
/**
 * @brief 判断任务是否为刚Alloc出
 * @note e_twtLocation_float:e_twtStatus_float
 */
/**/ #define anos_tw_taskd_assert_float(f_twTaskdToAssert_ptr) (((f_twTaskdToAssert_ptr)->m_tInfo.m_tLocation == e_twtLocation_float && \
																 (f_twTaskdToAssert_ptr)->m_tInfo.m_tStatus == e_twtStatus_float)       \
																	? ANOS_TRUE                                                         \
																	: ANOS_FALSE)
/**
 * @brief 判断任务是否已在时间轮内运行
 * @note e_twtLocation_tw:e_twtStatus_running
 */
/**/ #define anos_tw_taskd_assert_tw(f_twTaskdToAssert_ptr) (((f_twTaskdToAssert_ptr)->m_tInfo.m_tLocation == e_twtLocation_tw && \
															  (f_twTaskdToAssert_ptr)->m_tInfo.m_tStatus == e_twtStatus_running)  \
																 ? ANOS_TRUE                                                      \
																 : ANOS_FALSE)
/**
 * @brief 判断任务是否被挂起
 * @note e_twtLocation_suspend:e_twtStatus_suspend
 */
/**/ #define anos_tw_taskd_assert_suspend(f_twTaskdToAssert_ptr) (((f_twTaskdToAssert_ptr)->m_tInfo.m_tLocation == e_twtLocation_suspend && \
																   (f_twTaskdToAssert_ptr)->m_tInfo.m_tStatus == e_twtStatus_suspend)       \
																	  ? ANOS_TRUE                                                           \
																	  : ANOS_FALSE)
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS 系统调度时间轮
	 * @note 用于ANOS时间任务调度器
	 */
	anos_time_wheel_t g_anos_sysTW;
	anos_time_wheel_t *g_anos_sysTW_ptr;

	// 时间轮任务描述符池子(Tw Taskd)
	static anos_list_t fg_anos_twTaskdListPool;
	static anos_list_t *fg_anos_twTaskdListPool_ptr;

	// 时间轮任务管理描述符池子(Tw Taskmd)
	static anos_list_t fg_anos_twTaskmdListPool;
	static anos_list_t *fg_anos_twTaskmdListPool_ptr;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static anos_tw_taskd_t *anos_tw_taskmd_find_taskd(anos_tw_taskd_t *f_tw_taskdToFind_ptr);
	static anos_tw_taskd_t *anos_tw_taskd_list_find_taskd(anos_list_t *f_tw_taskdListHead_ptr,
														  anos_tw_taskd_t *f_tw_taskdToFind_ptr);
/**/ #define anos_tw_taskd_find_suspend(f_tw_taskdToFind_ptr) anos_tw_taskd_list_find_taskd(g_anos_sysTW_ptr->m_twTaskdListSuspend_ptr, (f_tw_taskdToFind_ptr))

	//* mem ctrl

	static anos_tw_taskmd_t *anos_tw_taskmd_alloc(void);
	static anos_err_t anos_tw_taskmd_free(anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_tw_taskd_t *anos_tw_taskd_alloc(void);
	static anos_err_t anos_tw_taskd_free(anos_tw_taskd_t *f_tw_taskd_ptr);

	//* slot and tick ctrl

	static anos_tick_t anos_tw_time_to_tick_ceil(anos_time_wheel_t *const f_tw_ptr,
												 anos_time_t f_time,
												 anos_time_unit_t f_unit);
	static anos_list_t *anos_tw_tick_to_slot_abs(anos_time_wheel_t *const f_tw_ptr, anos_tick_t f_tick);
	static anos_list_t *anos_tw_tick_to_slot_task_vs_ref(anos_time_wheel_t *const f_tw_ptr,
														 anos_tw_slot_pos_ptr_t f_taskPos_ptr,
														 anos_tw_slot_pos_ptr_t f_refPos_ptr);
	static int32_t anos_tw_tick_get_wheel(anos_time_wheel_t *const f_tw_ptr, anos_tick_t f_tick);
	static anos_err_t anos_tw_tick_to_slot_accu(anos_time_wheel_t *const f_tw_ptr,
												anos_tick_t f_tick,
												anos_tw_slot_pos_ptr_t fr_slotPos_arr);
	static anos_list_t *anos_tw_get_cur_slot(anos_time_wheel_t *const f_tw_ptr);
	static int32_t anos_tw_pos_cmp(anos_time_wheel_t *const f_tw_ptr,
								   anos_tw_slot_pos_ptr_t f_posA,
								   anos_tw_slot_pos_ptr_t f_posB);

	//* _tw ctrl
	static anos_err_t _tw_task_do_init(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_do_deinit(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);

	static anos_err_t _tw_cascade(const anos_time_wheel_t *f_tw_ptr);

	static anos_err_t _tw_task_run(anos_time_wheel_t *const f_tw_ptr, anos_list_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_add(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_readd(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_delete(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_suspend(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	static anos_err_t _tw_task_resume(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);

	//* tw_ctrl

	static anos_list_t *anos_tw_task_scheduler(anos_time_wheel_t *const f_tw_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	// l0-----------------------*\
		//l0 Tw Taskm Description
	// l0-----------------------*/

	/**
	 * @brief 申请 Tw Task Manage Description
	 * @return anos_tw_taskmd_t * r_tw_taskmd_ptr
	 */
	static anos_tw_taskmd_t *anos_tw_taskmd_alloc(void)
	{
		anos_list_t *tmp_list_ptr;
		anos_tw_taskmd_t *r_tw_taskmd_ptr;

		if (anos_tw_taskd_list_is_empty(fg_anos_twTaskmdListPool_ptr))
		{
			LOCAL_PRINTF("ERR: Tw Taskmd Run Out !\n\r");
			return ANOS_NULL;
		}

		tmp_list_ptr = anos_tw_taskmd_list_pop_head(fg_anos_twTaskmdListPool_ptr);
		if (tmp_list_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Tw Taskmd Pop Error !\n\r");
			return ANOS_NULL;
		}
		r_tw_taskmd_ptr = anos_tw_taskmd_list_entry(tmp_list_ptr);
		r_tw_taskmd_ptr->m_tCtrl = e_twtCtrl_none;
		return r_tw_taskmd_ptr;
	}

	/**
	 * @brief 释放 Tw Task Manage Description
	 * @param f_twTaskmd_ptr 已使用完毕的 taskmd
	 * @return anos_err_t
	 * @note 将已经使用完毕的 tw taskmd 放回内存池
	 */
	static anos_err_t anos_tw_taskmd_free(anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Free A null Tw Taskmd !\n\r");
			return ANOS_ERROR;
		}
		f_twTaskmd_ptr->m_twTaskd_ptr = ANOS_NULL;
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_none;
		anos_tw_taskmd_list_add_tail(fg_anos_twTaskmdListPool_ptr, &(f_twTaskmd_ptr->m_twTaskmdNode));
		return ANOS_EOK;
	}

	/**
	 * @brief 在管理描述符链表 g_anos_sysTW_ptr->m_twTaskmdManageList_ptr 查找tw_Taskd
	 * @param f_tw_taskdToFind_ptr 待查找tw_taskd
	 * @return anos_tw_taskd_t *
	 */
	static anos_tw_taskd_t *anos_tw_taskmd_find_taskd(anos_tw_taskd_t *f_tw_taskdToFind_ptr)
	{
		anos_tw_taskmd_t *tw_tmpCTaskmd_ptr;
		anos_tw_taskmd_t *tw_itTaskmd_ptr;

		if (f_tw_taskdToFind_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_tw_taskmd_find_taskd:Find a Null Tw_Taskd Managed!\n\r");
			return ANOS_NULL;
		}

		anos_tw_taskmd_list_foreach_entry_safe(g_anos_sysTW_ptr->m_twTaskmdManageList_ptr, tw_itTaskmd_ptr, tw_tmpCTaskmd_ptr)
		{
			if (tw_itTaskmd_ptr->m_twTaskd_ptr == f_tw_taskdToFind_ptr)
			{
				return tw_itTaskmd_ptr->m_twTaskd_ptr;
			}
		}
		return ANOS_NULL;
	}

	// l0-----------------------*\
		//l0 Tw Task Description
	// l0-----------------------*/

	/**
	 * @brief 在对应 tw_taskd 链表 查找 tw_taskd
	 * @param f_tw_taskdListHead_ptr 要查找的 tw_taskd 链表头
	 * @param f_tw_taskdToFind_ptr 待查找tw_taskd
	 * @return anos_tw_taskd_t *
	 */
	static anos_tw_taskd_t *anos_tw_taskd_list_find_taskd(anos_list_t *f_tw_taskdListHead_ptr,
														  anos_tw_taskd_t *f_tw_taskdToFind_ptr)
	{
		anos_tw_taskd_t *tw_tmpCTaskd_ptr;
		anos_tw_taskd_t *itTwTaskd_ptr;

		if (f_tw_taskdListHead_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Search a Null Tw_Taskd List!\n\r");
			return ANOS_NULL;
		}
		if (f_tw_taskdToFind_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Find a Null Tw_Taskd Managed!\n\r");
			return ANOS_NULL;
		}

		anos_tw_taskd_list_foreach_entry_safe(f_tw_taskdListHead_ptr, itTwTaskd_ptr, tw_tmpCTaskd_ptr)
		{
			if (itTwTaskd_ptr == f_tw_taskdToFind_ptr)
			{
				return itTwTaskd_ptr;
			}
		}
		return ANOS_NULL;
	}

	/**
	 * @brief 申请Tw Taskd
	 * @return anos_tw_taskd_t *
	 * @note 向任务描述符内存池申请一个 anos_tw_taskd_t *
	 */
	static anos_tw_taskd_t *anos_tw_taskd_alloc(void)
	{
		anos_list_t *tmp_list_ptr;
		anos_tw_taskd_t *r_tw_taskd_ptr;

		if (anos_tw_taskd_list_is_empty(fg_anos_twTaskdListPool_ptr))
		{
			LOCAL_PRINTF("ERR: Tw Taskd Run out !\n\r");
			return ANOS_NULL;
		}

		tmp_list_ptr = anos_tw_taskd_list_pop_head(fg_anos_twTaskdListPool_ptr);
		r_tw_taskd_ptr = anos_tw_taskd_list_entry(tmp_list_ptr);
		if (r_tw_taskd_ptr->m_tInfo.m_tLocation != e_twtLocation_pool)
		{
			LOCAL_PRINTF("ERR: Alloc A Tw Taskd Not in Pool!\n\r");
			return ANOS_NULL;
		}
		r_tw_taskd_ptr->m_tInfo.m_tLocation = e_twtLocation_float;
		r_tw_taskd_ptr->m_tInfo.m_tStatus = e_twtStatus_float;

		return r_tw_taskd_ptr;
	}

	/**
	 * @brief 释放 tw_taskd
	 * @param f_tw_taskd_ptr 已使用完毕的taskd
	 * @return anos_err_t
	 * @note 将已经使用完毕的任务描述符放回内存池
	 * 		.//!(同时会释放本任务注册时的管理描述符)
	 */
	static anos_err_t anos_tw_taskd_free(anos_tw_taskd_t *f_tw_taskd_ptr)
	{
		if (f_tw_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Free A Null Taskd !\n\r");
			return ANOS_ERROR;
		}
		if (f_tw_taskd_ptr->m_tInfo.m_tLocation == e_twtLocation_pool)
		{
			LOCAL_PRINTF("ERR: Free A in Pool Taskd !\n\r");
			return ANOS_ERROR;
		}

		//* 状态清除
		uint32_t ix = 0;
		for (ix = 0; ix < ANOS_TW_TASK_NAME_MAXLEN; ix++)
		{
			f_tw_taskd_ptr->m_tName[ix] = 0;
		}
		// f_tw_taskd_ptr->m_tid 保持
		f_tw_taskd_ptr->m_tSvcFunPara_ptr = ANOS_NULL;
		f_tw_taskd_ptr->m_tSvcFun_ptr = ANOS_NULL;
		// 删除任务描述符时,同时要将其回指向的用户所拿的对应的任务管理描述符指针中指向自己的指针置空,
		// 切记不能将m_thisTaskmd_ptr置空,这样指向任务管理描述符空间的m_thisTaskmd_ptr就成为野指针了,会导致这一块任务描述符空间就无法回收了
		f_tw_taskd_ptr->m_thisTwTaskmd_ptr->m_twTaskd_ptr = ANOS_NULL; // 这里是用户手持的Taskmd
		// 将用户所拿的任务管理描述符回收
		anos_tw_taskmd_free(f_tw_taskd_ptr->m_thisTwTaskmd_ptr);
		f_tw_taskd_ptr->m_thisTwTaskmd_ptr = ANOS_NULL;

		f_tw_taskd_ptr->m_tInfo.m_runCnt = 0;
		f_tw_taskd_ptr->m_tInfo.m_start_time = 0;
		f_tw_taskd_ptr->m_tInfo.m_runtime = 0;
		f_tw_taskd_ptr->m_tInfo.m_tStatus = e_twtStatus_pool;
		f_tw_taskd_ptr->m_tInfo.m_tLocation = e_twtLocation_pool;
		f_tw_taskd_ptr->m_thisCurSlot_ptr = ANOS_NULL;
		f_tw_taskd_ptr->m_tInitFun_ptr = ANOS_NULL;
		f_tw_taskd_ptr->m_tInitFunPara_ptr = ANOS_NULL;
		f_tw_taskd_ptr->m_tDeinitFun_ptr = ANOS_NULL;
		f_tw_taskd_ptr->m_tDeinitFunPara_ptr = ANOS_NULL;

		anos_tw_taskd_list_add_tail(fg_anos_twTaskdListPool_ptr, &(f_tw_taskd_ptr->m_twTaskdNode));

		return ANOS_EOK;
	}

	// l0-----------------------*\
		//l0 Time And Tick Ctrl
	// l0-----------------------*/

	/**
	 * @brief 根据时间获取对应 tick 数,用于在加入任务时将用户定义的周期转变为
	 * 			tick绝对值方便处理
	 * @param f_time 时间值
	 * @param f_unit 时间单位
	 *        有效参数:
	 *        - \b e_timeUnit_ns
	 *        - \b e_timeUnit_us
	 *        - \b e_timeUnit_ms
	 *        - \b e_timeUnit_s
	 * @return anos_tick_t r_tick (>= 1)
	 * @note  本函数向上取整,得出的是 ktick ,此返回值 >= 1
	 */
	static anos_tick_t anos_tw_time_to_tick_ceil(anos_time_wheel_t *const f_tw_ptr,
												 anos_time_t f_time,
												 anos_time_unit_t f_unit)
	{
		anos_time_t valPerTick;
		anos_time_t valTmp;
		anos_tick_t r_tick;
		// valPerTick = anos_ktime_tick_to_val(1);
		valPerTick = f_tw_ptr->m_twValPerTick;

		switch (f_unit)
		{
		case e_timeUnit_ns:
		{
			valTmp = anos_ktime_ns_to_val(f_time);
			r_tick = (anos_tick_t)(valTmp / valPerTick);
			break;
		}
		case e_timeUnit_us:
		{
			valTmp = anos_ktime_us_to_val(f_time);
			r_tick = (anos_tick_t)(valTmp / valPerTick);
			break;
		}
		case e_timeUnit_ms:
		{
			valTmp = anos_ktime_ms_to_val(f_time);
			r_tick = (anos_tick_t)(valTmp / valPerTick);
			break;
		}
		case e_timeUnit_s:
		{
			valTmp = anos_ktime_s_to_val(f_time);
			r_tick = (anos_tick_t)(valTmp / valPerTick);
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: Time to Tick No Such Unit !\n\r");
			return ANOS_NULL;
		}
		}

		if (r_tick == 0)
		{
			LOCAL_PRINTF("WAR: Time to Tick: Time Too Short !\n\r");
			return 1;
		}
		return r_tick;
	}

	/**
	 * @brief 获取对应 Tick 所指向的时间轮插槽绝对位置(以 主轮0插槽 为参考点),首次加入slot的任务描述符挂载slot函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_tick tick大小
	 * @return anos_list_t * r_slotListHead_ptr 应时间轮插槽指针(链表头指针)
	 * @note 本函数以 主轮0插槽 为参考点给出对应插槽的指针,根据f_tick给出f_tick对应所在哪个轮子的哪个slot上,返回这个slot的头指针,直接传时间轮中的curtick,则取得的是该tick在哪个轮子的哪个slot位置
	 */
	static anos_list_t *anos_tw_tick_to_slot_abs(anos_time_wheel_t *const f_tw_ptr, anos_tick_t f_tick)
	{
		uint8_t twIx = 0; // 正在判断的轮号
		uint64_t slotBoundary = f_tw_ptr->m_mainWheelSize;
		uint64_t slotBoundaryLast = 1;
		uint16_t slotBoundaryPow = f_tw_ptr->m_mainWheelPow;
		anos_list_t *r_slotListHead_ptr;

		//* 找到 Tick 在时间轮中的大致位置
		for (twIx = 0; twIx < (f_tw_ptr->m_subWheelMaxNum + 1); twIx++)
		{
			if (f_tick < slotBoundary)
			{
				if (twIx == 0)
				{
					r_slotListHead_ptr = &(f_tw_ptr->m_mainWheel[f_tick]);
					return r_slotListHead_ptr;
				}
				else
				{
					r_slotListHead_ptr = &(f_tw_ptr->m_subWheel[twIx - 1][(uint32_t)(f_tick / slotBoundaryLast)]);
					return r_slotListHead_ptr;
				}
			}
			// 移动边界
			slotBoundaryLast = slotBoundary;
			slotBoundaryPow += f_tw_ptr->m_subWheelPow;
			if (slotBoundaryPow > 63)
			{
				LOCAL_PRINTF("ERR: Tick to Slot Overflow\n\r");
				return ANOS_NULL;
			}
			slotBoundary = (uint64_t)((uint64_t)1 << slotBoundaryPow);
		}

		LOCAL_PRINTF("ERR: anos_tw_tick_to_slot_abs: Tick Overflow\n\r");
		return ANOS_NULL;
	}

	/**
	 * @brief 获取任务描述符加入时间轮slot函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_taskPos_ptr 进行比较的任务描述符的位置指针(决定返回的指针位置)
	 * @param f_refPos_ptr 被比较的参考位置指针
	 * @return anos_list_t *
	 * @note f_twtaskd_ptr为要加入的任务描述符 a与b比较pos,找到周期任务下次要加入的slot位置,返回该位置:r_slot_to_add_ptr
	 * 		如果完全相等则返回ANOS_NULL,这里注释给的例程的主轮size和子轮级数和size可能与anostw.h中定义的不同,这里只是为了帮助你理解代码
	 */
	static anos_list_t *anos_tw_tick_to_slot_task_vs_ref(anos_time_wheel_t *const f_tw_ptr, anos_tw_slot_pos_ptr_t f_taskPos_ptr, anos_tw_slot_pos_ptr_t f_refPos_ptr)
	{
		int32_t ix;
		uint32_t ixDiff;
		anos_list_t *r_slot_to_add_ptr;
		int32_t cmpResult;
		anos_bool_t samePos = ANOS_FALSE;

		ixDiff = 0; // 必须清零
		// 通过比较任务下次执行的pos与此时时间轮的pos比较大小,如果没套圈,任务的pos＞时间轮的pos,合法套圈应该是任务的pos＜时间轮的pos
		// 套圈和不套圈的加入slot策略是不同的,不套圈,是要和时间轮的相同位做比较,找到首次不同的下标
		cmpResult = anos_tw_pos_cmp(f_tw_ptr, f_taskPos_ptr, f_refPos_ptr);
		// 比较任务位置和参考位置的先后,用以确认是否套圈
		if (cmpResult > 0) // 未套圈
		{
			// 找到下一次要挂到的低级辅轮Slot位置
			for (ix = (f_tw_ptr->m_subWheelMaxNum + 1) - 1; ix >= 0; ix--)
			{
				if (f_taskPos_ptr[ix] == f_refPos_ptr[ix]) // 任务的pos与当前时间轮的pos比较每位是否相等,找到第一个不相等的位置
				{
					ixDiff = ix;
					if (ix == 0)
					{
						samePos = ANOS_TRUE;
					}
				}
				else
				{
					ixDiff--;
					break;
				}
			}

			// 任务的pos与时间轮的pos完全相同,在这里就是任务原地不动,非法pos
			if (ixDiff == 0 && samePos == ANOS_TRUE) // eg:任务的slotpos=[8,3,2,4] 时间轮的slotpos=[8,3,2,4]
			{
				LOCAL_PRINTF("ERR: anos_tw_tick_to_slot_task_vs_ref: ixDiff = 0 Error!\n\r");
				return ANOS_NULL;
			}
			else if (ixDiff == 0 && samePos == ANOS_FALSE) // eg:任务的slotpos=[10,0,0,0] 时间轮的slotpos=[6,0,0,0],与上面的ixDiff都是0,但是意义却不同,前者是非法pos,后者是slotpos只有最低位改变了,合法
			{
				r_slot_to_add_ptr = &(f_tw_ptr->m_mainWheel[f_taskPos_ptr[0]]);
				return r_slot_to_add_ptr;
			}
			else if (ixDiff == (uint32_t)-1) // 任务的pos与时间轮的pos最高位就不同 eg:任务的slotpos=[8,5,4,7] 时间轮的slotpos=[8,3,2,4],则直接加入第三级辅轮的slot7中
			{
				// 最高位就不同,需要加到最高辅轮的相应slot中
				r_slot_to_add_ptr = &(f_tw_ptr->m_subWheel[f_tw_ptr->m_subWheelMaxNum - 1][f_taskPos_ptr[f_tw_ptr->m_subWheelMaxNum]]);
				return r_slot_to_add_ptr;
			}
			// 找到首次不相同的下标,加入slot eg:任务的slotpos=[4,9,6,7] 时间轮的slotpos=[3,5,4,7],则直接加入第二级辅轮的slot6中
			r_slot_to_add_ptr = &(f_tw_ptr->m_subWheel[ixDiff - 1][f_taskPos_ptr[ixDiff]]);
			return r_slot_to_add_ptr;
		}
		// 套圈和不套圈的加入slot策略是不同的,套圈,只需要找到task的pos不为0的最高位下标
		else if (cmpResult < 0) // 套圈且小于1圈(<0)
		{
			// 找到下一次要挂到的低级辅轮Slot位置(这次是找任务的pos不是0的)
			for (ix = (f_tw_ptr->m_subWheelMaxNum + 1) - 1; ix >= 0; ix--) // 注意是uint -1时也是>0的
			{
				if (f_taskPos_ptr[ix] == 0)
				{
					ixDiff = ix;
				}
				else
				{
					ixDiff--;
					break;
				}
			}
			if (ixDiff == 0) // 加入主轮,eg:slotpos=[3,0,0,0]这时直接加入主轮的slot3中
			{
				r_slot_to_add_ptr = &(f_tw_ptr->m_mainWheel[f_taskPos_ptr[0]]);
				return r_slot_to_add_ptr;
			}
			else if (ixDiff == (uint32_t)-1) // 最高位就不是0,eg:slotpos=[3,4,5,6],直接加入第三级辅轮中的slot6中
			{
				r_slot_to_add_ptr = &(f_tw_ptr->m_subWheel[f_tw_ptr->m_subWheelMaxNum - 1][f_taskPos_ptr[f_tw_ptr->m_subWheelMaxNum]]);
				return r_slot_to_add_ptr;
			}

			// 否则加入辅轮 eg:slotpos=[3,4,5,0],直接加入第二级辅轮中的slot5中
			r_slot_to_add_ptr = &(f_tw_ptr->m_subWheel[ixDiff - 1][f_taskPos_ptr[ixDiff]]);
			return r_slot_to_add_ptr;
		}
		else // 加入没有偏移(=0)或刚好套一圈(=0)
		{
			// 直接报错
			LOCAL_PRINTF("ERR: anos_tw_tick_to_slot_task_vs_ref: loop Error!\n\r");
			return ANOS_NULL;
		}
		// 直接报错
		LOCAL_PRINTF("ERR: anos_tw_tick_to_slot_task_vs_ref: None Error!\n\r");
		return ANOS_NULL;
	}

	/**
	 * @brief 查找 Tick 的绝对轮位置 (以 主轮0插槽 为参考点),查找 f_tick 在时间轮中的位置,即它属于哪个轮号(twIx)
	 * @param f_tw_ptr 时间轮指针
	 * @param f_tick tick大小
	 * @return int32_t 轮位置
	 *        - \b -1 :错误
	 *        - \b 0 :主轮
	 *        - \b >0 :(r - 1级)辅轮
	 */
	static int32_t anos_tw_tick_get_wheel(anos_time_wheel_t *const f_tw_ptr, anos_tick_t f_tick)
	{
		int32_t twIx = 0; // 正在判断的轮号
		uint64_t slotBoundary = f_tw_ptr->m_mainWheelSize;
		uint16_t slotBoundaryPow = f_tw_ptr->m_mainWheelPow;

		//* 找到 Tick 在时间轮中的位置
		for (twIx = 0; twIx < (f_tw_ptr->m_subWheelMaxNum + 1); twIx++)
		{
			if (f_tick < slotBoundary)
			{
				return twIx;
			}
			// 移动边界
			slotBoundaryPow += f_tw_ptr->m_subWheelPow;
			if (slotBoundaryPow > 63)
			{
				return -1;
				LOCAL_PRINTF("ERR: Tick to Slot Overflow\n\r");
			}
			slotBoundary = (uint64_t)((uint64_t)1 << slotBoundaryPow);
		}
		LOCAL_PRINTF("ERR: Tick to Slot Lost\n\r");
		return -1;
	}

	/**
	 * @brief 通过传入的tick大小给fr_slotPos_arr所指向的数组赋值
	 * @param f_tw_ptr 时间轮指针
	 * @param f_tick tick大小(应当是当前时间轮的tick+距离下一次要执行需要多大的tick)
	 * @param fr_slotPos_arr 待修改的一维数组地址
	 * @return anos_err_t
	 * @note 根据tick大小将tick转换成由主轮+各级辅轮所表示的一维数组
	 */
	static anos_err_t anos_tw_tick_to_slot_accu(anos_time_wheel_t *const f_tw_ptr,
												anos_tick_t f_tick,
												anos_tw_slot_pos_ptr_t fr_slotPos_arr)
	{

		uint32_t ix;
		int32_t posNow;
		anos_tick_t tmpTick;

		tmpTick = f_tick % f_tw_ptr->m_maxTickMask;

		if (fr_slotPos_arr == ANOS_NULL)
		{
			return ANOS_ERROR;
			LOCAL_PRINTF("ERR: Slot Position Null\n\r");
		}

		for (ix = 0; ix < (f_tw_ptr->m_subWheelMaxNum + 1); ix++)
		{
			fr_slotPos_arr[ix] = 0;
		}

		if (tmpTick == 0)
		{
			return ANOS_EOK;
		}

		for (ix = 0; ix < (f_tw_ptr->m_subWheelMaxNum + 1) && (tmpTick > 0); ix++)
		{
			posNow = anos_tw_tick_get_wheel(f_tw_ptr, tmpTick);
			if (posNow == -1)
			{
				return ANOS_ERROR;
				LOCAL_PRINTF("ERR: Slot Position -1 Error\n\r");
			}

			fr_slotPos_arr[posNow] = (uint32_t)(tmpTick / f_tw_ptr->m_slotsTickSize[posNow]);
			tmpTick %= f_tw_ptr->m_slotsTickSize[posNow];
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 获取现在要运行的slot
	 * @param f_tw_ptr 时间轮指针
	 * @return anos_list_t *
	 * @note 本函数以 主轮0插槽 为参考点,返回主轮要执行的slot链表
	 */
	static anos_list_t *anos_tw_get_cur_slot(anos_time_wheel_t *const f_tw_ptr)
	{
		// 本函数的abs的第二个参数由于给时间轮中的tick模主轮大小,则只会在0~主轮大小-1,配合abs就可以算出主轮要执行的slot位置
		return (anos_tw_tick_to_slot_abs(f_tw_ptr, (f_tw_ptr->m_twCurTick) % (f_tw_ptr->m_mainWheelSize)));
	}

	/**
	 * @brief 比较 f_posA 和 f_posB 大小
	 * @param f_tw_ptr 时间轮指针
	 * @return A=B 0, A>B 1, A<B -1
	 */
	static int32_t anos_tw_pos_cmp(anos_time_wheel_t *const f_tw_ptr, anos_tw_slot_pos_ptr_t f_posA, anos_tw_slot_pos_ptr_t f_posB)
	{
		int32_t ix;
		// 从pos的最右边数组元素开始比较
		for (ix = (f_tw_ptr->m_subWheelMaxNum + 1) - 1; ix >= 0; ix--)
		{
			if (f_posA[ix] == f_posB[ix])
			{
				// 高位相等,向低位继续比较
				continue;
			}
			else if (f_posA[ix] > f_posB[ix])
			{
				// 左边>右边,则说明f_posA>f_posB
				return 1;
			}
			else
			{
				// 左边<右边,则说明f_posA<f_posB
				return -1;
			}
		}

		// f_posA==f_posB
		return 0;
	}

	// l0-----------------------*\
		//l0 Tw Ctrl
	// l0-----------------------*/

	/**
	 * @brief 执行时间轮任务初始化
	 * @details 初始化任务管理描述符指定的时间轮任务,检查时间轮和任务描述符的有效性,并在需要时调用任务的初始化函数.
	 *          若任务已初始化或参数无效,则返回错误.
	 *
	 * @param f_tw_ptr 时间轮对象指针,类型为 anos_time_wheel_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮对象
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符,且其 m_twTaskd_ptr 非空
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 初始化成功
	 *         - \b ANOS_ERROR: 初始化失败(参数无效或任务已初始化)
	 * @note
	 *       - 使用 anos_tw_taskd_assert_float 检查任务是否已初始化,防止重复初始化.
	 *       - 若任务定义了初始化函数(m_tInitFun_ptr 非空),则调用该函数执行初始化逻辑.
	 *       - 错误信息通过 LOCAL_PRINTF 输出,包含任务名称,便于调试.
	 */
	static anos_err_t _tw_task_do_init(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r = ANOS_EOK;
		anos_tw_taskd_t *tmp_twTaskd_ptr = ANOS_NULL;

		if (f_tw_ptr == ANOS_NULL ||
			f_twTaskmd_ptr == ANOS_NULL ||
			f_twTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _tw_task_do_init Invalid!\n\r");
			return ANOS_ERROR;
		}
		tmp_twTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (anos_tw_taskd_assert_float(tmp_twTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: _tw_task_do_init : Tw Task Invalid Error! [%s]\n\r",
						 tmp_twTaskd_ptr->m_tName);
			return ANOS_ERROR;
		}

		if (tmp_twTaskd_ptr->m_tInitFun_ptr != ANOS_NULL)
		{
			f_twTaskmd_ptr->m_twTaskd_ptr->m_tInitFun_ptr(f_twTaskmd_ptr->m_twTaskd_ptr->m_thisTwTaskmd_ptr,
														  f_twTaskmd_ptr->m_twTaskd_ptr->m_tInitFunPara_ptr);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 执行时间轮任务逆初始化
	 * @details 逆初始化任务管理描述符指定的时间轮任务,检查时间轮和任务描述符的有效性,并在需要时调用任务的逆初始化函数.
	 *          若任务未初始化或参数无效,则返回错误.
	 *
	 * @param f_tw_ptr 时间轮对象指针,类型为 anos_time_wheel_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮对象
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符,且其 m_twTaskd_ptr 非空
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 逆初始化成功
	 *         - \b ANOS_ERROR: 逆初始化失败(参数无效或任务未初始化)
	 * @note
	 *       - 使用 anos_tw_taskd_assert_float 检查任务是否未初始化,防止重复逆初始化.
	 *       - 若任务定义了逆初始化函数(m_tDeinitFun_ptr 非空),则调用该函数执行资源释放逻辑.
	 *       - 错误信息通过 LOCAL_PRINTF 输出,包含任务名称,便于调试.
	 */
	static anos_err_t _tw_task_do_deinit(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r = ANOS_EOK;
		anos_tw_taskd_t *tmp_twTaskd_ptr = ANOS_NULL;

		if (f_tw_ptr == ANOS_NULL ||
			f_twTaskmd_ptr == ANOS_NULL ||
			f_twTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _tw_task_do_init Invalid!\n\r");
			return ANOS_ERROR;
		}
		tmp_twTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (anos_tw_taskd_assert_float(tmp_twTaskd_ptr) == ANOS_TRUE)
		{
			LOCAL_PRINTF("ERR: _tw_task_do_init : Tw Task Invalid Error! [%s]\n\r",
						 tmp_twTaskd_ptr->m_tName);
			return ANOS_ERROR;
		}

		if (f_twTaskmd_ptr->m_twTaskd_ptr->m_tDeinitFun_ptr != ANOS_NULL)
		{
			f_twTaskmd_ptr->m_twTaskd_ptr->m_tDeinitFun_ptr(f_twTaskmd_ptr->m_twTaskd_ptr->m_thisTwTaskmd_ptr,
															f_twTaskmd_ptr->m_twTaskd_ptr->m_tDeinitFunPara_ptr);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 将特定slot上的任务描述符降级到各自的下一个非零slot中
	 * @param f_tw_ptr 时间轮指针
	 * @return anos_err_t
	 * @note 每当主轮要进位时,找到要降级的slot的位置,将该slot上的任务描述符
	 * 		根据各自的 m_curSlotPos 降级到下一个非零的slot链表中
	 */
	static anos_err_t _tw_cascade(const anos_time_wheel_t *f_tw_ptr)
	{
		anos_tw_slot_pos_t tmpPos_arr;
		anos_list_t *slotNeedToCarry_ptr; // 找到的要进位的slot指针
		anos_tw_taskd_t *itTwTaskd_ptr;
		anos_tw_taskd_t *tmpCTwTaskd_ptr;
		anos_list_t *targetSlot_ptr;	// 计算完成后要加入的slot指针
		uint32_t tw_carry_flag = 0;		// 进位标志
		uint32_t whellLevelNeedToCarry; // 需要进位的轮级数(索引)
		uint32_t i;

		for (i = 0; i < (f_tw_ptr->m_subWheelMaxNum + 1); i++)
		{
			tmpPos_arr[i] = f_tw_ptr->m_curSlotPos[i];
		}

		if (tmpPos_arr[0] == (ANOS_TW_MAIN_WHEEL_SIZE - 1))
		{
			// 从数组的第 0 位开始加 1
			for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
			{
				// 0直接进位
				if (i == 0)
				{
					tw_carry_flag = 1;
					tmpPos_arr[0] = 0U; // 当前位清零
					continue;
				}
				// 其他级依次判断
				tmpPos_arr[i] += tw_carry_flag;
				if (tmpPos_arr[i] == ANOS_TW_SUB_WHEEL_SIZE)
				{
					tmpPos_arr[i] = 0U; // 当前位清零
					tw_carry_flag = 1;	// 如果该位溢出,则进行进位
				}
				else
				{
					tw_carry_flag = 0U;
					break;
				}
			}

			// 找出元素值发生改变且是最高下标的下标值
			for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
			{
				if (f_tw_ptr->m_curSlotPos[i] != tmpPos_arr[i])
				{
					// 更新下标
					whellLevelNeedToCarry = i;
				}
				else
				{
					break;
				}
			}

			// 找到第whellLevelNeedToCarry的辅轮,查看tmpPos_arr[whellLevelNeedToCarry]的slot链表
			slotNeedToCarry_ptr = &(f_tw_ptr->m_subWheel[whellLevelNeedToCarry - 1][tmpPos_arr[whellLevelNeedToCarry]]);

			anos_tw_taskd_list_foreach_entry_safe(slotNeedToCarry_ptr, itTwTaskd_ptr, tmpCTwTaskd_ptr)
			{
				// 判断是否是本圈任务
				for (i = (f_tw_ptr->m_subWheelMaxNum + 1 - 1); i > whellLevelNeedToCarry; i--)
				{
					if (tmpPos_arr[i] == itTwTaskd_ptr->m_slotPos[i])
					{
						continue;
					}
					else
					{
						break;
					}
				}

				if (i == whellLevelNeedToCarry) // 如果是本圈任务则降级
				{
					i = 1;
					anos_tw_taskd_list_del(slotNeedToCarry_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
					// 判断低位数值是否为0,为0则向更低级轮步进
					while (whellLevelNeedToCarry - i >= 0)
					{
						if (itTwTaskd_ptr->m_slotPos[whellLevelNeedToCarry - i] == 0 && (whellLevelNeedToCarry - i) != 0)
						{
							i++;
						}
						else
						{
							break;
						}
					}

					if (whellLevelNeedToCarry - i == 0) // 如果要加入主轮
					{
						if (itTwTaskd_ptr->m_tid == 0 && itTwTaskd_ptr->m_tInfo.m_runCnt == 69)
						{
							uint32_t a;
							a += 1;
						}
						targetSlot_ptr = &(f_tw_ptr->m_mainWheel[itTwTaskd_ptr->m_slotPos[0]]);
						anos_tw_taskd_list_add_tail(targetSlot_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
						itTwTaskd_ptr->m_thisCurSlot_ptr = targetSlot_ptr;
					}
					else // 要加入低级辅轮
					{
						if (itTwTaskd_ptr->m_tid == 0 && itTwTaskd_ptr->m_tInfo.m_runCnt == 69)
						{
							uint32_t a;
							a += 1;
						}
						targetSlot_ptr = &(f_tw_ptr->m_subWheel[whellLevelNeedToCarry - i - 1][itTwTaskd_ptr->m_slotPos[whellLevelNeedToCarry - i]]);
						anos_tw_taskd_list_add_tail(targetSlot_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
						itTwTaskd_ptr->m_thisCurSlot_ptr = targetSlot_ptr;
					}
				}
			}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 运行该slot链表中的所有任务
	 * @param f_tw_ptr 时间轮指针
	 * @param f_slotToRun_ptr 要运行的slot链表
	 * @return anos_err_t
	 * @note 根据传进来要运行的slot链表,执行该链表中的所有挂载的任务,任务运行完成后,单次执行则删除,周期执行则进行重新计算位置并插入
	 */
	static anos_err_t _tw_task_run(anos_time_wheel_t *const f_tw_ptr, anos_list_t *f_slotToRun_ptr)
	{
		anos_tw_taskd_t *itTwTaskd_ptr;
		anos_tw_taskd_t *tmpCTwTaskd_ptr;
		anos_tw_taskmd_t *itTwTaskmd_ptr;
		anos_tw_taskmd_t *tmpCTwTaskmd_ptr;
		anos_time_t taskEndTime;
		anos_tick_t tarTick;
		anos_list_t *slotToAdd_ptr; // 计算完成后要重入的插槽
		anos_err_t r;
		int32_t cmpResult;

		if (f_slotToRun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _tw_task_run:Run a Null Tw Slot!\n\r");
			return ANOS_ERROR;
		}

		anos_tw_taskd_list_foreach_entry_safe(f_slotToRun_ptr, itTwTaskd_ptr, tmpCTwTaskd_ptr)
		{
			if (itTwTaskd_ptr->m_tInfo.m_runCnt == 68)
			{
				uint32_t a;
				a = a + 1;
			}
			// 时间检查:正常情况下现在时间轮的时间和任务时间完全相同
			cmpResult = anos_tw_pos_cmp(f_tw_ptr, itTwTaskd_ptr->m_slotPos, f_tw_ptr->m_curSlotPos);
			if (cmpResult != 0) // = 0就正常运行了
			{
				if (cmpResult > 0) // 大于0则是错误情况(套圈不会大于1圈)
				{
					LOCAL_PRINTF("ERR: [TID:%d] _tw_task_run: Time Not Match Error!\n\r", itTwTaskd_ptr->m_tid);
					return ANOS_ERROR;
				}
				// 原本在不套圈的情况下此时主轮中的该slot中要运行的任务pos与时间轮的pos是相同的,
				// 但如果是套圈情形下,在主轮中的该slot中的任务可能就不一定是要现在运行的,而是等到任务的pos与时间轮的pos完全相同时才运行,这次忽略跳过
				// 这次就不运行了,合法套圈只允许taskd的pos小于时间轮的pos
				continue;
			}

			// 运行任务
			itTwTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_running;
			itTwTaskd_ptr->m_tInfo.m_start_time = anos_get_gtime_us();
			if (itTwTaskd_ptr->m_tSvcFun_ptr == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: Run Tw Task Svc Fun NULL!\n\r");
				return ANOS_ERROR;
			}

			(itTwTaskd_ptr->m_tSvcFun_ptr)(itTwTaskd_ptr->m_thisTwTaskmd_ptr, itTwTaskd_ptr->m_tSvcFunPara_ptr);
			taskEndTime = anos_get_gtime_us();
			itTwTaskd_ptr->m_tInfo.m_runtime = taskEndTime - (itTwTaskd_ptr->m_tInfo.m_start_time);
			itTwTaskd_ptr->m_tInfo.m_runCnt++;

			// 运行完毕,判断是单次执行任务还是周期任务
			if (itTwTaskd_ptr->m_tTimer.m_periodInTick == 0)
			{
				_tw_task_do_deinit(f_tw_ptr, itTwTaskd_ptr->m_thisTwTaskmd_ptr);
				anos_tw_taskd_list_del(f_slotToRun_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
				anos_tw_taskd_free(itTwTaskd_ptr);

				// 删除管理队列中对应的管理描述符
				anos_tw_taskmd_list_foreach_entry_safe(f_tw_ptr->m_twTaskmdManageList_ptr, itTwTaskmd_ptr, tmpCTwTaskmd_ptr)
				{
					if (itTwTaskmd_ptr->m_twTaskd_ptr == itTwTaskd_ptr)
					{
						anos_tw_taskmd_list_del(f_tw_ptr->m_twTaskmdManageList_ptr, &(itTwTaskmd_ptr->m_twTaskmdNode));
						anos_tw_taskmd_free(itTwTaskmd_ptr);
					}
				}
			}
			else // 周期任务,则算出要加入的slot位置和更新全局位置
			{
				tarTick = f_tw_ptr->m_twCurTick + itTwTaskd_ptr->m_tTimer.m_periodInTick;
				// 从该slot中删除
				anos_tw_taskd_list_del(f_slotToRun_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
				// 更新该任务描述符中的全局位置,以便降级调度
				r = anos_tw_tick_to_slot_accu(f_tw_ptr, tarTick, itTwTaskd_ptr->m_slotPos);
				if (r == ANOS_ERROR)
				{
					LOCAL_PRINTF("ERR: _tw_task_run: Tw_Taskd flush slotPos fail,m_tid:%d !\n\r", itTwTaskd_ptr->m_tid);
					return ANOS_ERROR;
				}
				// 从右向左检查pos,得到要加入的新位置
				slotToAdd_ptr = anos_tw_tick_to_slot_task_vs_ref(f_tw_ptr,
																 itTwTaskd_ptr->m_slotPos,
																 f_tw_ptr->m_curSlotPos);
				itTwTaskd_ptr->m_thisCurSlot_ptr = slotToAdd_ptr;
				anos_tw_taskd_list_add_tail(slotToAdd_ptr, &(itTwTaskd_ptr->m_twTaskdNode));
			}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务加入函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_twTaskmd_ptr 待加入时间轮任务管理描述符指针
	 * @return anos_err_t
	 * @note
	 */
	static anos_err_t _tw_task_add(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		anos_list_t *tw_add_curslot_ptr;
		anos_tick_t tarTick;
		anos_err_t r;

		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_add: Add a Null Tw Taskmd!\n\r");
			return ANOS_ERROR;
		}

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_add: Add a Null Tw Taskd!\n\r");
			return ANOS_ERROR;
		}

		// 这里要加入时间轮的任务描述符可能是第一次add(当前还未存在于时间轮中),也可能是reset(当前已经存在于时间轮中)
		if (f_twTaskmd_ptr->m_tCtrl != e_twtCtrl_waitAdd)
		{
			LOCAL_PRINTF("ERR:_tw_task_add: Add Tw Taskd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_float(tw_tmpTaskd_ptr) != ANOS_TRUE)
		{
			LOCAL_PRINTF("ERR:_tw_task_add: Add Tw Taskd Location Error!\n\r");
			return ANOS_ERROR;
		}

		//* 加入管理链表
		// 这里alloc出来的任务管理描述符是要加入到 f_tw_ptr->m_twTaskmdManageList_ptr 中的
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_tw_taskmd_alloc: Tw_Taskmd Run Out,add taskmdList fail !\n\r");
			return ANOS_ERROR;
		}
		tarTick = f_tw_ptr->m_twCurTick + tw_tmpTaskd_ptr->m_tTimer.m_execOffsetInTick;
		tw_tmpTaskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;
		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_none;
		tw_tmpTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_running;
		tw_tmpTaskd_ptr->m_tInfo.m_tLocation = e_twtLocation_tw;
		// 计算出任务描述符在当前加入时第一次要执行时所在的逻辑位置(全局位置)
		r = anos_tw_tick_to_slot_accu(f_tw_ptr, tarTick, tw_tmpTaskd_ptr->m_slotPos);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: anos_tw_tick_to_slot_accu: Tw_Taskd get slotPos fail !\n\r");
			return ANOS_ERROR;
		}
		anos_tw_taskmd_list_add_tail(f_tw_ptr->m_twTaskmdManageList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));

		//* 加入时间轮调度,注意!首次加入要根据现在时间轮时间确定加入位置
		// 从右向左检查pos,得到要加入的新位置
		tw_add_curslot_ptr = anos_tw_tick_to_slot_task_vs_ref(f_tw_ptr,
															  tw_tmpTaskd_ptr->m_slotPos,
															  f_tw_ptr->m_curSlotPos);

		tw_tmpTaskd_ptr->m_thisCurSlot_ptr = tw_add_curslot_ptr;
		anos_tw_taskd_list_add_tail(tw_add_curslot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务重入函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_twTaskmd_ptr 待加入时间轮任务管理描述符指针
	 * @return anos_err_t
	 * @note
	 */
	static anos_err_t _tw_task_readd(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		anos_list_t *tw_add_curslot_ptr;
		anos_tick_t tarTick;
		anos_err_t r;

		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_readd: Readd a Null Tw Taskmd!\n\r");
			return ANOS_ERROR;
		}

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_readd: ReAdd a Null Tw Taskd!\n\r");
			return ANOS_ERROR;
		}

		// reset(当前已经存在于时间轮中)
		if (f_twTaskmd_ptr->m_tCtrl != e_twtCtrl_waitReset)
		{
			LOCAL_PRINTF("ERR:_tw_task_readd: ReAdd Tw Taskd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskmd_find_taskd(tw_tmpTaskd_ptr) == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_readd: ReAdd Tw Taskd Location Error!\n\r");
			return ANOS_ERROR;
		}

		// 将任务描述符从所在slot链表中删除,并重新加入
		anos_tw_taskd_list_del(tw_tmpTaskd_ptr->m_thisCurSlot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));

		// 因为是readd,之前管理链表里已经存在了,不用再申请了
		//  tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		//  if (tw_tmpTaskmd_ptr == ANOS_NULL)
		//  {
		//  	LOCAL_PRINTF("ERR: anos_tw_taskmd_alloc: Tw_Taskmd Run Out,add taskmdList fail !\n\r");
		//  	return ANOS_ERROR;
		//  }
		tarTick = f_tw_ptr->m_twCurTick + tw_tmpTaskd_ptr->m_tTimer.m_execOffsetInTick;
		// tw_tmpTaskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;
		// tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_none;
		// tw_tmpTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_running;
		// tw_tmpTaskd_ptr->m_tInfo.m_tLocation = e_twtLocation_tw;
		// 计算出任务描述符在当前加入时第一次要执行时所在的逻辑位置(全局位置)
		r = anos_tw_tick_to_slot_accu(f_tw_ptr, tarTick, tw_tmpTaskd_ptr->m_slotPos);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:_tw_task_readd anos_tw_tick_to_slot_accu: Tw_Taskd get slotPos fail !\n\r");
			return ANOS_ERROR;
		}
		// anos_tw_taskmd_list_add_tail(f_tw_ptr->m_twTaskmdManageList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));

		//* 加入时间轮调度,注意!首次加入要根据现在时间轮时间确定加入位置
		// 从右向左检查pos,得到要加入的新位置
		tw_add_curslot_ptr = anos_tw_tick_to_slot_task_vs_ref(f_tw_ptr,
															  tw_tmpTaskd_ptr->m_slotPos,
															  f_tw_ptr->m_curSlotPos);
		tw_tmpTaskd_ptr->m_thisCurSlot_ptr = tw_add_curslot_ptr;
		// 重新加入
		anos_tw_taskd_list_add_tail(tw_add_curslot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务删除函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_twTaskmd_ptr 待删除时间轮任务管理描述符指针
	 * @return anos_err_t
	 * @note 在删除任务的同时也会释放本任务的管理描述符,注意一旦
	 * 		将任务描述符删除,必须重新Reg,使用新的用户任务管理描
	 * 		述符地址,旧任务管理描述符地址会过期
	 */
	static anos_err_t _tw_task_delete(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_itTaskmd_ptr;
		anos_tw_taskmd_t *tw_tmpCTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;

		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _tw_task_delete:Delete a Null Tw Taskd!\n\r");
			return ANOS_ERROR;
		}

		if (f_twTaskmd_ptr->m_tCtrl != e_twtCtrl_waitDelete)
		{
			LOCAL_PRINTF("ERR: _tw_task_delete:Delete Tw Taskd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (tw_tmpTaskd_ptr->m_tInfo.m_tLocation == e_twtLocation_pool)
		{
			LOCAL_PRINTF("ERR: _tw_task_delete:Delete Tw Taskd Location Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_float(tw_tmpTaskd_ptr) == ANOS_TRUE)
		{
			// 释放任务描述符
			anos_tw_taskd_free(tw_tmpTaskd_ptr);
			// 无需释放任务管理描述符,因为还未add,只是用户调了add,还未真正的add
		}
		else
		{
			anos_tw_taskmd_list_foreach_entry_safe(f_tw_ptr->m_twTaskmdManageList_ptr, tw_itTaskmd_ptr, tw_tmpCTaskmd_ptr)
			{
				if (tw_itTaskmd_ptr->m_twTaskd_ptr == tw_tmpTaskd_ptr)
				{
					// 找到任务在时间轮的插槽然后删除
					anos_tw_taskd_list_del(tw_tmpTaskd_ptr->m_thisCurSlot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));
					// 释放任务描述符
					anos_tw_taskd_free(tw_tmpTaskd_ptr);
					// 释放任务管理描述符
					anos_tw_taskmd_list_del(f_tw_ptr->m_twTaskmdManageList_ptr, &(tw_itTaskmd_ptr->m_twTaskmdNode));
					anos_tw_taskmd_free(tw_itTaskmd_ptr);
				}
			}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务挂起函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_twTaskmd_ptr 待挂起时间轮任务管理描述符指针
	 * @return anos_err_t
	 * @note 挂起后的任务会进入挂起队列
	 */
	static anos_err_t _tw_task_suspend(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_tw_taskd_t *tw_tmpTaskd_ptr;

		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_suspend:Suspend a Null Tw Taskd!\n\r");
			return ANOS_ERROR;
		}

		if (f_twTaskmd_ptr->m_tCtrl != e_twtCtrl_waitSuspend)
		{
			LOCAL_PRINTF("ERR:_tw_task_suspend:Suspend Tw Taskd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_suspend(tw_tmpTaskd_ptr) == ANOS_TRUE)
		{
			return ANOS_EOK; // 重复挂起为合法操作但是直接返回
		}

		// 找到tw_tmpTaskd_ptr所在哪一个轮子的哪一个slot链表中
		if (tw_tmpTaskd_ptr->m_thisCurSlot_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:_tw_task_suspend:this Tw Taskd's CurSlot_ptr is Null!\n\r");
			return ANOS_ERROR;
		}

		anos_tw_taskd_list_del(tw_tmpTaskd_ptr->m_thisCurSlot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));
		tw_tmpTaskd_ptr->m_tInfo.m_tLocation = e_twtLocation_suspend;
		tw_tmpTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_suspend;
		tw_tmpTaskd_ptr->m_thisCurSlot_ptr = f_tw_ptr->m_twTaskdListSuspend_ptr;
		anos_tw_taskd_list_add_tail(f_tw_ptr->m_twTaskdListSuspend_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮任务恢复函数
	 * @param f_tw_ptr 时间轮指针
	 * @param f_twTaskmd_ptr 待恢复时间轮任务管理描述符指针
	 * @return anos_err_t
	 * @note 恢复的任务会重新进入时间轮调度
	 */
	static anos_err_t _tw_task_resume(anos_time_wheel_t *const f_tw_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_tw_taskd_t *tmp_Taskd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		anos_list_t *tw_add_curslot_ptr;
		anos_err_t r;
		anos_tw_slot_pos_t lastPos;
		anos_tw_slot_pos_ptr_t lastPos_ptr;

		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _tw_task_resume:Resume a Null Tw Taskd!\n\r");
			return ANOS_ERROR;
		}

		if (f_twTaskmd_ptr->m_tCtrl != e_twtCtrl_waitResume)
		{
			LOCAL_PRINTF("ERR: _tw_task_resume:Resume Tw Taskmd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_tw(tw_tmpTaskd_ptr) == ANOS_TRUE)
		{
			return ANOS_EOK; // 正在调度的任务被恢复为合法操作但直接返回
		}

		if (anos_tw_taskd_assert_suspend(tw_tmpTaskd_ptr) == ANOS_FALSE || tw_tmpTaskd_ptr->m_thisCurSlot_ptr != f_tw_ptr->m_twTaskdListSuspend_ptr)
		{
			LOCAL_PRINTF("ERR: _tw_task_resume:Resume Tw Taskd Assert Error!\n\r");
			return ANOS_ERROR; // 既不是调度中任务也不是挂起任务则报错
		}

		tmp_Taskd_ptr = anos_tw_taskmd_find_taskd(tw_tmpTaskd_ptr);
		if (tmp_Taskd_ptr != tw_tmpTaskd_ptr)
		{
			LOCAL_PRINTF("ERR: _tw_task_resume:Can't Find That Taskd!\n\r");
			return ANOS_ERROR;
		}

		anos_tw_taskd_list_del(f_tw_ptr->m_twTaskdListSuspend_ptr, &(f_twTaskmd_ptr->m_twTaskmdNode));

		tw_tmpTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_running;
		tw_tmpTaskd_ptr->m_tInfo.m_tLocation = e_twtLocation_tw;

		// 计算出任务描述符在当前加入时第一次要执行时所在的逻辑位置(全局位置)
		r = anos_tw_tick_to_slot_accu(f_tw_ptr, f_tw_ptr->m_twCurTick + tw_tmpTaskd_ptr->m_tTimer.m_periodInTick, tw_tmpTaskd_ptr->m_slotPos);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: _tw_task_resume:Tw_Taskd get slotPos fail !\n\r");
			return ANOS_ERROR;
		}

		//* 加入时间轮调度
		tw_add_curslot_ptr = anos_tw_tick_to_slot_task_vs_ref(f_tw_ptr,
															  tw_tmpTaskd_ptr->m_slotPos,
															  f_tw_ptr->m_curSlotPos);
		tw_tmpTaskd_ptr->m_thisCurSlot_ptr = tw_add_curslot_ptr;
		anos_tw_taskd_list_add_tail(tw_add_curslot_ptr, &(tw_tmpTaskd_ptr->m_twTaskdNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 时间轮待处理及任务选择函数
	 * @param f_tw_ptr 时间轮指针
	 * @return anos_list_t * 返回值是一个插槽指针: r_slotRunning_ptr
	 * @note 首先处理待处理链表中的待处理任务,然后从主轮中选出本次调度要执行的slot链表
	 */
	static anos_list_t *anos_tw_task_scheduler(anos_time_wheel_t *const f_tw_ptr)
	{
		anos_list_t *r_slotRunning_ptr;
		anos_tw_taskd_t *r;

		anos_tw_taskmd_t *tw_itTaskmd_ptr;
		anos_tw_taskmd_t *tw_tmpCTaskmd_ptr;

		// 遍历待处理链表处理相应操作
		anos_tw_taskmd_list_foreach_entry_safe(f_tw_ptr->m_twTaskmdCtrlList_ptr, tw_itTaskmd_ptr, tw_tmpCTaskmd_ptr)
		{
			switch (tw_itTaskmd_ptr->m_tCtrl)
			{
			case e_twtCtrl_none:
			{
				LOCAL_PRINTF("CWR: anos_tw_task_scheduler:this Taskmd's ctrl type improper, TID[%d]\n\r", tw_itTaskmd_ptr->m_twTaskd_ptr->m_tid);
				break;
			}
			case e_twtCtrl_waitSuspend:
			{
				_tw_task_suspend(f_tw_ptr, tw_itTaskmd_ptr);
				break;
			}
			case e_twtCtrl_waitResume:
			{
				_tw_task_resume(f_tw_ptr, tw_itTaskmd_ptr);
				break;
			}
			case e_twtCtrl_waitDelete:
			{
				_tw_task_do_deinit(f_tw_ptr, tw_itTaskmd_ptr);
				_tw_task_delete(f_tw_ptr, tw_itTaskmd_ptr);
				break;
			}
			case e_twtCtrl_waitAdd:
			{
				_tw_task_do_init(f_tw_ptr, tw_itTaskmd_ptr);
				_tw_task_add(f_tw_ptr, tw_itTaskmd_ptr);
				break;
			}
			case e_twtCtrl_waitReset:
			{
				_tw_task_readd(f_tw_ptr, tw_itTaskmd_ptr);
				break;
			}
			default:
			{
				// None
				break;
			}
			}
			anos_tw_taskmd_list_del(f_tw_ptr->m_twTaskmdCtrlList_ptr, &(tw_itTaskmd_ptr->m_twTaskmdNode));
			anos_tw_taskmd_free(tw_itTaskmd_ptr); // 这里free的是用户调用增删挂起恢复操作接口里alloc的任务管理描述符指针
		}

		// 根据当前中断所获得的tick给出主轮中要运行的slot链表的头指针
		r_slotRunning_ptr = anos_tw_get_cur_slot(f_tw_ptr);
		// r = anos_tw_taskd_list_entry(r_slotRunning_ptr);

		return r_slotRunning_ptr;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS时间轮和定时任务初始化
	 * @return anos_err_t
	 * @note 由于用到了scutimer相关参数所以要在 XBSP_ScuTimer_Init 后初始化
	 */
	anos_err_t ANOS_Tw_Task_Init(void)
	{
		uint32_t ix;
		uint32_t jx;
		anos_tw_taskd_t *tmpTwTaskd_ptr;
		uint8_t *tmpAddrU8_ptr;
		anos_tw_taskmd_t *tmpTwTaskmd_ptr;

		ANOS_DASSERT(sizeof(anos_tw_taskd_t) < ANOS_TW_TASKD_PER_SIZE,
					 "ERR: TW TASKD Size is too Large !\n\r", ANOS_EASSERT); // 要求任务描述符不能超过其存放内存大小
		ANOS_DASSERT(sizeof(anos_tw_taskmd_t) < ANOS_TW_TASKMD_PER_SIZE,
					 "ERR: TW TASKMD Size is too Large !\n\r", ANOS_EASSERT); // 要求任务管理描述符不能超过其存放内存大小

		//* 时间轮初始化
		g_anos_sysTW_ptr = &g_anos_sysTW;
		g_anos_sysTW.m_twCurTick = 0;
		g_anos_sysTW.m_twLastTick = 0;
		g_anos_sysTW.m_curSlot_ptr = ANOS_NULL;
		g_anos_sysTW.m_twTimePerTickInUs = anos_ktime_val_to_us(anos_ktime_tick_to_val(1));

		// 强制将const值赋值
		uint32_t *tmp32_ptr;
		uint64_t *tmp64_ptr;

		tmp32_ptr = &(g_anos_sysTW.m_subWheelMaxNum);
		*tmp32_ptr = ANOS_TW_SUB_WHEEL_MAXNUM;

		tmp32_ptr = &(g_anos_sysTW.m_mainWheelSize);
		*tmp32_ptr = ANOS_TW_MAIN_WHEEL_SIZE;

		tmp32_ptr = &(g_anos_sysTW.m_subWheelSize);
		*tmp32_ptr = ANOS_TW_SUB_WHEEL_SIZE;

		tmp32_ptr = &(g_anos_sysTW.m_mainWheelPow);
		*tmp32_ptr = ANOS_TW_MAIN_WHEEL_SIZE_POW;

		tmp32_ptr = &(g_anos_sysTW.m_subWheelPow);
		*tmp32_ptr = ANOS_TW_SUB_WHEEL_SIZE_POW;

		// 初始化每级时间轮的slot是多少个tick
		tmp64_ptr = &(g_anos_sysTW.m_slotsTickSize);
		for (ix = 0; ix < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); ix++)
		{
			if (ix == 0)
			{
				*(tmp64_ptr) = 1;
			}
			else if (ix == 1)
			{
				*(tmp64_ptr + 1) = ANOS_TW_MAIN_WHEEL_SIZE;
			}
			else
			{
				*(tmp64_ptr + ix) = *(tmp64_ptr + ix - 1) * (anos_tick_t)ANOS_TW_SUB_WHEEL_SIZE;
			}
		}

		// 初始化最大 Tick 掩码
		tmp64_ptr = &(g_anos_sysTW.m_maxTickMask);
		*tmp64_ptr = ((anos_tick_t)1 << (g_anos_sysTW.m_mainWheelPow + g_anos_sysTW.m_subWheelMaxNum * g_anos_sysTW.m_subWheelPow));

		// 初始化slot插槽节点
		for (ix = 0; ix < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); ix++)
		{
			// 初始化主轮每个插槽,即初始化链表头
			if (ix == 0)
			{
				for (jx = 0; jx < ANOS_TW_MAIN_WHEEL_SIZE; jx++)
				{
					anos_list_init(&(g_anos_sysTW.m_mainWheel[jx]));
				}
			}
			else
			{
				// 初始化各级子轮每个插槽,即初始化链表头
				for (jx = 0; jx < ANOS_TW_SUB_WHEEL_SIZE; jx++)
				{
					anos_list_init(&(g_anos_sysTW.m_subWheel[ix - 1][jx]));
				}
			}
		}

		// 任务队列链表头初始化
		g_anos_sysTW.m_twTaskdListSuspend_ptr = &g_anos_sysTW.m_twTaskdListSuspend;
		anos_list_init(g_anos_sysTW.m_twTaskdListSuspend_ptr);
		g_anos_sysTW.m_twTaskmdCtrlList_ptr = &g_anos_sysTW.m_twTaskmdCtrlList;
		anos_list_init(g_anos_sysTW.m_twTaskmdCtrlList_ptr);
		g_anos_sysTW.m_twTaskmdManageList_ptr = &g_anos_sysTW.m_twTaskmdManageList;
		anos_list_init(g_anos_sysTW.m_twTaskmdManageList_ptr);

		//* 任务描述符内存池初始化
		fg_anos_twTaskdListPool_ptr = &fg_anos_twTaskdListPool;
		fg_anos_twTaskmdListPool_ptr = &fg_anos_twTaskmdListPool;
		anos_list_init(fg_anos_twTaskdListPool_ptr);
		anos_list_init(fg_anos_twTaskmdListPool_ptr);
		if (g_anosTwTaskd_mpd.m_baseAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Init: g_anosTwTaskd_mpd.m_baseAddr Error\n\r");
			return ANOS_ERROR;
		}
		memset((void *)g_anosTwTaskd_mpd.m_baseAddr, 0, ANOS_TW_TASKD_BUFFER_SIZE);
		tmpAddrU8_ptr = (uint8_t *)g_anosTwTaskd_mpd.m_baseAddr;
		for (ix = 0; ix < ANOS_TW_TASKD_MAXNUM; ix++)
		{
			tmpTwTaskd_ptr = (anos_tw_taskd_t *)tmpAddrU8_ptr;
			ANOS_LIST_INIT_NODE(&(tmpTwTaskd_ptr->m_twTaskdNode));
			tmpTwTaskd_ptr->m_tid = ix;
			tmpTwTaskd_ptr->m_tInfo.m_tLocation = e_twtLocation_pool;
			tmpTwTaskd_ptr->m_tInfo.m_tStatus = e_twtStatus_float; // 不应该是e_twtStatus_pool吗？
			anos_tw_taskd_list_add_tail(fg_anos_twTaskdListPool_ptr, &(tmpTwTaskd_ptr->m_twTaskdNode));
			tmpTwTaskd_ptr->m_tInitFun_ptr = ANOS_NULL;
			tmpTwTaskd_ptr->m_tInitFunPara_ptr = ANOS_NULL;
			tmpTwTaskd_ptr->m_tDeinitFun_ptr = ANOS_NULL;
			tmpTwTaskd_ptr->m_tDeinitFunPara_ptr = ANOS_NULL;
			tmpAddrU8_ptr += ANOS_TW_TASKD_PER_SIZE;
		}

		if (anos_tw_taskd_list_count(fg_anos_twTaskdListPool_ptr) != ANOS_TW_TASKD_MAXNUM)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Init: Taskd Pool Error\n\r");
			return ANOS_ERROR;
		}

		LOCAL_PRINTF("INF: ANOS_Tw_Task_Init OK!\n\r");

		//* 任务管理描述符内存池初始化
		if (g_anosTwTaskmd_mpd.m_baseAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_TaskManage_Init: g_anosTwTaskmd_mpd.m_baseAddr Error\n\r");
			return ANOS_ERROR;
		}
		memset((void *)g_anosTwTaskmd_mpd.m_baseAddr, 0, ANOS_TW_TASKMD_BUFFER_SIZE);
		tmpAddrU8_ptr = (uint8_t *)g_anosTwTaskmd_mpd.m_baseAddr;
		for (ix = 0; ix < ANOS_TW_TASKMD_MAXNUM; ix++)
		{
			tmpTwTaskmd_ptr = (anos_tw_taskmd_t *)tmpAddrU8_ptr;
			ANOS_LIST_INIT_NODE(&(tmpTwTaskmd_ptr->m_twTaskmdNode));
			anos_tw_taskd_list_add_tail(fg_anos_twTaskmdListPool_ptr, &(tmpTwTaskmd_ptr->m_twTaskmdNode));
			tmpAddrU8_ptr += ANOS_TW_TASKMD_PER_SIZE;
		}
		if (anos_tw_taskd_list_count(fg_anos_twTaskmdListPool_ptr) != ANOS_TW_TASKMD_MAXNUM)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_TaskManage_Init: TwTaskManaged Pool Error\n\r");
			return ANOS_ERROR;
		}

		//* 申请释放测试
		// for (ix = 0; ix < ANOS_TW_TASKD_MAXNUM; ix++)
		// {
		// 	tmpTwTaskd_ptr = anos_tw_taskd_alloc();
		// 	if (tmpTwTaskd_ptr->m_tid != ix)
		// 	{
		// 		LOCAL_PRINTF("ERR: TwTaskd Alloc Test Error!\n\r");
		// 		return ANOS_ERROR;
		// 	}
		// 	anos_tw_taskd_free(tmpTwTaskd_ptr);
		// }
		// if (anos_tw_taskd_list_count(fg_anos_twTaskdListPool_ptr) != ANOS_TW_TASKD_MAXNUM)
		// {
		// 	LOCAL_PRINTF("ERR: TwTaskd Free Test Error!\n\r");
		// 	return ANOS_ERROR;
		// }

		LOCAL_PRINTF("INF: ANOS_Tw_TaskManage_Init OK!\n\r");
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS 注册时间轮任务
	 * @param f_taskName 任务名称(非唯一,仅用于调试,最大长度由 ANOS_TW_TASK_NAME_MAXLEN 定义)
	 * @param f_taskServiceFun_ptr 时间轮任务服务函数指针,定义任务核心逻辑
	 * @param f_task_fun_param_ptr 时间轮任务服务函数参数指针
	 * @param f_execOffsetInTick 时间轮任务执行偏移时间(以ticks为单位),从任务加入时刻起计算,首次执行的等待时间
	 * @param f_periodInTick 时间轮任务执行周期(以ticks为单位),定义任务重复执行的间隔
	 * @param f_tInitFun_ptr 时间轮任务初始化函数指针,用于任务初始化逻辑
	 * @param f_tInitFunPara_ptr 时间轮任务初始化函数参数指针
	 * @param f_tDeinitFun_ptr 时间轮任务逆初始化函数指针,用于资源释放
	 * @param f_tDeinitFunPara_ptr 时间轮任务逆初始化函数参数指针
	 * @return anos_tw_taskmd_t* 指向待注册任务描述符的任务管理描述符指针
	 * @note 无临界区保护
	 */
	anos_tw_taskmd_t *ANOS_Tw_Task_Reg(uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
									   anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
									   void *f_task_fun_param_ptr,
									   anos_tick_t f_execOffsetInTick,
									   anos_tick_t f_periodInTick,
									   anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
									   void *f_tInitFunPara_ptr,
									   anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
									   void *f_tDeinitFunPara_ptr)
	{
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		anos_tw_taskmd_t *r_tw_taskmd_ptr;
		uint32_t ix = 0;

		ANOS_DASSERT(f_taskServiceFun_ptr != ANOS_NULL, "ERR: ANOS_Tw_Task_Reg:No Tw_Task Service Func\n\r", ANOS_NULL);

		tw_tmpTaskd_ptr = anos_tw_taskd_alloc();
		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Reg:Tw_Taskd Alloc Error in Reg\n\r");
			return ANOS_NULL;
		}

		// 任务名称可以重复,因为在初始化任务描述符内存池时,每个描述符的tid都是唯一的
		for (ix = 0; ix < ANOS_TW_TASK_NAME_MAXLEN; ix++)
		{
			if (ix == ANOS_TW_TASK_NAME_MAXLEN - 1 || f_taskName[ix] == '\0')
			{
				tw_tmpTaskd_ptr->m_tName[ix] = '\0';
			}
			else
			{
				tw_tmpTaskd_ptr->m_tName[ix] = f_taskName[ix];
			}
		}

		tw_tmpTaskd_ptr->m_tTimer.m_execOffsetInTick = f_execOffsetInTick;
		// 用户不允许注册一个周期任务的周期大于等于时间轮最大tick
		if (f_periodInTick >= (g_anos_sysTW_ptr->m_maxTickMask))
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reg: f_periodInTick Overflow\n\r");
			return ANOS_NULL;
		}
		if (f_execOffsetInTick >= (g_anos_sysTW_ptr->m_maxTickMask))
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reg: f_execOffsetInTick Overflow\n\r");
			return ANOS_NULL;
		}

		tw_tmpTaskd_ptr->m_tTimer.m_periodInTick = f_periodInTick;
		tw_tmpTaskd_ptr->m_tSvcFunPara_ptr = f_task_fun_param_ptr;
		tw_tmpTaskd_ptr->m_tSvcFun_ptr = f_taskServiceFun_ptr;
		tw_tmpTaskd_ptr->m_tInitFun_ptr = f_tInitFun_ptr;
		tw_tmpTaskd_ptr->m_tInitFunPara_ptr = f_tInitFunPara_ptr;
		tw_tmpTaskd_ptr->m_tDeinitFun_ptr = f_tDeinitFun_ptr;
		tw_tmpTaskd_ptr->m_tDeinitFunPara_ptr = f_tDeinitFunPara_ptr;

		// 申请用户所拿的任务管理描述符指针,至此用户的增删挂起恢复操作,都通过这个任务管理描述符指针来操作
		r_tw_taskmd_ptr = anos_tw_taskmd_alloc();
		if (r_tw_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reg: Tw_Taskmd Run Out!\n\r");
			return ANOS_NULL;
		}

		// 任务描述符指针回指用户所拿的任务管理描述符指针,以便在服务函数中删除挂起恢复自己
		tw_tmpTaskd_ptr->m_thisTwTaskmd_ptr = r_tw_taskmd_ptr;
		r_tw_taskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;

		return r_tw_taskmd_ptr;
	}

	/**
	 * @brief ANOS 注册时间轮任务
	 * @param f_taskName 任务名称(非唯一,仅用于调试,最大长度由 ANOS_TW_TASK_NAME_MAXLEN 定义)
	 * @param f_taskServiceFun_ptr 时间轮任务服务函数指针,定义任务核心逻辑
	 * @param f_task_fun_param_ptr 时间轮任务服务函数参数指针
	 * @param f_execOffsetInTick 时间轮任务执行偏移时间(以ticks为单位),从任务加入时刻起计算,首次执行的等待时间
	 * @param f_periodInTick 时间轮任务执行周期(以ticks为单位),定义任务重复执行的间隔
	 * @param f_tInitFun_ptr 时间轮任务初始化函数指针,用于任务初始化逻辑
	 * @param f_tInitFunPara_ptr 时间轮任务初始化函数参数指针
	 * @param f_tDeinitFun_ptr 时间轮任务逆初始化函数指针,用于资源释放
	 * @param f_tDeinitFunPara_ptr 时间轮任务逆初始化函数参数指针
	 * @return anos_tw_taskmd_t* 指向待注册任务描述符的任务管理描述符指针
	 * @note 带有临界区保护,确保线程安全
	 */
	anos_tw_taskmd_t *ANOS_Tw_Task_Reg_ItMask(uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
											  anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
											  void *f_task_fun_param_ptr,
											  anos_tick_t f_execOffsetInTick,
											  anos_tick_t f_periodInTick,
											  anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
											  void *f_tInitFunPara_ptr,
											  anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
											  void *f_tDeinitFunPara_ptr)
	{
		anos_tw_taskmd_t *r_tw_taskmd_ptr;

		_creat_irqstatus();
		_save_irqstatus();
		r_tw_taskmd_ptr = ANOS_Tw_Task_Reg(f_taskName,
										   f_taskServiceFun_ptr,
										   f_task_fun_param_ptr,
										   f_execOffsetInTick,
										   f_periodInTick,
										   f_tInitFun_ptr,
										   f_tInitFunPara_ptr,
										   f_tDeinitFun_ptr,
										   f_tDeinitFunPara_ptr);
		_restore_irqstatus();
		return r_tw_taskmd_ptr;
	}

	/**
	 * @brief ANOS任务加入函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 中断调用,进行任务的添加(只是添加到待处理任务链表中)(It En)
	 */
	anos_err_t ANOS_Tw_Task_Add(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;

		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Add:Add an Empty Tw_Taskmd!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Add:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}
		tw_tmpTaskmd_ptr->m_twTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;
		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_waitAdd;
		anos_tw_taskmd_list_add_tail(g_anos_sysTW_ptr->m_twTaskmdCtrlList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));
		// 记录操作状态
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_waitAdd;
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务加入函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 用户调用,进行任务的添加(只是添加到待处理任务链表中)(It Mask)
	 */
	anos_err_t ANOS_Tw_Task_Add_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_err_t r;
		_creat_irqstatus();
		_save_irqstatus();
		r = ANOS_Tw_Task_Add(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Add_ItMask: Add Task Error [ItMask]\n\r");
			_restore_irqstatus();
			return ANOS_ERROR;
		}

		_restore_irqstatus();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务删除函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 中断调用,进行任务的删除(只是添加到待处理任务链表中)(It En).
	 * 		.//! 注意:用户的 taskmd 也会被释放(但不在此函数,而是调度到任务删除后再释放)
	 */
	anos_err_t ANOS_Tw_Task_Del(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;

		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Del:passed an Empty Taskmd!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Del:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tw_tmpTaskmd_ptr->m_twTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;
		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_waitDelete;
		anos_tw_taskmd_list_add_tail(g_anos_sysTW_ptr->m_twTaskmdCtrlList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));
		// 记录操作状态
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_waitDelete;
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务删除函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 用户调用,进行任务的删除(只是添加到待处理任务链表中)(It Mask)
	 * 		.//! 注意:用户的 taskmd 也会被释放(但不在此函数,而是调度到任务删除后再释放)
	 */
	anos_err_t ANOS_Tw_Task_Del_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_err_t r;

		_creat_irqstatus();
		_save_irqstatus();
		r = ANOS_Tw_Task_Del(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Del_ItMask:Delete Task Error [ItMask]\n\r");
			_restore_irqstatus();
			return ANOS_ERROR;
		}

		_restore_irqstatus();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务挂起函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 中断调用,进行任务的挂起(只是添加到待处理任务链表中)(It En)
	 */
	anos_err_t ANOS_Tw_Task_Suspend(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Suspend:Suspend a Null Tw_Task!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_suspend(tw_tmpTaskd_ptr) == ANOS_TRUE)
		{
			if (anos_tw_taskd_find_suspend(tw_tmpTaskd_ptr) != ANOS_NULL)
			{
				return ANOS_EOK; // 如果此任务本来就是挂起的则不操作
			}
			else
			{
				LOCAL_PRINTF("ERR: ANOS_Tw_Task_Suspend:Resuspend But NO Such Tw_Taskd In Suspend List!\n\r");
				return ANOS_ERROR; // 本来就是挂起任务却在挂起队列中找不到
			}
		}
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Suspend:alloc Tw_taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_waitSuspend;
		tw_tmpTaskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;
		anos_tw_taskmd_list_add_tail(g_anos_sysTW_ptr->m_twTaskmdCtrlList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));
		// 记录操作状态
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_waitSuspend;
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务挂起函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 用户调用,进行任务的挂起(只是添加到待处理任务链表中)(It Mask)
	 */
	anos_err_t ANOS_Tw_Task_Suspend_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_err_t r;

		_creat_irqstatus();
		_save_irqstatus();
		r = ANOS_Tw_Task_Suspend(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Suspend_ItMask:Suspend Tw_Task Error [ItMask]\n\r");
			_restore_irqstatus();
			return ANOS_ERROR;
		}

		_restore_irqstatus();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务恢复函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 中断调用,进行挂起任务的恢复(只是添加到待处理任务链表中)(It En)
	 */
	anos_err_t ANOS_Tw_Task_Resume(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		if (f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Resume: Resume a Null Tw_Taskmd!\n\r");
			return ANOS_ERROR;
		}

		if (anos_tw_taskd_assert_tw(tw_tmpTaskd_ptr) == ANOS_TRUE)
		{
			// 用户恢复正在调度的任务视为合法操作,但直接返回
			return ANOS_EOK;
		}

		if (anos_tw_taskd_assert_suspend(tw_tmpTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Resume:Resume a unsuspend Tw_Task!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Resume:alloc Tw_taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tw_tmpTaskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;
		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_waitResume;
		anos_tw_taskmd_list_add_tail(g_anos_sysTW_ptr->m_twTaskmdCtrlList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));
		// 记录操作状态
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_waitResume;
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务恢复函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 用户调用,进行挂起任务的恢复(只是添加到待处理任务链表中)(It Mask)
	 */
	anos_err_t ANOS_Tw_Task_Resume_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr)
	{
		anos_err_t r;

		_creat_irqstatus();
		_save_irqstatus();
		r = ANOS_Tw_Task_Resume(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Resume_ItMask:Resume Tw_Task Error [ItMask]\n\r");
			_restore_irqstatus();
			return ANOS_ERROR;
		}

		_restore_irqstatus();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务重置函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 中断调用,进行任务重置操作,对于周期定时器来说就是重置定时周期,对于单次定时器来说就是刷新定时器,(It En)
	 */
	anos_err_t ANOS_Tw_Task_Reset(anos_tw_taskmd_t *const f_twTaskmd_ptr,
								  anos_time_t f_execOffsetInTick,
								  anos_time_t f_periodInTick)
	{
		anos_tw_taskmd_t *tw_tmpTaskmd_ptr;
		anos_tw_taskd_t *tw_tmpTaskd_ptr;
		tw_tmpTaskd_ptr = f_twTaskmd_ptr->m_twTaskd_ptr;

		// 查找要重置的任务是否已经注册
		if (f_twTaskmd_ptr == ANOS_NULL || tw_tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Reset: Reset a Null Tw_Taskmd!\n\r");
			return ANOS_ERROR;
		}
		// 到这里是已经注册,但还有两种可能:第一种是已经注册并add到时间轮里了,然后调用这个reset.第二种是还没add到时间轮里呢,即在用户调add后,还没到下一个调度时间,就又已经调了这个reset

		if (anos_tw_taskmd_find_taskd(f_twTaskmd_ptr->m_twTaskd_ptr) == ANOS_NULL)
		{
			// 在这里查可能是删除了,因为删除了tw_tmpTaskd_ptr并非是空指针,只是这个指针所指的描述符已经在时间轮描述符内存池了
			// 之所以在管理链表查找不到,是因为已经删除了,通过判断位置即可知道
			if (e_twtLocation_pool == f_twTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_tLocation)
			{
				LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reset:The taskd has been deleted,reset fail.\n\r");
				return ANOS_ERROR;
			}
			// 查看是否已经在管理链表中,有可能在第一次该定时器描述符还没真正add前,就用调用了这个reset,所以会出现在管理链表查不到,这个时候定时器都没add呢,即没开始倒计时呢,reset就忽略即可
			else if (e_twtLocation_float == f_twTaskmd_ptr->m_twTaskd_ptr->m_tInfo.m_tLocation)
			{
				return ANOS_EOK;
			}
			else
			{
				LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reset:The taskd to be reset does not exist.\n\r");
				return ANOS_ERROR;
			}
		}
		// 先删除任务,但是只能在调度器阶段删除

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tw_tmpTaskmd_ptr = anos_tw_taskmd_alloc();
		if (tw_tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reset:alloc Tw_taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		// 重新修改任务描述符中有关时间的参数
		tw_tmpTaskd_ptr->m_tTimer.m_execOffsetInTick = f_execOffsetInTick;
		tw_tmpTaskd_ptr->m_tTimer.m_periodInTick = f_periodInTick;
		tw_tmpTaskmd_ptr->m_twTaskd_ptr = tw_tmpTaskd_ptr;
		tw_tmpTaskmd_ptr->m_tCtrl = e_twtCtrl_waitReset;
		anos_tw_taskmd_list_add_tail(g_anos_sysTW_ptr->m_twTaskmdCtrlList_ptr, &(tw_tmpTaskmd_ptr->m_twTaskmdNode));
		// 记录操作状态
		f_twTaskmd_ptr->m_tCtrl = e_twtCtrl_waitReset;
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务重置函数
	 * @param f_twTaskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note 用户调用,进行挂起任务的恢复(只是添加到待处理任务链表中)(It Mask)
	 */
	anos_err_t ANOS_Tw_Task_Reset_ItMask(anos_tw_taskmd_t *const f_twTaskmd_ptr,
										 anos_time_t f_execOffsetInTick,
										 anos_time_t f_periodInTick)
	{
		anos_err_t r;

		_creat_irqstatus();
		_save_irqstatus();
		r = ANOS_Tw_Task_Reset(f_twTaskmd_ptr, f_execOffsetInTick, f_periodInTick);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Tw_Task_Reset_ItMask:Reset Tw_Task Error [ItMask]\n\r");
			_restore_irqstatus();
			return ANOS_ERROR;
		}

		_restore_irqstatus();
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS任务调度函数
	 * @param f_tw_ptr 时间轮指针
	 * @return anos_err_t
	 * @note 调度流程:时间轮获取当前tick->判断curtick与lasttick是否合法->更新时间轮的position->进行待处理任务和选出本次调度要执行的slot链表->执行任务->辅轮加载即任务降级
	 */
	anos_err_t ANOS_Tw_Task_Dispatch(anos_time_wheel_t *const f_tw_ptr)
	{
		anos_list_t *nextRun_List_ptr;
		// anos_tw_taskd_t *nextRun_ptr;
		anos_err_t r;

		//* Tick 获取和断言
		f_tw_ptr->m_twCurTick = anos_get_ktick();

		if ((f_tw_ptr->m_twLastTick != f_tw_ptr->m_twCurTick - 1) && (f_tw_ptr->m_twLastTick != 0))
		{
			LOCAL_PRINTF("ERR: Tw_Task_Dispatch Tick Assert Error!\n\r");
			return ANOS_ERROR;
		}
		f_tw_ptr->m_twLastTick = f_tw_ptr->m_twCurTick;
		// 将获得的tick转换成逻辑上的坐标即一维数组,这个就相当于当前在哪一个轮子中的哪一个slot,这个一维数组的作用是用来判断辅轮加载即降级用的
		r = anos_tw_tick_to_slot_accu(f_tw_ptr, f_tw_ptr->m_twCurTick, f_tw_ptr->m_curSlotPos);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: ANOS_Tw_Task_Dispatch: time_wheel get slotPos fail !\n\r");
			return ANOS_ERROR;
		}

		//* 本次要执行的slot链表头
		nextRun_List_ptr = anos_tw_task_scheduler(f_tw_ptr);

		//* 运行任务以及重入,执行任务和执行完后重新加入时间轮
		_tw_task_run(f_tw_ptr, nextRun_List_ptr);

		//* 辅轮加载即降级原理:只需判断一维数组的第一个元素即主轮的数值,主轮要进位时,去找到最高级发生变化的slot,
		// 去这链表里找每个结点,每个节点会存有他们加入时间轮时的逻辑一维数组,根据他们所存的一维数组,去加到各自的slot中
		_tw_cascade(f_tw_ptr);

		return ANOS_EOK;
	}

	/**
	 * @brief 任务完整信息输出
	 * @param f_tw_taskd_ptr 待输出信息任务指针
	 */
	void ANOS_Tw_Task_Full_Info_Dump(const anos_tw_taskd_t *const f_tw_taskd_ptr)
	{
		uint32_t i;
		LOCAL_PRINTF("| TwtaskName | tid |           m_slotPos           | runCnt | runtime | start_time | task_Location | taskStatus\n\r");
		LOCAL_PRINTF("%-15s ", f_tw_taskd_ptr->m_tName);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_tw_taskd_ptr->m_tid);
		// LOCAL_PRINTF("%d %d %d %d %d %d %d %d ", (uint32_t)f_tw_taskd_ptr->m_slotPos[0], (uint32_t)f_tw_taskd_ptr->m_slotPos[1], (uint32_t)f_tw_taskd_ptr->m_slotPos[2], (uint32_t)f_tw_taskd_ptr->m_slotPos[3], (uint32_t)f_tw_taskd_ptr->m_slotPos[4], (uint32_t)f_tw_taskd_ptr->m_slotPos[5], (uint32_t)f_tw_taskd_ptr->m_slotPos[6], (uint32_t)f_tw_taskd_ptr->m_slotPos[7]);
		LOCAL_PRINTF("[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%-2d ", (uint32_t)f_tw_taskd_ptr->m_slotPos[i]);
		}
		LOCAL_PRINTF("]");

		LOCAL_PRINTF("%-10d ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_runCnt);
		LOCAL_PRINTF("%-10d(us) ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_runtime);
		LOCAL_PRINTF("%-10d(us) ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_start_time);
		LOCAL_PRINTF("%-15d ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_tLocation);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_tStatus);
		LOCAL_PRINTF("\n\r");
	}

	/**
	 * @brief 任务简单信息输出
	 * @param f_tw_taskd_ptr 待输出信息任务指针
	 */
	void ANOS_Tw_Task_Sample_Info_Print(const anos_tw_taskd_t *const f_tw_taskd_ptr)
	{
		uint32_t i;
		LOCAL_PRINTF("| taskName | tid |           m_slotPos           | runCnt \n\r");
		LOCAL_PRINTF("%-10s ", f_tw_taskd_ptr->m_tName);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_tw_taskd_ptr->m_tid);
		LOCAL_PRINTF("[");
		for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		{
			LOCAL_PRINTF("%d ", (uint32_t)f_tw_taskd_ptr->m_slotPos[i]);
		}
		LOCAL_PRINTF("]");

		LOCAL_PRINTF("%-10d ", (uint32_t)f_tw_taskd_ptr->m_tInfo.m_runCnt);

		LOCAL_PRINTF("\n\r");
	}

	/**
	 * @brief 挂起链表任务描述符简单信息输出
	 */
	void ANOS_Tw_Task_SuspendList_Info_Print(void)
	{
		anos_tw_taskd_t *itTwTaskd_ptr;
		anos_tw_taskd_t *tmpCTwTaskd_ptr;
		LOCAL_PRINTF("twTaskdListSuspendList:--->\n\r");
		anos_tw_taskd_list_foreach_entry_safe(g_anos_sysTW_ptr->m_twTaskdListSuspend_ptr, itTwTaskd_ptr, tmpCTwTaskd_ptr)
		{
			// LOCAL_PRINTF("                        |");
			ANOS_Tw_Task_Sample_Info_Print(itTwTaskd_ptr);
		}

		LOCAL_PRINTF("\n\r");
	}

	/**
	 * @brief 管理链表任务管理描述符简单信息输出
	 */
	void ANOS_Tw_Task_ManageList_Info_Print(void)
	{
		anos_tw_taskmd_t *itTwTaskmd_ptr;
		anos_tw_taskmd_t *tmpCTwTaskmd_ptr;
		LOCAL_PRINTF("twTaskmdListManageList:-------->\n\r");
		anos_tw_taskmd_list_foreach_entry_safe(g_anos_sysTW_ptr->m_twTaskmdManageList_ptr, itTwTaskmd_ptr, tmpCTwTaskmd_ptr)
		{
			// LOCAL_PRINTF("                        |");
			ANOS_Tw_Task_Sample_Info_Print(itTwTaskmd_ptr->m_twTaskd_ptr);
		}

		LOCAL_PRINTF("\n\r");
	}

	/**
	 * @brief 挂起链表 管理链表 存有任务节点的slot链表简单信息输出
	 */
	void ANOS_Tw_TaskList_Info_Print(void)
	{
		anos_tw_taskd_t *itTwTaskd_ptr;
		anos_tw_taskd_t *tmpCTwTaskd_ptr;
		anos_tw_taskmd_t *itTwTaskmd_ptr;
		anos_tw_taskmd_t *tmpCTwTaskmd_ptr;
		uint32_t i, j;

		// LOCAL_PRINTF("Tw Slot Now:[");
		// for (i = 0; i < (ANOS_TW_SUB_WHEEL_MAXNUM + 1); i++)
		// {
		// 	LOCAL_PRINTF("%d ", (uint32_t)g_anos_sysTW_ptr->m_curSlotPos[i]);
		// }
		// LOCAL_PRINTF("]\n\r");

		if (anos_list_is_empty(g_anos_sysTW_ptr->m_twTaskdListSuspend_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("twTaskdListSuspendList:--->\n\r");
			anos_tw_taskd_list_foreach_entry_safe(g_anos_sysTW_ptr->m_twTaskdListSuspend_ptr, itTwTaskd_ptr, tmpCTwTaskd_ptr)
			{
				// LOCAL_PRINTF("                        |");
				ANOS_Tw_Task_Sample_Info_Print(itTwTaskd_ptr);
			}
		}

		if (anos_list_is_empty(g_anos_sysTW_ptr->m_twTaskmdManageList_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("twTaskmdListManageList:-------->\n\r");
			anos_tw_taskmd_list_foreach_entry_safe(g_anos_sysTW_ptr->m_twTaskmdManageList_ptr, itTwTaskmd_ptr, tmpCTwTaskmd_ptr)
			{
				// LOCAL_PRINTF("                        |");
				ANOS_Tw_Task_Sample_Info_Print(itTwTaskmd_ptr->m_twTaskd_ptr);
			}
		}

		// for (i = 0; i < ANOS_TW_MAIN_WHEEL_SIZE; i++)
		// {
		// 	if (anos_list_is_empty(&(g_anos_sysTW_ptr->m_mainWheel[i]) == ANOS_FALSE))
		// 	{
		// 		anos_tw_taskd_list_foreach_entry_safe(&(g_anos_sysTW_ptr->m_mainWheel[i]), itTwTaskd_ptr, tmpCTwTaskd_ptr)
		// 		{
		// 			// LOCAL_PRINTF("                        |");
		// 			LOCAL_PRINTF("Main Wheel [%d]:--->\n\r", i);
		// 			ANOS_Tw_Task_Sample_Info_Print(itTwTaskd_ptr);
		// 		}
		// 	}
		// }

		// for (i = 0; i < ANOS_TW_SUB_WHEEL_MAXNUM; i++)
		// {
		// 	for (j = 0; j < ANOS_TW_SUB_WHEEL_SIZE; j++)
		// 	{
		// 		if (anos_list_is_empty(&(g_anos_sysTW_ptr->m_subWheel[i][j]) == ANOS_FALSE))
		// 		{
		// 			anos_tw_taskd_list_foreach_entry_safe(&(g_anos_sysTW_ptr->m_subWheel[i][j]), itTwTaskd_ptr, tmpCTwTaskd_ptr)
		// 			{
		// 				// LOCAL_PRINTF("                        |");
		// 				LOCAL_PRINTF("Sub Wheel [%d][%d]:--->\n\r", i, j);
		// 				ANOS_Tw_Task_Sample_Info_Print(itTwTaskd_ptr);
		// 			}
		// 		}
		// 	}
		// }
	}

	// l0-----------------------*\
		//l0 Test Function
	// l0-----------------------*/
	// 在anostw_test.c中定义

#ifdef __cplusplus
}
#endif // Compatible C++
