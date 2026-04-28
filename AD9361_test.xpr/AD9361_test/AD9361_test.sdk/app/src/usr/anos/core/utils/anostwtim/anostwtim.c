//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-13 13:35:43
 * File Name: anostwtim.c
 * Module Name: ANOS 时间轮软件计时器
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-13
 * ------------------
 * Description:
 * 基于时间轮驱动的软件计时器API,支持中断
 * 注意:
 * 1. 更改计时器 load 值时 cur 计数值需要用户自己维护
 * 2. 使用完中断后需要 中断标志位自动清除 (anos_twtim_task中实现)
 * 3. 软件计时器由时间轮任务驱动,而其中断回调由一个(较)高级主线程任务驱动,这便实现了
 * 		将定时任务转换到主线程中的目的,这种任务驱动时钟频率为计时器时间轮任务触发
 * 		频率,在软件计时器中断触发后,主线程调度器会获取到相关信号并执行回调函数;请注意
 * 		回调函数中需要清除中断标志位,否则会触发中断丢失严重警告(当然执行时间过长也会,
 * 		这里不存在递归问题,因为如果位于主线程的回调执行时间过长那么主线程调度器还未再次
 * 		执行)
 * 4. 计时器主线程任务的优先级不宜开至最高,否则触发太过频繁可能会导致低优先级的主线程任务
 * 		饿死
 * 5. 应用示例:
 * 		(1).fg_testTimer0_ptr = anos_twtim_alloc();
 *		(2).anos_twtim_reg(fg_testTimer0_ptr,
 *						100,
 *						e_twtimCountMode_down,
 *						timer0_callback,
 *						ANOS_NULL);
 *		(3).anos_twtim_add(fg_testTimer0_ptr);
 *		(4).anos_twtim_it_enable(fg_testTimer0_ptr);
 *		(5).anos_twtim_autoreload_enable(fg_testTimer0_ptr);
 *		(6).anos_twtim_start(fg_testTimer0_ptr);
 *		(7).anos_twtim_stop(fg_testTimer0_ptr);
 *		(8).anos_twtim_del(fg_testTimer0_ptr); // del后会在调度器内自动释放, free在出错时调用
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anostwtim.h"
#include "anoscore.h"
#include "anoslist.h"
#include "anostask.h"
#include "anostw.h"
#include "anostime_ex.h"
#include "anosmp.h"
#include "anossem.h"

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

// 释放信号量
#define _anos_twtim_set_sem() anos_sem_set(&fg_anosTwtimPendingSem)
// 获取信号量(不等待)
#define _anos_twtim_get_sem() anos_sem_get(&fg_anosTwtimPendingSem, 0)

// 释放tick信号量
#define _anos_twtim_set_tick_sem() anos_sem_set(&fg_anosTwtimTickSem)
// 获取tick信号量(不等待)
#define _anos_twtim_get_tick_sem() anos_sem_get(&fg_anosTwtimTickSem, 0)

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 全局计时器链表
	 */
	static anos_list_t fg_twTimSchList;
	static anos_list_t *fg_twTimSchList_ptr = &fg_twTimSchList;

	/**
	 * @brief 全局计时器内存池
	 */
	static anos_list_t fg_twTimPoolList;
	static anos_list_t *fg_twTimPoolList_ptr = &fg_twTimPoolList;

	/**
	 * @brief 计时器时间轮任务管理描述符指针
	 */
	static anos_tw_taskmd_t *fg_twTimTwTaskmd_ptr = ANOS_NULL;
	/**
	 * @brief 计时器主线程任务管理描述符指针
	 */
	static anos_taskmd_t *fg_twTimTaskmd_ptr = ANOS_NULL;

	/**
	 * @brief 单次运行计时器处理任务可以运行的最大回调函数个数
	 * @note 0时为无限制,此参数意在使软件计时器处理获得更小的系统粒度
	 */
	static uint32_t fg_anos_twtimCallbackPerSch = ANOS_TWTIM_CALLBACK_PER_SCH_MAXNUM_DEFAULT;

	/**
	 * @brief 计时器挂起查询信号量
	 * @note 放弃遍历链表查询挂起直接使用信号量
	 */
	static anos_sem_t fg_anosTwtimPendingSem = {0};

	/**
	 * @brief 计时器Tick信号量
	 * @note 由此信号量驱动整个软件计时器
	 */
	static anos_sem_t fg_anosTwtimTickSem = {0};

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void _anos_twtim_tick(anos_list_t *f_twtimList_ptr);

	static void anos_twtim_tw_task(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);
	static void anos_twtim_task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t anos_twtim_task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
						Static Task body
	\*-------------------------------------------------------*/

	/**
	 * @brief 计时器主线程任务
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针,用于标识当前任务
	 * @param f_usrPara_ptr 用户参数,通常为全局计时器链表的指针
	 * @return None
	 * @note
	 *   - 本函数遍历全局计时器链表,执行到期的计时器回调函数,并将执行过的计时器重新尾插到链表
	 *   - 如果 ANOS_TWTIM_CALLBACK_PER_SCH_MAXNUM_DEFAULT != 0,每次调度会限制最大回调执行次数,以降低系统调度粒度
	 *   - 注意:回调函数执行不在临界区内,需确保回调函数线程安全
	 *   - 注意:无效回调会导致整个任务终止,建议跳过无效回调以继续处理后续计时器
	 */
	static void anos_twtim_task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_list_t *tmp_twTimList_ptr = f_usrPara_ptr;
		if (tmp_twTimList_ptr == ANOS_NULL || f_thisTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: twtim_task Invalid !\n\r");
			return;
		}

		//* 临界区内进行Tick自增
		_critical_sec_start(tick);
		if (_anos_twtim_get_tick_sem() != ANOS_SEMEOK)
		{
			_critical_sec_end(tick);
			LOCAL_PRINTF("ERR: twtim_task: Get Tick Sem Invalid!\n\r");
			return;
		}
		_anos_twtim_tick(fg_twTimSchList_ptr);
		_critical_sec_end(tick);

		/* 记录本次调度的回调执行次数 */
		uint32_t thisCallBackTimes = 0;

		/* 声明迭代器和临时指针,用于安全遍历计时器链表 */
		anos_twtim_t *itC_ptr;
		anos_twtim_t *tmpC_ptr;

		/* 安全遍历计时器链表,处理每个计时器节点 */
		_critical_sec_start(foreach);
		anos_twtim_list_foreach_entry_safe(tmp_twTimList_ptr, itC_ptr, tmpC_ptr)
		{
			if (itC_ptr->ms_flags.m_itPending_1b == 1)
			{
				if (fg_anos_twtimCallbackPerSch == 0)
				{
					// 0 时不限制执行次数
				}
				else if (thisCallBackTimes < fg_anos_twtimCallbackPerSch)
				{
					thisCallBackTimes++;
				}
				else
				{
					// 达到最大执行次数则直接跳出循环因为已经运行过的计时器已经尾
					// 插因此不会出现单任务执行次数过多的情况,但应当注意未执行的到时
					// 任务实质性会受到影响(代价)
					break;
				}

				if (itC_ptr->m_callbackFun_ptr == ANOS_NULL)
				{
					_critical_sec_end(foreach);
					LOCAL_PRINTF("ERR: twtim[%08x]_task Callback Invalid !\n\r", itC_ptr);
					return;
				}

				if (_anos_twtim_get_sem() != ANOS_SEMEOK)
				{
					_critical_sec_end(foreach);
					LOCAL_PRINTF("ERR: twtim[%08x]_task Callback Sem Invalid !\n\r", itC_ptr);
					return;
				}
				anos_twtim_list_del(tmp_twTimList_ptr, &(itC_ptr->m_twTimNode));
				anos_twtim_list_add_tail(tmp_twTimList_ptr, &(itC_ptr->m_twTimNode));

				_critical_sec_end(foreach);
				// 执行回调函数(无临界区保护-用户自定义临界区
				// 注意这里是先end再start让临界区跳过任务执行)
				itC_ptr->m_callbackFun_ptr(itC_ptr, itC_ptr->m_callbackPara_ptr);
				_critical_sec_start(foreach);

				anos_twtim_it_clear(itC_ptr); // 自动清除中断
			}
		}
		_critical_sec_end(foreach);
	}

	/**
	 * @brief 计时器主线程任务
	 * @param f_thisTaskmd_ptr 本任务管理描述符指针
	 * @param f_usrPara_ptr 用户参数(一般是全局计时器链表)
	 * @return None
	 * @note 如果有计时器中断被触发则断言运行对应任务,断言运行任务后到任务
	 * 		真正执行回调函数间还有一小段时间,这段时间内有可能有新的计时器
	 * 		触发溢出中断,这时在 anos_twtim_task 函数中也会一并执行之
	 */
	static anos_task_assert_t anos_twtim_task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_list_t *tmp_twTimList_ptr = f_usrPara_ptr;
		if (tmp_twTimList_ptr == ANOS_NULL || f_thisTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: twtim_task_ast Invalid !\n\r");
			return;
		}

		anos_twtim_t *itC_ptr;
		anos_twtim_t *tmpC_ptr;

		if (fg_anosTwtimTickSem.m_count > 0)
		{
			if (fg_anosTwtimTickSem.m_count > 1)
			{
				LOCAL_PRINTF("CWR: twtim_task_ast: May Lost [%d] Interrupt!\n\r",
							 fg_anosTwtimTickSem.m_count - 1);
			}
			return e_tAssert_run;
		}

		return e_tAssert_wait;
	}

	/**
	 * @brief 计时器时间轮自增任务(有临界区保护)
	 * @param f_thisTwTaskmd_ptr 本任务管理描述符指针
	 * @param f_usrPara_ptr 用户参数(一般是全局计时器链表)
	 * @return None
	 * @note 对各计时器进行递增
	 */
	static void anos_twtim_tw_task(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_list_t *tmp_twTimList_ptr = (anos_list_t *)f_usrPara_ptr;
		if (tmp_twTimList_ptr == ANOS_NULL || f_thisTwTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: twtim_tw_task Invalid !\n\r");
			return;
		}

		_critical_sec_start();
		_anos_twtim_set_tick_sem();
		_critical_sec_end();
	}

	/*-------------------------------------------------------*\
						Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 软件计时器时间轮驱动函数
	 * @details 遍历全局时间轮调度链表(fg_twTimSchList_ptr),更新运行中计时器的计数值(递增或递减),
	 *          处理超时事件(设置挂起标志) 自动重装载和删除操作.超时回调延迟到主线程执行(软中断).
	 *
	 * @param f_twtimList_ptr 全局计时器链表指针(未使用,实际操作 fg_twTimSchList_ptr)
	 *        有效值:
	 *        - \b fg_twTimSchList_ptr: 全局时间轮调度链表
	 *        - \b ANOS_NULL: 无效,但函数直接使用 fg_twTimSchList_ptr
	 * @return 无返回值
	 *
	 * @note - 函数为时间轮核心驱动,通常在系统时钟中断或周期性任务中调用.
	 *       - 支持递增(e_twtimCountMode_up)和递减(e_twtimCountMode_down)计数模式.
	 *       - 超时事件通过 m_itPending_1b 标记,回调需在主线程轮询执行(软中断机制).
	 *       - 若计时器标记删除(m_isDeleting_1b = 1),自动从链表移除并释放.
	 *       - 无临界区保护,调用者需确保线程安全(如在中断上下文或加锁).
	 *       - 调用前需确保 fg_twTimSchList_ptr 已初始化且非空.
	 *       - 计时器需通过 anos_twtim_reg 和 anos_twtim_add 初始化并添加.
	 *       - 检测溢出 重复挂起和非法状态,打印警告或错误但不恢复.
	 *       - 参数 f_twtimList_ptr 未使用,建议移除或改为 fg_twTimSchList_ptr.
	 *
	 * @see anos_twtim_reg, anos_twtim_add, anos_twtim_free, anos_twtim_t
	 */
	static void _anos_twtim_tick(anos_list_t *f_twtimList_ptr)
	{
		anos_twtim_t *itC_ptr;
		anos_twtim_t *tmpC_ptr;

		if (f_twtimList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _anos_twtim_tick Invalid !\n\r");
			return;
		}

		anos_twtim_list_foreach_entry_safe(f_twtimList_ptr, itC_ptr, tmpC_ptr)
		{
			//* 如果需要删除则直接删除然后free
			if (itC_ptr->ms_flags.m_isDeleting_1b == 1)
			{
				anos_twtim_list_del(f_twtimList_ptr, &(itC_ptr->m_twTimNode));
				anos_twtim_free(itC_ptr);
				continue;
			}

			//* 否则根据模式运行
			if (itC_ptr->ms_flags.m_isRunning_1b == 1)
			{
				if (itC_ptr->ms_flags.m_countMode_1b == e_twtimCountMode_up)
				{
					if (itC_ptr->m_curCntVal >= itC_ptr->m_loadVal)
					{
						if (itC_ptr->m_curCntVal != itC_ptr->m_loadVal)
						{
							// 当计时器使用增计数模式但是强制更改cur数值到比load更大时会出现此严重警告
							LOCAL_PRINTF("CWR: twtim[%08x]: twtim_tick[up] Overflow Waring !\n\r", (uint32_t)itC_ptr);
						}

						if (itC_ptr->ms_flags.m_itEnable_1b == 1) // 如果中断使能
						{
							// 挂起中断标志
							if (itC_ptr->ms_flags.m_itPending_1b == 1)
							{
								// 未清除中断标志位
								LOCAL_PRINTF("CWR: twtim[%08x]: twtim_tick[up] Interrupt Lost !\n\r", (uint32_t)itC_ptr);
							}
							else
							{
								itC_ptr->ms_flags.m_itPending_1b = 1;
								_anos_twtim_set_sem();
							}

							//! 不运行中断函数! (如果在此处调用那么其功能则与时间轮重复了[都在中断内计时],
							//! 我们并不想要这个结果,我们想要的是可以在主线程内运行的"软中断")
							// if (itC_ptr->m_callbackFun_ptr != ANOS_NULL)
							// {
							// 	itC_ptr->m_callbackFun_ptr(itC_ptr, itC_ptr->m_callbackPara_ptr);
							// }
							// else
							// {
							// 	;
							// 	// LOCAL_PRINTF("CWR: twtim[%08x]: twtim_tick[down] Invalid Callback !\n\r", (uint32_t)itC_ptr);
							// }

							// 重装载(使能则cur置0,加的这个1是为了弥补调度误差,否则停止计时器)
							if (itC_ptr->ms_flags.m_autoReload_1b == 1)
							{
								itC_ptr->m_curCntVal = 0 + 1;
							}
							else
							{
								itC_ptr->ms_flags.m_isRunning_1b = 0;
							}
						}
						else
						{
							itC_ptr->ms_flags.m_itPending_1b = 0;
						}
					}
					else if (itC_ptr->m_curCntVal < itC_ptr->m_loadVal)
					{
						itC_ptr->m_curCntVal++;
						continue;
					}
					else
					{
						LOCAL_PRINTF("ERR: twtim[%08x]: twtim_tick[up] Error !\n\r", (uint32_t)itC_ptr);
						continue;
					}
				}
				else if (itC_ptr->ms_flags.m_countMode_1b == e_twtimCountMode_down)
				{
					if (itC_ptr->m_curCntVal == 0)
					{
						if (itC_ptr->ms_flags.m_itEnable_1b == 1) // 如果中断使能
						{
							// 挂起中断标志
							if (itC_ptr->ms_flags.m_itPending_1b == 1)
							{
								// 未清除中断标志位
								LOCAL_PRINTF("CWR: twtim[%08x]: twtim_tick[up] Interrupt Lost !\n\r", (uint32_t)itC_ptr);
							}
							else
							{
								itC_ptr->ms_flags.m_itPending_1b = 1;
								_anos_twtim_set_sem();
							}

							//! 不运行中断函数! (如果在此处调用那么其功能则与时间轮重复了[都在中断内计时],
							//! 我们并不想要这个结果,我们想要的是可以在主线程内运行的"软中断")
							// if (itC_ptr->m_callbackFun_ptr != ANOS_NULL)
							// {
							// 	itC_ptr->m_callbackFun_ptr(itC_ptr, itC_ptr->m_callbackPara_ptr);
							// }
							// else
							// {
							// 	;
							// 	// LOCAL_PRINTF("CWR: twtim[%08x]: twtim_tick[down] Invalid Callback !\n\r", (uint32_t)itC_ptr);
							// }

							// 重装载(使能则cur置load-1,减的这个1是为了弥补调度误差,否则停止计时器)
							if (itC_ptr->ms_flags.m_autoReload_1b == 1)
							{
								itC_ptr->m_curCntVal = (itC_ptr->m_loadVal - 1);
							}
							else
							{
								itC_ptr->ms_flags.m_isRunning_1b = 0;
							}
						}
						else
						{
							itC_ptr->ms_flags.m_itPending_1b = 0;
						}
					}
					else if (itC_ptr->m_curCntVal > 0)
					{
						itC_ptr->m_curCntVal--;
						continue;
					}
					else
					{
						LOCAL_PRINTF("ERR: twtim[%08x]: twtim_tick[down] Error !\n\r", (uint32_t)itC_ptr);
						continue;
					}
				}
				else
				{
					LOCAL_PRINTF("ERR: twtim[%08x]: twtim_tick Mode Error !\n\r", (uint32_t)itC_ptr);
					continue;
				}
			}
		}

		return;
	}

	/*-------------------------------------------------------*\
						Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS 软件计时器 组件初始化
	 * @param f_twTimDriverTicks 计时器时间轮任务周期(驱动周期)[In Ticks]
	 * @return anos_err_t (默认10ms是ktim时间,10*10=100ms是软件计时器tick时间)
	 */
	anos_err_t ANOS_Twtim_Init(anos_tick_t f_twTimDriverTicks)
	{
		ANOS_DASSERT(ANOS_TWTIM_PER_SIZE >= sizeof(anos_twtim_t),
					 "ERR: Twtim Size is too Large !\n\r",
					 ANOS_EASSERT);

		anos_err_t r = ANOS_EOK;

		if (f_twTimDriverTicks < 5)
		{
			LOCAL_PRINTF("CWR: It is not recommended to define a timer driver period too small, ");
			LOCAL_PRINTF("as this may result in excessive CPU usage\n\r");
		}

		uint8_t curUnitStr[3] = {0};
		switch (ANOS_KTIM_LOAD_UNIT_DEFAULT)
		{
		case e_timeUnit_ns:
		{
			curUnitStr[0] = 'n';
			curUnitStr[1] = 's';
			curUnitStr[2] = '\0';
			break;
		}
		case e_timeUnit_us:
		{
			curUnitStr[0] = 'u';
			curUnitStr[1] = 's';
			curUnitStr[2] = '\0';
			break;
		}
		case e_timeUnit_ms:
		{
			curUnitStr[0] = 'm';
			curUnitStr[1] = 's';
			curUnitStr[2] = '\0';
			break;
		}
		case e_timeUnit_s:
		{
			curUnitStr[0] = 's';
			curUnitStr[1] = '\0';
			curUnitStr[2] = '\0';
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init Error Time Unit\n\r");
			break;
		}
		}

		LOCAL_PRINTF("INF: Tw Timer Per Tick = %d [%s]\n\r",
					 (uint32_t)f_twTimDriverTicks * ANOS_KTIM_LOAD_VAL_DEFAULT,
					 curUnitStr);

		//* 初始化挂起查询信号量和Tick信号量
		anos_sem_err_t r_sem;
		r_sem = anos_sem_init(&fg_anosTwtimPendingSem, 0);
		if (r_sem != ANOS_SEMEOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init Sem Error\n\r");
			return ANOS_ERROR;
		}

		r_sem = anos_sem_init(&fg_anosTwtimTickSem, 0);
		if (r_sem != ANOS_SEMEOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init Tick Sem Error\n\r");
			return ANOS_ERROR;
		}

		//* 初始化单次运行计时器处理任务可以运行的最大回调函数个数
		anos_twtim_set_callback_per_sch(ANOS_TWTIM_CALLBACK_PER_SCH_MAXNUM_DEFAULT);

		//* 初始化软件计时器调度链表
		fg_twTimSchList_ptr = &fg_twTimSchList;
		anos_list_init(fg_twTimSchList_ptr);

		//* 初始化软件计时器内存池
		uint8_t *tmpU8_ptr = ANOS_NULL;
		uint32_t ix = 0;
		anos_twtim_t *tmpTwtim_ptr = ANOS_NULL;

		fg_twTimPoolList_ptr = &fg_twTimPoolList;
		anos_list_init(fg_twTimPoolList_ptr);

		tmpU8_ptr = g_anosTwTim_mpd.m_baseAddr;
		if (tmpU8_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init Invalid!\n\r");
			return ANOS_ERROR;
		}
		for (ix = 0; ix < g_anosTwTim_mpd.m_blockTotalNum; ix++)
		{
			tmpTwtim_ptr = tmpU8_ptr;

			ANOS_LIST_INIT_NODE(&(tmpTwtim_ptr->m_twTimNode)); // 定时器链表节点,用于挂接到时间轮
			tmpTwtim_ptr->m_thisTim_ptr = tmpTwtim_ptr;		   // 自指向指针,用于验证定时器对象有效性
			tmpTwtim_ptr->m_loadVal = 0;					   // 定时器重装载值(自动重载时的周期值)
			tmpTwtim_ptr->m_curCntVal = 0;					   // 当前剩余计数值(递减计数)
			tmpTwtim_ptr->m_usrCtype = e_twtim_ctype_pool;	   // 用户容器类型
			tmpTwtim_ptr->m_usrC_ptr = ANOS_NULL;			   // 用户容器指针,可以为 NULL
			tmpTwtim_ptr->m_callbackFun_ptr = ANOS_NULL;	   // 定时器超时回调函数指针
			tmpTwtim_ptr->m_callbackPara_ptr = ANOS_NULL;	   // 回调函数用户上下文参数

			tmpTwtim_ptr->ms_flags.m_itEnable_1b = 0;					 // 中断使能标志(1:使能超时中断)
			tmpTwtim_ptr->ms_flags.m_isDeleting_1b = 0;					 // 正在删除中标志(1:正在删除)
			tmpTwtim_ptr->ms_flags.m_countMode_1b = e_twtimCountMode_up; // 计数模式 anos_twtim_count_mode_t
			tmpTwtim_ptr->ms_flags.m_itPending_1b = 0;					 // 中断挂起标志(1:等待处理超时中断)
			tmpTwtim_ptr->ms_flags.m_autoReload_1b = 0;					 // 自动重装载模式(1:周期模式,0:单次模式)
			tmpTwtim_ptr->ms_flags.m_isRunning_1b = 0;					 // 运行状态标志(1:正在运行,0:已停止)
			anos_twtim_list_add_tail(fg_twTimPoolList_ptr, &(tmpTwtim_ptr->m_twTimNode));

			tmpU8_ptr += g_anosTwTim_mpd.m_blockPerSize;
		}

		//* 初始化计时器时间轮任务
		fg_twTimTwTaskmd_ptr = ANOS_Tw_Task_Reg_ItMask("twtim#_twtim_drive",
													   anos_twtim_tw_task,
													   fg_twTimSchList_ptr,
													   10,
													   f_twTimDriverTicks,
													   ANOS_NULL,
													   ANOS_NULL,
													   ANOS_NULL,
													   ANOS_NULL);
		//* 初始化计时器主线程任务
		fg_twTimTaskmd_ptr = ANOS_Task_Reg_ItMask("twtim#_twtim_proc",
												  e_tType_resident,
												  e_tPriority_1,
												  anos_twtim_task,
												  fg_twTimSchList_ptr,
												  anos_twtim_task_ast,
												  fg_twTimSchList_ptr,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL,
												  ANOS_NULL);

		if (fg_twTimTwTaskmd_ptr == ANOS_NULL || fg_twTimTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init: Taskmd Invalid!\n\r");
			return ANOS_ERROR;
		}

		//* 添加任务
		r = ANOS_Task_Add_ItMask(fg_twTimTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init: Task Add Err!\n\r");
			return ANOS_ERROR;
		}
		r = ANOS_Tw_Task_Add_ItMask(fg_twTimTwTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Twtim_Init: Tw Task Add Err!\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 设置单次运行计时器处理任务可以运行的最大回调函数个数
	 * @note 0为无限制,默认临界区保护
	 */
	anos_err_t anos_twtim_set_callback_per_sch(uint32_t f_callbackPerSch)
	{
		_critical_sec_start();
		fg_anos_twtimCallbackPerSch = f_callbackPerSch;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 分配软件计时器
	 * @details 从全局计时器内存池(fg_twTimPoolList_ptr)中分配一个软件计时器对象(anos_twtim_t).
	 *          分配的计时器类型从 e_twtim_ctype_pool(池中)转换为 e_twtim_ctype_unreged(已分配未注册).
	 *
	 * @param 无
	 * @return anos_twtim_t*
	 *         - \b 非 NULL: 成功分配的计时器对象指针
	 *         - \b ANOS_NULL: 分配失败(池未初始化 池耗尽 无效类型或自指针错误)
	 *
	 * @note - 使用临界区保护(_critical_sec_start/end),确保链表操作的线程安全.
	 *       - 调用者需确保 fg_twTimPoolList_ptr 已由系统初始化且非空.
	 *       - 分配后的计时器处于停止状态(m_isRunning_1b = 0),其他字段(如 m_loadVal)未初始化.
	 *       - 分配后需通过 anos_twtim_reg 配置计时器,再加入时间轮运行.
	 *       - 使用完毕后需通过 anos_twtim_free 归还计时器至内存池.
	 *       - 内存池使用静态内存,仅当池耗尽时分配失败.
	 *       - 状态转换:e_twtim_ctype_pool -> e_twtim_ctype_unreged
	 *
	 * @see anos_twtim_free, anos_twtim_reg, anos_twtim_list_pop_head, anos_twtim_t, anos_twtim_ctype
	 */

	anos_twtim_t *anos_twtim_alloc(void)
	{
		anos_twtim_t *r_twtim_ptr;
		anos_list_t *tmpNode_ptr;

		if (fg_twTimPoolList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_alloc: Timer pool not initialized!\n\r");
			return ANOS_NULL;
		}

		_critical_sec_start();
		tmpNode_ptr = anos_twtim_list_pop_head(fg_twTimPoolList_ptr);
		_critical_sec_end();

		if (tmpNode_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_alloc : Runout!\n\r");
			return ANOS_NULL;
		}

		// LOCAL_PRINTF("DBG: fg_twTimPoolList Left : %d!\n\r",anos_twtim_list_count(fg_twTimPoolList_ptr));

		r_twtim_ptr = anos_twtim_list_entry(tmpNode_ptr);

		if (r_twtim_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_alloc: Invalid timer node!\n\r", 0);
			return ANOS_NULL;
		}

		if (r_twtim_ptr->m_usrCtype != e_twtim_ctype_pool)
		{
			LOCAL_PRINTF("ERR: anos_twtim_alloc: Invalid timer type, expected e_twtim_ctype_pool!\n\r");
			return ANOS_NULL;
		}

		if (r_twtim_ptr->m_thisTim_ptr != r_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: anos_twtim_alloc: Invalid self-pointer!\n\r");
			return ANOS_NULL;
		}

		r_twtim_ptr->m_usrCtype = e_twtim_ctype_unreged;

		return r_twtim_ptr;
	}

	/**
	 * @brief 释放软件计时器
	 * @details 将软件计时器对象归还到全局计时器池(fg_twTimPoolList_ptr),重置其字段以确保安全重用.
	 *          仅释放非浮动类型的计时器,且计时器需已停止运行.
	 *
	 * @param f_twtim_ptr 待释放的计 timer 对象指针
	 *        有效参数:
	 *        - \b 非 NULL: 有效的计时器对象,m_usrCtype 不为 e_twtim_ctype_pool
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 释放成功
	 *         - \b ANOS_ERROR: 释放失败(参数无效 已在池中 计时器运行中)
	 *
	 * @note - 自带临界区保护(_critical_sec_start/end),确保链表操作和字段重置的线程安全.
	 *       - 释放前需确保计时器已停止
	 *       - m_twTimNode 和 m_thisTim_ptr 保留不变,由池初始化时设置.
	 *       - 调用者需确保 fg_twTimPoolList_ptr 已初始化且非空.
	 *       - 释放后,计时器类型重置为 e_twtim_ctype_pool,状态清零,可重新分配.
	 * 		 - 状态转换: e_twtim_ctype_x(x!=pool) -> e_twtim_ctype_pool
	 *
	 * @see anos_twtim_alloc, anos_twtim_list_add_tail, anos_twtim_t
	 */
	anos_err_t anos_twtim_free(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_free : Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->m_usrCtype == e_twtim_ctype_pool)
		{
			LOCAL_PRINTF("ERR: anos_twtim_free : Refree Error!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		// f_twtim_ptr->m_twTimNode; 							// dont touch
		// f_twtim_ptr->m_thisTim_ptr = f_twtim_ptr;		   	// dont touch
		f_twtim_ptr->m_loadVal = 0;					  // 定时器重装载值(自动重载时的周期值)
		f_twtim_ptr->m_curCntVal = 0;				  // 当前剩余计数值(递减计数)
		f_twtim_ptr->m_usrCtype = e_twtim_ctype_pool; // 用户容器类型
		f_twtim_ptr->m_usrC_ptr = ANOS_NULL;		  // 用户容器指针,可以为 NULL
		f_twtim_ptr->m_callbackFun_ptr = ANOS_NULL;	  // 定时器超时回调函数指针
		f_twtim_ptr->m_callbackPara_ptr = ANOS_NULL;  // 回调函数用户上下文参数

		f_twtim_ptr->ms_flags.m_itEnable_1b = 0;					// 中断使能标志(1:使能超时中断)
		f_twtim_ptr->ms_flags.m_isDeleting_1b = 0;					// 正在删除中标志(1:正在删除)
		f_twtim_ptr->ms_flags.m_countMode_1b = e_twtimCountMode_up; // 计数模式 anos_twtim_count_mode_t
		f_twtim_ptr->ms_flags.m_itPending_1b = 0;					// 中断挂起标志(1:等待处理超时中断)
		f_twtim_ptr->ms_flags.m_autoReload_1b = 0;					// 自动重装载模式(1:周期模式,0:单次模式)
		f_twtim_ptr->ms_flags.m_isRunning_1b = 0;					// 运行状态标志(1:正在运行,0:已停止)
		anos_twtim_list_add_tail(fg_twTimPoolList_ptr, &(f_twtim_ptr->m_twTimNode));

		_critical_sec_end();
	}

	/**
	 * @brief 注册并初始化软件计时器
	 * @details 初始化一个软件计时器对象,配置其重装载值 计数模式 用户容器类型 回调函数和用户参数,
	 *          为后续加入时间轮调度做准备.初始化后的计时器处于停止状态.
	 *
	 * @param f_twtim_ptr 计时器对象指针
	 *        有效值:
	 *        - \b 非 NULL: 通过 anos_twtim_alloc 分配的计时器对象
	 *        - \b ANOS_NULL: 无效参数,导致注册失败
	 * @param f_loadVal 计时器重装载值(滴答数)
	 *        有效值:
	 *        - \b 非 0: 定义计时周期
	 *        - \b 0: 无效参数,导致注册失败
	 * @param f_cntMode 计时器计数模式
	 *        有效值:
	 *        - \b e_twtimCountMode_up: 递增计数(从 0 到 f_loadVal)
	 *        - \b e_twtimCountMode_down: 递减计数(从 f_loadVal 到 0)
	 * @param f_usrCType 用户容器类型
	 *        有效值:
	 *        - \b e_twtim_ctype_float: 普通计时器
	 *        - \b e_twtim_ctype_olsr*: OLSR 协议相关类型(如 e_twtim_ctype_olsrHNA)
	 *        - \b e_twtim_other: 用户定义类型
	 *        - \b e_twtim_ctype_pool: 无效(池中类型,禁止注册)
	 * @param f_usrC_ptr 用户容器指针
	 *        有效值:
	 *        - \b 非 NULL: 绑定到特定对象(如 OLSR 条目)
	 *        - \b ANOS_NULL: 无绑定对象
	 * @param f_callbackFun_ptr 超时回调函数指针
	 *        有效值:
	 *        - \b 非 NULL: 有效的回调函数
	 *        - \b ANOS_NULL: 无回调
	 * @param f_callbackPara_ptr 回调函数用户参数
	 *        有效值:
	 *        - \b 任意: 用户定义参数
	 *        - \b ANOS_NULL: 无参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 注册成功
	 *         - \b ANOS_ERROR: 注册失败(参数无效 重复注册 类型错误 指针错误)
	 *
	 * @note - 初始化后计时器处于停止状态(m_isRunning_1b = 0),超时事件禁用(m_itEnable_1b = 0).
	 *       - 计时周期为 f_loadVal * 时间轮驱动周期(单位:滴答),具体时间依赖系统时钟配置.
	 *       - 使用临界区保护(find_tim 检查链表,init_tim 初始化字段),确保线程安全.
	 *       - 调用前需确保 fg_twTimSchList_ptr 已初始化且非空.
	 *       - 建议验证 f_twtim_ptr->m_thisTim_ptr 是否有效,避免野指针.
	 *       - 注册前计时器不得运行(m_isRunning_1b = 0)或处于删除状态(m_isDeleting_1b = 0).
	 * 		 - 计时器实际Tick为:
	 * 			[(f_loadVal * ANOS_TWTIM_DRIVER_PERIOD_DEFAULT) * ANOS_KTIM_LOAD_VAL_DEFAULT] (单位:ANOS_KTIM_LOAD_UNIT_DEFAULT)
	 *
	 * @see anos_twtim_alloc, anos_twtim_start, anos_twtim_t, anos_twtim_ctype
	 */
	anos_err_t anos_twtim_reg(anos_twtim_t *f_twtim_ptr,
							  anos_tick_t f_loadVal,
							  anos_twtim_count_mode_t f_cntMode,
							  anos_twtim_ctype f_usrCType,
							  void *f_usrC_ptr,
							  anos_twtim_callback_fun_ptr_t f_callbackFun_ptr,
							  void *f_callbackPara_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: anos_twtim_reg : Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (fg_twTimSchList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_reg: twTimSchList Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->m_usrCtype != e_twtim_ctype_unreged)
		{
			LOCAL_PRINTF("ERR: anos_twtim_reg : Type Error! expected e_twtim_ctype_unreged\n\r");
			return ANOS_ERROR;
		}

		if (f_loadVal == 0)
		{
			LOCAL_PRINTF("ERR: anos_twtim_reg: Load Val Invalid!\n\r");
			return ANOS_ERROR;
		}

		int32_t isFindTwtim = 0;

		_critical_sec_start(find_tim);
		isFindTwtim = anos_twtim_list_find_node(fg_twTimSchList_ptr, &(f_twtim_ptr->m_twTimNode));
		_critical_sec_end(find_tim);
		if (isFindTwtim != (int32_t)-1)
		{
			LOCAL_PRINTF("CWR: anos_twtim_reg : Rereg twtim!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start(init_tim);
		// f_twtim_ptr->m_twTimNode; // 静态内存管理,不使用
		// f_twtim_ptr->m_thisTim_ptr = f_twtim_ptr; // 静态内存管理,已初始化

		f_twtim_ptr->m_loadVal = f_loadVal;
		f_twtim_ptr->m_curCntVal = (f_cntMode == e_twtimCountMode_up) ? 0 : f_loadVal;
		f_twtim_ptr->m_callbackFun_ptr = f_callbackFun_ptr;
		f_twtim_ptr->m_callbackPara_ptr = f_callbackPara_ptr;
		f_twtim_ptr->m_usrCtype = f_usrCType;
		f_twtim_ptr->m_usrC_ptr = f_usrC_ptr;

		f_twtim_ptr->ms_flags.m_isDeleting_1b = 0;
		f_twtim_ptr->ms_flags.m_itEnable_1b = 0;
		f_twtim_ptr->ms_flags.m_countMode_1b = f_cntMode;
		f_twtim_ptr->ms_flags.m_itPending_1b = 0;
		f_twtim_ptr->ms_flags.m_autoReload_1b = 0;
		f_twtim_ptr->ms_flags.m_isRunning_1b = 0;
		_critical_sec_end(init_tim);

		return ANOS_EOK;
	}

	/**
	 * @brief 将软件计时器添加到时间轮调度链表
	 * @details 将一个已初始化的软件计时器对象同步添加到全局时间轮调度链表(fg_twTimSchList_ptr),
	 *          以便时间轮驱动其运行.添加后计时器需显式启动(如通过 anos_twtim_start)或由时间轮自动调度.
	 *
	 * @param f_twtim_ptr 计时器对象指针
	 *        有效值:
	 *        - \b 非 NULL: 通过 anos_twtim_alloc 分配并由 anos_twtim_reg 初始化的计时器对象
	 *        - \b ANOS_NULL: 无效参数,导致添加失败
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 添加成功
	 *         - \b ANOS_ERROR: 添加失败(无效指针 链表未初始化 计时器运行中 删除中 无效类型或已存在)
	 *
	 * @note - 使用临界区保护链表操作(anos_twtim_list_add_tail),确保线程安全.
	 *       - 调用前需确保 fg_twTimSchList_ptr 已由系统初始化且非空.
	 *       - 计时器需通过 anos_twtim_reg 初始化,确保 m_loadVal m_usrCtype 等字段有效.
	 *       - 添加前计时器不得运行(m_isRunning_1b = 0)或处于删除状态(m_isDeleting_1b = 0).
	 *       - m_usrCtype 不得为 e_twtim_ctype_pool e_twtim_ctype_unreged.
	 *       - 禁止重复添加,函数会检查计时器是否已在 fg_twTimSchList_ptr 中.
	 *       - 移除计时器需通过 anos_twtim_del 标记删除,由时间轮任务异步移除后再调用 anos_twtim_free.
	 *
	 * @see anos_twtim_alloc, anos_twtim_reg, anos_twtim_del, anos_twtim_free, anos_twtim_t, anos_twtim_ctype
	 */
	anos_err_t anos_twtim_add(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: anos_twtim_add: Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (fg_twTimSchList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_add: twTimSchList Invalid!\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->ms_flags.m_isRunning_1b || f_twtim_ptr->ms_flags.m_isDeleting_1b)
		{
			LOCAL_PRINTF("ERR: anos_twtim_add: twtim Running or Deleting!\n\r");
			return ANOS_ERROR;
		}
		if (f_twtim_ptr->m_usrCtype == e_twtim_ctype_pool || f_twtim_ptr->m_usrCtype == e_twtim_ctype_unreged)
		{
			LOCAL_PRINTF("ERR: anos_twtim_reg : Type Error! Pool and Unreged is Invalid!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		if (anos_twtim_list_find_node(fg_twTimSchList_ptr, &(f_twtim_ptr->m_twTimNode)) != (int32_t)-1)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: anos_twtim_add: Timer already exists in schedule list!\n\r");
			return ANOS_ERROR;
		}
		anos_twtim_list_add_tail(fg_twTimSchList_ptr, &(f_twtim_ptr->m_twTimNode));
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 标记软件计时器为异步删除 (调度器内会自动释放)
	 * @details 将指定的软件计时器标记为删除状态(m_isDeleting_1b = 1),由时间轮(_anos_twtim_tick)
	 *          异步从全局时间轮调度链表(fg_twTimSchList_ptr)中移除并释放(anos_twtim_free).
	 *
	 * @param f_twtim_ptr 计时器对象指针
	 *        有效值:
	 *        - \b 非 NULL: 已通过 anos_twtim_add 添加到 fg_twTimSchList_ptr 的计时器对象
	 *        - \b ANOS_NULL: 无效参数,导致删除失败
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 标记删除成功
	 *         - \b ANOS_ERROR: 删除失败(无效指针 链表未初始化 无效类型或计时器不在链表中)
	 *
	 * @note - 使用临界区保护标志设置,确保线程安全.
	 *       - 调用前需确保 fg_twTimSchList_ptr 已由系统初始化且非空.
	 *       - 计时器需通过 anos_twtim_add 添加到 fg_twTimSchList_ptr 中,才允许删除.
	 *       - m_usrCtype 不得为 e_twtim_ctype_pool e_twtim_ctype_unreged.
	 *       - 删除标记后,计时器停止运行(由 _anos_twtim_tick 处理),最终由时间轮移除并释放.
	 *       - 禁止重复标记删除,函数会检查 m_isDeleting_1b 状态.
	 *       - 删除后,需等待时间轮完成移除和释放(anos_twtim_free)后,计时器方可重新分配.
	 *
	 * @see anos_twtim_add, anos_twtim_free, _anos_twtim_tick, anos_twtim_t, anos_twtim_ctype
	 */
	anos_err_t anos_twtim_del(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: anos_twtim_del: Invalid pointer or self-pointer!\n\r");
			return ANOS_ERROR;
		}

		if (fg_twTimSchList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_twtim_del: Schedule list not initialized!\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->m_usrCtype == e_twtim_ctype_pool ||
			f_twtim_ptr->m_usrCtype == e_twtim_ctype_unreged)
		{
			LOCAL_PRINTF("ERR: anos_twtim_del: Invalid timer type, pool/unregistered not allowed!\n\r");
			return ANOS_ERROR;
		}

		//* 异步删除
		_critical_sec_start();
		if (anos_twtim_list_find_node(fg_twTimSchList_ptr, &(f_twtim_ptr->m_twTimNode)) == (int32_t)-1)
		{
			_critical_sec_end();
			LOCAL_PRINTF("anos_twtim_del: Timer not found in schedule list!\n\r");
			return ANOS_ERROR;
		}
		f_twtim_ptr->ms_flags.m_isRunning_1b = 0;  // 停止计时器
		f_twtim_ptr->ms_flags.m_isDeleting_1b = 1; // 标记删除
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 启用计时器自动重装载模式
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_autoreload_enable(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_autoreload_enable Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_autoReload_1b = 1;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 禁用计时器自动重装载模式
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_autoreload_disable(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_autoreload_disable Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_autoReload_1b = 0;
		_critical_sec_end();
		return ANOS_EOK;
	}
	/**
	 * @brief 启用计时器中断
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_it_enable(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_it_enable Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_itEnable_1b = 1;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 禁用计时器中断
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_it_disable(anos_twtim_t *f_twtim_ptr)
	{

		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_it_disable Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_itEnable_1b = 0;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 清除计时器中断挂起标志
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_it_clear(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_it_clear Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_itPending_1b = 0;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 设置计时器中断挂起标志
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_it_set(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_it_set Invalid !\n\r");
			return ANOS_ERROR;
		}
		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_itPending_1b = 1;
		_anos_twtim_set_sem();
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 启动计时器(多次调用则为重启)
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_start(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: Start invalid timer!\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->ms_flags.m_isRunning_1b == 1)
		{
			return ANOS_EOK;
		}

		_critical_sec_start();

		// 确保不会溢出
		if (f_twtim_ptr->m_curCntVal > f_twtim_ptr->m_loadVal)
		{
			f_twtim_ptr->m_curCntVal = f_twtim_ptr->m_loadVal;
		}

		f_twtim_ptr->ms_flags.m_isRunning_1b = 1;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 停止计时器
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_stop(anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_stop Invalid !\n\r");
			return ANOS_ERROR;
		}

		if (f_twtim_ptr->ms_flags.m_isRunning_1b == 0)
		{
			return ANOS_EOK;
		}

		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_isRunning_1b = 0;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 设置计时器计数模式
	 * @param f_twtim_ptr 计时器对象指针
	 * @param f_cntMode 计时器计数模式
	 *        有效参数:
	 *        - \b e_twtimCountMode_up 递增计数模式
	 *        - \b e_twtimCountMode_down 递减计数模式
	 * @return anos_err_t
	 * @note - 带临界区保护;不允许改变正在运行的计时器的模式
	 */
	anos_err_t anos_twtim_set_mode(anos_twtim_t *f_twtim_ptr, anos_twtim_count_mode_t f_cntMode)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_set_mode Invalid !\n\r");
			return ANOS_ERROR;
		}
		if (f_twtim_ptr->ms_flags.m_isRunning_1b == 1)
		{
			LOCAL_PRINTF("ERR: twtim_set_mode Running !\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_twtim_ptr->ms_flags.m_countMode_1b = f_cntMode;
		f_twtim_ptr->m_curCntVal = (f_cntMode == e_twtimCountMode_up) ? 0 : f_twtim_ptr->m_loadVal;
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 设置计时器重装载值
	 * @param f_twtim_ptr 计时器对象指针
	 * @param f_loadVal 当前计数值
	 * @return anos_err_t
	 * @note - 带临界区保护;会限制当前计数值不超过重装载值,且重装载值不能为0
	 */
	anos_err_t anos_twtim_set_load(anos_twtim_t *f_twtim_ptr, anos_tick_t f_loadVal)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_set_load Invalid !\n\r");
			return ANOS_ERROR;
		}

		if (f_loadVal == 0)
		{
			LOCAL_PRINTF("ERR: twtim_set_load: Load Val Invalid!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_twtim_ptr->m_loadVal = f_loadVal;
		if (f_twtim_ptr->ms_flags.m_isRunning_1b == 1)
		{
			if (f_twtim_ptr->ms_flags.m_countMode_1b == e_twtimCountMode_up)
			{
				if (f_twtim_ptr->m_curCntVal > f_loadVal)
				{
					f_twtim_ptr->m_curCntVal = f_loadVal;
				}
			}
			else if (f_twtim_ptr->ms_flags.m_countMode_1b == e_twtimCountMode_down)
			{
				if (f_twtim_ptr->m_curCntVal > f_loadVal)
				{
					f_twtim_ptr->m_curCntVal = f_loadVal;
				}
			}
			else
			{
				LOCAL_PRINTF("ERR: twtim_set_load Error Mode !\n\r");
				return ANOS_ERROR;
			}
		}
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief 设置计时器当前计数值
	 * @param f_twtim_ptr 计时器对象指针
	 * @param f_curVal 重装载值
	 * @return anos_err_t
	 * @note - 带临界区保护
	 */
	anos_err_t anos_twtim_set_cur(anos_twtim_t *f_twtim_ptr, anos_tick_t f_curVal)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_set_cur Invalid !\n\r");
			return ANOS_ERROR;
		}
		if (f_curVal > f_twtim_ptr->m_loadVal)
		{
			LOCAL_PRINTF("CWR: twtim_set_cur f_curVal > m_loadVal !\n\r");
		}

		_critical_sec_start();
		f_twtim_ptr->m_curCntVal = f_curVal;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 获取计时器当前计数值
	 * @param f_twtim_ptr 计时器对象指针
	 * @return anos_tick_t 当前计数值
	 * @note - 带临界区保护(不需要); 如果出现错误则返回 -1
	 */
	anos_tick_t anos_twtim_get_cur(const anos_twtim_t *f_twtim_ptr)
	{
		if (f_twtim_ptr == ANOS_NULL || f_twtim_ptr->m_thisTim_ptr != f_twtim_ptr)
		{
			LOCAL_PRINTF("ERR: twtim_get_current Invalid !\n\r");
			return ((int64_t)-1);
		}

		anos_tick_t r;

		_critical_sec_start();
		r = (anos_tick_t)f_twtim_ptr->m_curCntVal;
		_critical_sec_end();
		return (r);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
