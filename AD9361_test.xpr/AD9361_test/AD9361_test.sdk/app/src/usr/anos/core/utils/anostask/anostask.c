//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-01-14 17:16:30
 * File Name: anostask.c
 * Module Name: anos task
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-0.1  | 25-01-14
 * ------------------
 * Description:
 * ANOS 主进程 链式任务表
 * 例程:
 *
 * 1. //!如果任务延时要求较低,推荐将任务加到时间轮任务中而不是主线程任务中
 * 2. 不建议在中断中操作正在运行的任务,除非对此任务的管理方式进行了保障,比
 * 		如在中断中删除任务但是中断完成后本任务却要将自己挂起,这种情况下逻
 * 		辑就会出问题,这是编程规范问题,本库不提供保障
 * 3. 请务必在主线程任务中进行中断屏蔽(ItMask),且强烈建议在中断中不要屏蔽(ItEn)
 * 4. 绝大多数情况下中断屏蔽(ItMask)都可以实现既定逻辑,即使是在中断中调用也
 * 		不会让中断受到影响,因为在ZYNQ7000系列ARM核中并没有硬件中断抢断(嵌套)机制
 * 		新来的中断(不是正在响应的中断的情况下)只会被挂起等待CPU恢复中断屏蔽后再
 * 		被GIC反馈给CPU处理,库中将两种情况区分是为了支持中断抢断的情况,在此不再赘述
 * 		建议根据代码规范在中断中不要使用中断屏蔽,而在主进程中使用之
 * 5. 任务操作流程图示:
 *	                       +------+
 *	                       |      |
 *	                       | Stop |
 *	                       |      |
 * pool	     float         +----/-+
 *	|          |             ^  |
 *	|          |     Suspend |  |  Resume
 *	|          |             |  v
 *	V +------+ V +------+  +-/----+   +------+
 *	  |      |   |      |  |      |   |      |
 *	  | Reg  |-->|  Add |->| Run  |-->|  Del |
 *	  |      |   |      |  |      |   |      |
 *	  +------+   +------+  +------+   +---/--+
 *	      ^                               |
 *	      |                               |
 *	      |-------------------------------|
 *
 * 6. 使用例程:
 * 	----In Main:
 * 		declear: void anos_test_fun(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
 * 		declear: anos_task_assert_t anos_test1_assert(void *f_ptr)
 * 		anos_taskmd_t *testTaskmd_ptr;
 * 		testTaskmd_ptr = ANOS_Task_Reg_ItMask("TestTask1",
 *												e_tType_resident,
 *												e_tPriority_0,
 *												anos_test_fun,
 *												f_usrPara_ptr,
 *												anos_test1_assert,
 *												f_ptr);
 *		ANOS_Task_Add_ItMask(testTaskmd_ptr);
 *
 * 	----In It:
 * 		declear: void anos_test_fun(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
 * 		declear: anos_task_assert_t anos_test1_assert(void *f_ptr)
 * 		anos_taskmd_t *testTaskmd_ptr;
 * 		testTaskmd_ptr = ANOS_Task_Reg(_ItMask)("TestTask1",
 *												e_tType_resident,
 *												e_tPriority_0,
 *												anos_test_fun,
 *												f_usrPara_ptr,
 *												anos_test1_assert,
 *												f_ptr);
 *		ANOS_Task_Add(_ItMask)(testTaskmd_ptr);
 * 7. 任务时间相关参数不做安全性保证
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "string.h"
#include "anostask.h"
#include "anosmp.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	//* 任务描述符队列 (Taskd)
	// 任务描述符内存池
	static anos_list_t fg_anos_taskdListPool;
	static anos_list_t *fg_anos_taskdListPool_ptr;
	// 优先级 P0 任务队列
	static anos_list_t fg_anos_taskdListP0;
	static anos_list_t *fg_anos_taskdListP0_ptr;
	// 优先级 P1 任务队列
	static anos_list_t fg_anos_taskdListP1;
	static anos_list_t *fg_anos_taskdListP1_ptr;
	// 优先级 P2 任务队列
	static anos_list_t fg_anos_taskdListP2;
	static anos_list_t *fg_anos_taskdListP2_ptr;
	// 优先级 P3 任务队列
	static anos_list_t fg_anos_taskdListP3;
	static anos_list_t *fg_anos_taskdListP3_ptr;
	// 挂起任务队列
	static anos_list_t fg_anos_taskdListSuspend;
	static anos_list_t *fg_anos_taskdListSuspend_ptr;

	//* 任务管理描述符队列 (Taskmd)
	// 任务管理描述符内存池
	static anos_list_t fg_anos_taskmdListPool;
	static anos_list_t *fg_anos_taskmdListPool_ptr;
	// 任务管理描述控制队列
	static anos_list_t fg_anos_taskmdCtrlList;
	static anos_list_t *fg_anos_taskmdCtrlList_ptr;
	// 任务管理描述符查找队列
	static anos_list_t fg_anos_taskmdManageList;
	static anos_list_t *fg_anos_taskmdManageList_ptr;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static anos_taskd_t *anos_taskmd_find_taskd(anos_taskd_t *f_taskdToFind_ptr);
	static anos_taskd_t *anos_taskd_list_find_taskd(anos_list_t *f_taskdListHead_ptr,
													anos_taskd_t *f_taskdToFind_ptr);

/**/ #define anos_taskd_find_p0(f_taskdToFind_ptr) anos_taskd_list_find_taskd(fg_anos_taskdListP0_ptr, (f_taskdToFind_ptr))
/**/ #define anos_taskd_find_p1(f_taskdToFind_ptr) anos_taskd_list_find_taskd(fg_anos_taskdListP1_ptr, (f_taskdToFind_ptr))
/**/ #define anos_taskd_find_p2(f_taskdToFind_ptr) anos_taskd_list_find_taskd(fg_anos_taskdListP2_ptr, (f_taskdToFind_ptr))
/**/ #define anos_taskd_find_p3(f_taskdToFind_ptr) anos_taskd_list_find_taskd(fg_anos_taskdListP3_ptr, (f_taskdToFind_ptr))
/**/ #define anos_taskd_find_suspend(f_taskdToFind_ptr) anos_taskd_list_find_taskd(fg_anos_taskdListSuspend_ptr, (f_taskdToFind_ptr))

	static anos_taskd_t *anos_taskd_list_find_px(anos_taskd_t *f_taskdToFind_ptr);

/**
 * @brief 判断任务是否在池子内
 * @note e_tLocation_pool:e_tStatus_pool
 */
/**/ #define anos_taskd_assert_pool(f_taskdToAssert_ptr) (((f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_pool && \
														   (f_taskdToAssert_ptr)->m_tInfo.m_tStatus == e_tStatus_pool)       \
															  ? ANOS_TRUE                                                    \
															  : ANOS_FALSE)
/**
 * @brief 判断任务是否为刚Alloc出
 * @note e_tLocation_float:e_tStatus_float
 */
/**/ #define anos_taskd_assert_float(f_taskdToAssert_ptr) (((f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_float && \
															(f_taskdToAssert_ptr)->m_tInfo.m_tStatus == e_tStatus_float)       \
															   ? ANOS_TRUE                                                     \
															   : ANOS_FALSE)
/**
 * @brief 判断任务是否在调度器中调度
 * @note e_tLocation_px:e_tStatus_waiting/e_tStatus_running
 */
/**/ #define anos_taskd_assert_px(f_taskdToAssert_ptr) ((((f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_p0 ||  \
														  (f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_p1 ||  \
														  (f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_p2 ||  \
														  (f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_p3) && \
														 ((f_taskdToAssert_ptr)->m_tInfo.m_tStatus == e_tStatus_waiting || \
														  (f_taskdToAssert_ptr)->m_tInfo.m_tStatus == e_tStatus_running))  \
															? ANOS_TRUE                                                    \
															: ANOS_FALSE)
/**
 * @brief 判断任务是否被挂起
 * @note e_tLocation_suspend:e_tStatus_suspend
 */
/**/ #define anos_taskd_assert_suspend(f_taskdToAssert_ptr) (((f_taskdToAssert_ptr)->m_tInfo.m_tLocation == e_tLocation_suspend && \
															  (f_taskdToAssert_ptr)->m_tInfo.m_tStatus == e_tStatus_suspend)       \
																 ? ANOS_TRUE                                                       \
																 : ANOS_FALSE)

	static anos_taskmd_t *anos_taskmd_alloc(void);
	static anos_err_t anos_taskmd_free(anos_taskmd_t *f_taskmd_ptr);

	static anos_taskd_t *anos_taskd_alloc(void);
	static anos_err_t anos_taskd_free(anos_taskd_t *f_taskd_ptr);

	static anos_err_t anos_task_add(anos_taskmd_t *f_taskmd_ptr);
	static anos_err_t anos_task_delete(anos_taskmd_t *f_taskmd_ptr);
	static anos_err_t anos_task_suspend(anos_taskmd_t *f_taskmd_ptr);
	static anos_err_t anos_task_resume(anos_taskmd_t *f_taskmd_ptr);

	static anos_err_t _anos_task_do_init(anos_taskmd_t *f_taskmd_ptr);
	static anos_err_t _anos_task_do_deinit(anos_taskmd_t *f_taskmd_ptr);
	static anos_taskd_t *anos_task_selector_search(void);
	static anos_taskd_t *anos_task_scheduler(void);
	static anos_err_t anos_task_run(anos_taskd_t *f_taskdRun_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	// l0--------------------------*\
		//l0 Task Manage Description
	// l0--------------------------*/

	/**
	 * @brief 申请 Task Manage Description
	 * @return anos_taskmd_t * r_taskmd_ptr
	 */
	static anos_taskmd_t *anos_taskmd_alloc(void)
	{
		anos_list_t *tmp_list_ptr;
		anos_taskmd_t *r_taskmd_ptr;

		if (anos_taskd_list_is_empty(fg_anos_taskmdListPool_ptr))
		{
			LOCAL_PRINTF("ERR: Taskmd Run Out !\n\r");
			return ANOS_NULL;
		}
		uint32_t a = anos_list_count(fg_anos_taskmdListPool_ptr);
		tmp_list_ptr = anos_taskd_list_pop_head(fg_anos_taskmdListPool_ptr);
		uint32_t b = anos_list_count(fg_anos_taskmdListPool_ptr);

		if (tmp_list_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Taskmd Pop Error !\n\r");
			return ANOS_NULL;
		}
		r_taskmd_ptr = anos_taskmd_list_entry(tmp_list_ptr);

		return r_taskmd_ptr;
	}

	/**
	 * @brief 释放 Task Manage Description
	 * @param f_taskmd_ptr 已使用完毕的 taskmd
	 * @return anos_err_t
	 * @note 将已经使用完毕的 taskmd 放回内存池
	 */
	static anos_err_t anos_taskmd_free(anos_taskmd_t *f_taskmd_ptr)
	{
		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Free A null Taskmd !\n\r");
			return ANOS_ERROR;
		}
		f_taskmd_ptr->m_taskd_ptr = ANOS_NULL;
		f_taskmd_ptr->m_tCtrl = e_tCtrl_none;
		// f_taskmd_ptr->m_taskmdNode 保持
		anos_taskmd_list_add_tail(fg_anos_taskmdListPool_ptr, &(f_taskmd_ptr->m_taskmdNode));
		return ANOS_EOK;
	}

	/**
	 * @brief 在管理描述符链表 fg_anos_taskmdManageList 查找Taskd
	 * @param f_taskdToFind_ptr 待查找taskd
	 * @return anos_taskd_t *
	 */
	static anos_taskd_t *anos_taskmd_find_taskd(anos_taskd_t *f_taskdToFind_ptr)
	{
		anos_taskmd_t *tmpCTaskmd_ptr;
		anos_taskmd_t *itTaskmd_ptr;

		if (f_taskdToFind_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_taskmd_find_taskd:Find a Null Taskd Managed!\n\r");
			return ANOS_NULL;
		}

		anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
		{
			if (itTaskmd_ptr->m_taskd_ptr == f_taskdToFind_ptr)
			{
				return itTaskmd_ptr->m_taskd_ptr;
			}
		}
		return ANOS_NULL;
	}

	/**
	 * @brief 在对应 taskd 链表 查找 taskd
	 * @param f_taskdListHead_ptr 要查找的 taskd 链表头
	 * @param f_taskdToFind_ptr 待查找taskd
	 * @return anos_taskd_t *
	 */
	static anos_taskd_t *anos_taskd_list_find_taskd(anos_list_t *f_taskdListHead_ptr,
													anos_taskd_t *f_taskdToFind_ptr)
	{
		anos_taskd_t *tmpCTaskd_ptr;
		anos_taskd_t *itTaskd_ptr;

		if (f_taskdListHead_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Search a Null Taskd List!\n\r");
			return ANOS_NULL;
		}
		if (f_taskdToFind_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Find a Null Taskd Managed!\n\r");
			return ANOS_NULL;
		}

		anos_taskd_list_foreach_entry_safe(f_taskdListHead_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			if (itTaskd_ptr == f_taskdToFind_ptr)
			{
				return itTaskd_ptr;
			}
		}
		return ANOS_NULL;
	}

	/**
	 * @brief 在所有p taskd 链表 查找 taskd
	 * @param f_taskdToFind_ptr 待查找taskd
	 * @return anos_taskd_t *
	 */
	static anos_taskd_t *anos_taskd_list_find_px(anos_taskd_t *f_taskdToFind_ptr)
	{
		anos_taskd_t *rTaskd_ptr;
		rTaskd_ptr = ANOS_NULL;

		rTaskd_ptr = anos_taskd_find_p0(f_taskdToFind_ptr);
		if (rTaskd_ptr != ANOS_NULL)
		{
			return rTaskd_ptr;
		}
		rTaskd_ptr = anos_taskd_find_p1(f_taskdToFind_ptr);
		if (rTaskd_ptr != ANOS_NULL)
		{
			return rTaskd_ptr;
		}
		rTaskd_ptr = anos_taskd_find_p2(f_taskdToFind_ptr);
		if (rTaskd_ptr != ANOS_NULL)
		{
			return rTaskd_ptr;
		}
		rTaskd_ptr = anos_taskd_find_p3(f_taskdToFind_ptr);
		if (rTaskd_ptr != ANOS_NULL)
		{
			return rTaskd_ptr;
		}

		return ANOS_NULL;
	}

	// l0-----------------------*\
		//l0 Task Description
	// l0-----------------------*/

	/**
	 * @brief 申请Taskd
	 * @return anos_taskd_t * r_taskd_ptr
	 * @note 向任务描述符内存池申请一个anos_taskd_t *
	 */
	static anos_taskd_t *anos_taskd_alloc(void)
	{
		anos_list_t *tmp_list_ptr;
		anos_taskd_t *r_taskd_ptr;

		if (anos_taskd_list_is_empty(fg_anos_taskdListPool_ptr))
		{
			LOCAL_PRINTF("ERR: Taskd Run out !\n\r");
			return ANOS_NULL;
		}

		tmp_list_ptr = anos_taskd_list_pop_head(fg_anos_taskdListPool_ptr);
		r_taskd_ptr = anos_taskd_list_entry(tmp_list_ptr);
		if (anos_taskd_assert_pool(r_taskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: Alloc A Taskd Not in Pool!\n\r");
			return ANOS_NULL;
		}
		r_taskd_ptr->m_tInfo.m_tLocation = e_tLocation_float;
		r_taskd_ptr->m_tInfo.m_tStatus = e_tStatus_float;

		return r_taskd_ptr;
	}

	/**
	 * @brief 释放taskd
	 * @param f_taskd_ptr 已使用完毕的taskd
	 * @return anos_err_t
	 * @note 将已经使用完毕的taskd放回内存池
	 * 		.//!(同时会释放本任务注册时的管理描述符)
	 */
	static anos_err_t anos_taskd_free(anos_taskd_t *f_taskd_ptr)
	{
		if (f_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Free A Null Taskd !\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_pool(f_taskd_ptr) == ANOS_TRUE)
		{
			LOCAL_PRINTF("ERR: Free A in Pool Taskd !\n\r");
			return ANOS_ERROR;
		}

		//* 状态清除
		uint32_t ix = 0;
		for (ix = 0; ix < ANOS_TASK_NAME_MAXLEN; ix++)
		{
			f_taskd_ptr->m_tName[ix] = 0;
		}
		// f_taskd_ptr->m_tid 保持
		f_taskd_ptr->m_tType = e_tType_none;
		f_taskd_ptr->m_tPriority = e_tPriority_none;
		f_taskd_ptr->m_tSvcFunPara_ptr = ANOS_NULL;
		f_taskd_ptr->m_tSvcFun_ptr = ANOS_NULL;
		f_taskd_ptr->m_tAssertFunPara_ptr = ANOS_NULL;
		f_taskd_ptr->m_tAssertFun_ptr = ANOS_NULL;
		f_taskd_ptr->m_tInitFun_ptr = ANOS_NULL;
		f_taskd_ptr->m_tInitFunPara_ptr = ANOS_NULL;
		f_taskd_ptr->m_tDeinitFun_ptr = ANOS_NULL;
		f_taskd_ptr->m_tDeinitFunPara_ptr = ANOS_NULL;
		// 删除任务描述符时,同时要将其回指向的用户所拿的对应的任务管理描述符指针中指向自己的指针置空,
		// 切记不能将m_thisTaskmd_ptr置空,这样指向任务管理描述符空间的m_thisTaskmd_ptr就成为野指针
		// 了,会导致这一块任务描述符空间就无法回收了
		f_taskd_ptr->m_thisTaskmd_ptr->m_taskd_ptr = ANOS_NULL;
		// 将用户所拿的任务管理描述符回收
		uint32_t a = anos_list_count(fg_anos_taskmdListPool_ptr);
		anos_taskmd_free(f_taskd_ptr->m_thisTaskmd_ptr);
		uint32_t b = anos_list_count(fg_anos_taskmdListPool_ptr);
		f_taskd_ptr->m_thisTaskmd_ptr = ANOS_NULL;

		f_taskd_ptr->m_tInfo.m_runCnt = 0;
		f_taskd_ptr->m_tInfo.m_start_time = 0;
		f_taskd_ptr->m_tInfo.m_runtime = 0;
		f_taskd_ptr->m_tInfo.m_tStatus = e_tStatus_pool;
		f_taskd_ptr->m_tInfo.m_tLocation = e_tLocation_pool;

		anos_taskd_list_add_tail(fg_anos_taskdListPool_ptr, &(f_taskd_ptr->m_taskdNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 将任务加入对应任务队列中
	 * @param f_taskmd_ptr 存有待加入任务队列的任务描述符的地址的任务管理描述符指针,在加入成功后f_taskmd_ptr需要free掉
	 * @return anos_err_t
	 * @note 将任务加入相应的优先级任务队列,由 Task_Scheduler 调用,不暴露给中断和用户
	 * 		仅可加入 float 任务
	 */
	static anos_err_t anos_task_add(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_taskd_t *tmpTaskd_ptr;
		anos_taskmd_t *r_taskmd_ptr;
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Add a Null Taskmd!\n\r");
			return ANOS_ERROR;
		}

		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Add a Null Taskd!\n\r");
			return ANOS_ERROR;
		}

		if (f_taskmd_ptr->m_tCtrl != e_tCtrl_waitAdd)
		{
			LOCAL_PRINTF("ERR: Add Taskd Ctrl Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_float(tmpTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: Add Taskd Assert Error!\n\r");
			return ANOS_ERROR;
		}

		// 首先检查是否是已经加入的任务
		if (anos_taskmd_find_taskd(tmpTaskd_ptr) != ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Add a Taskd Twice [In Taskmd List]!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc出来的任务管理描述符是要加入到fg_anos_taskmdList中的
		r_taskmd_ptr = anos_taskmd_alloc();
		if (r_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_taskmd_alloc: Taskmd Run Out,add taskmdList fail !\n\r");
			return ANOS_ERROR;
		}
		r_taskmd_ptr->m_taskd_ptr = tmpTaskd_ptr;
		r_taskmd_ptr->m_tCtrl = e_tCtrl_none;
		//* 将管理描述符加入查找队列
		anos_taskmd_list_add_tail(fg_anos_taskmdManageList_ptr, &(r_taskmd_ptr->m_taskmdNode));

		//* 加入任务队列
		switch (tmpTaskd_ptr->m_tPriority)
		{
		case e_tPriority_0:
		{
			tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p0;
			anos_taskd_list_add_tail(fg_anos_taskdListP0_ptr, &(tmpTaskd_ptr->m_taskdNode));
			return ANOS_EOK;
		}
		case e_tPriority_1:
		{
			tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p1;
			anos_taskd_list_add_tail(fg_anos_taskdListP1_ptr, &(tmpTaskd_ptr->m_taskdNode));
			return ANOS_EOK;
		}
		case e_tPriority_2:
		{
			tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p2;
			anos_taskd_list_add_tail(fg_anos_taskdListP2_ptr, &(tmpTaskd_ptr->m_taskdNode));
			return ANOS_EOK;
		}
		case e_tPriority_3:
		{
			tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p3;
			anos_taskd_list_add_tail(fg_anos_taskdListP3_ptr, &(tmpTaskd_ptr->m_taskdNode));
			return ANOS_EOK;
		}

		default:
		{
			LOCAL_PRINTF("ERR: anos_task_add: No Such Priority\n\r");
			return ANOS_ERROR;
		}
		}

		return ANOS_ERROR;
	}

	/**
	 * @brief 将任务描述符从所在队列中删除,回到任务描述符内存池,同
	 * 			时将此任务描述符指针从任务管理链表中删除,回到任务管
	 * 			理描述符内存池
	 * @param f_taskmd_ptr 指向待删除任务描述符指针的任务管理描述符指针
	 * @return anos_err_t
	 * @note 删除任务,由Task_Scheduler使用,不暴露给用户和中断注意不能删
	 * 		除 未注册任务(也就是池子里任务)注意一旦你要将任务描述符删除,
	 * 		后续再想使用,你必须重新Reg,重新拿一个新的用户任务管理描述符
	 * 		指针而不是拿着原来的用户任务管理描述符指针继续使用
	 */
	static anos_err_t anos_task_delete(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_taskmd_t *itTaskmd_ptr;
		anos_taskmd_t *tmpCTaskmd_ptr;

		anos_taskd_t *itTaskd_ptr;
		anos_taskd_t *tmpCTaskd_ptr;

		anos_taskd_t *tmpTaskd_ptr;
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_task_delete:Delete a Null Task\n\r");
			return ANOS_ERROR;
		}

		if (f_taskmd_ptr->m_tCtrl != e_tCtrl_waitDelete)
		{
			LOCAL_PRINTF("ERR: anos_task_delete:Delete Taskd Ctrl Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_pool(tmpTaskd_ptr) == ANOS_TRUE)
		{
			LOCAL_PRINTF("ERR: anos_task_delete:Delete A in Pool Taskd!\n\r");
			return ANOS_ERROR;
		}

		switch (tmpTaskd_ptr->m_tInfo.m_tLocation)
		{
		case e_tLocation_float: // 位置为float,表示该任务描述符还未放在任务管理链表中进行管理即还未add到任务队列中
		{
			// 释放任务描述符
			anos_taskd_free(tmpTaskd_ptr);
			// 无需释放管理查找链表内的管理描述符
			// anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
			// anos_taskmd_free(itTaskmd_ptr);
			break;
		}
		case e_tLocation_p0:
		{
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == tmpTaskd_ptr)
				{
					// 将任务描述符从所在任务链表中删除
					anos_taskd_list_del(fg_anos_taskdListP0_ptr, &(tmpTaskd_ptr->m_taskdNode));
					// 释放任务描述符
					anos_taskd_free(tmpTaskd_ptr);

					// 释放管理查找链表内的管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					anos_taskmd_free(itTaskmd_ptr);
				}
			}
			break;
		}
		case e_tLocation_p1:
		{
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == tmpTaskd_ptr)
				{
					// 将任务描述符从所在任务链表中删除
					anos_taskd_list_del(fg_anos_taskdListP1_ptr, &(tmpTaskd_ptr->m_taskdNode));
					// 释放任务描述符
					anos_taskd_free(tmpTaskd_ptr);

					// 释放管理查找链表内的管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					anos_taskmd_free(itTaskmd_ptr);
				}
			}
			break;
		}
		case e_tLocation_p2:
		{
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == tmpTaskd_ptr)
				{
					// 将任务描述符从所在任务链表中删除
					anos_taskd_list_del(fg_anos_taskdListP2_ptr, &(tmpTaskd_ptr->m_taskdNode));
					// 释放任务描述符
					anos_taskd_free(tmpTaskd_ptr);

					// 释放管理查找链表内的管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					anos_taskmd_free(itTaskmd_ptr);
				}
			}
			break;
		}
		case e_tLocation_p3:
		{
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == tmpTaskd_ptr)
				{
					// 将任务描述符从所在任务链表中删除
					anos_taskd_list_del(fg_anos_taskdListP3_ptr, &(tmpTaskd_ptr->m_taskdNode));
					// 释放任务描述符
					anos_taskd_free(tmpTaskd_ptr);

					// 释放管理查找链表内的管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					anos_taskmd_free(itTaskmd_ptr);
				}
			}
			break;
		}
		case e_tLocation_suspend:
		{
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == tmpTaskd_ptr)
				{
					// 将任务描述符从挂起链表中删除
					anos_taskd_list_del(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
					// 释放任务描述符
					anos_taskd_free(tmpTaskd_ptr);

					// 释放管理查找链表内的管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					anos_taskmd_free(itTaskmd_ptr);
				}
			}
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: anos_task_delete:Delete An Unknow Task!\n\r");
			return ANOS_ERROR;
		}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 改变任务状态并加入挂起队列
	 * @param f_taskmd_ptr 存有待挂起任务描述符指针的任务管理描述符指针
	 * @return anos_err_t
	 * @note
	 */
	static anos_err_t anos_task_suspend(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_taskd_t *tmpTaskd_ptr;
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Suspend a Null Taskd\n\r");
			return ANOS_ERROR;
		}
		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Suspend a Null Taskmd\n\r");
			return ANOS_ERROR;
		}

		if (f_taskmd_ptr->m_tCtrl != e_tCtrl_waitSuspend)
		{
			LOCAL_PRINTF("ERR: Suspend Taskd Ctrl Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_suspend(tmpTaskd_ptr) == ANOS_TRUE)
		{
			return ANOS_EOK; // 重复挂起为合法操作但是直接返回
		}

		switch (tmpTaskd_ptr->m_tInfo.m_tLocation)
		{
		case e_tLocation_p0:
		{
			// 将任务描述符从所在任务链表中删除
			anos_taskd_list_del(fg_anos_taskdListP0_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tLocation_p1:
		{
			// 将任务描述符从所在任务链表中删除
			anos_taskd_list_del(fg_anos_taskdListP1_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tLocation_p2:
		{
			// 将任务描述符从所在任务链表中删除
			anos_taskd_list_del(fg_anos_taskdListP2_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tLocation_p3:
		{
			// 将任务描述符从所在任务链表中删除
			anos_taskd_list_del(fg_anos_taskdListP3_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: Suspend a wrong Location Taskd!\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		// 加入挂起队列,并调整相应的标志位
		anos_taskd_list_add_tail(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
		tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_suspend;
		tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_suspend;
		return ANOS_EOK;
	}

	/**
	 * @brief 改变任务状态并加入对应优先级队列
	 * @param f_taskmd_ptr 存有待恢复任务描述符指针的任务管理描述符指针
	 * @return anos_err_t
	 */
	static anos_err_t anos_task_resume(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_taskd_t *tmp_taskd_ptr;
		anos_taskd_t *tmpTaskd_ptr;
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_task_resume:Resume a Null Taskd\n\r");
			return ANOS_ERROR;
		}

		if (f_taskmd_ptr->m_tCtrl != e_tCtrl_waitResume)
		{
			LOCAL_PRINTF("ERR: anos_task_resume:Taskmd Ctrl Assert Error!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_px(tmpTaskd_ptr) == ANOS_TRUE)
		{
			return ANOS_EOK; // 正在调度的任务被恢复为合法操作但直接返回
		}

		if (anos_taskd_assert_suspend(tmpTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: anos_task_resume:Resume Taskd Assert Error!\n\r");
			return ANOS_ERROR; // 既不是调度中任务也不是挂起任务则报错
		}

		tmp_taskd_ptr = anos_taskmd_find_taskd(tmpTaskd_ptr);
		if (tmp_taskd_ptr != tmpTaskd_ptr)
		{
			LOCAL_PRINTF("ERR: anos_task_resume: Can't Find That Taskd!\n\r");
			return ANOS_ERROR;
		}

		// 加入任务队列
		switch (tmpTaskd_ptr->m_tPriority)
		{
		case e_tPriority_0:
		{
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p0;
			// 将任务描述符从所在任务链表中删除
			anos_taskd_list_del(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
			anos_taskd_list_add_tail(fg_anos_taskdListP0_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tPriority_1:
		{
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p1;
			anos_taskd_list_del(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
			anos_taskd_list_add_tail(fg_anos_taskdListP1_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tPriority_2:
		{
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p2;
			anos_taskd_list_del(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
			anos_taskd_list_add_tail(fg_anos_taskdListP2_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}
		case e_tPriority_3:
		{
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_p3;
			anos_taskd_list_del(fg_anos_taskdListSuspend_ptr, &(tmpTaskd_ptr->m_taskdNode));
			anos_taskd_list_add_tail(fg_anos_taskdListP3_ptr, &(tmpTaskd_ptr->m_taskdNode));
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: anos_task_resume: No Such Priority\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;

		return ANOS_EOK;
	}

	/**
	 * @brief 执行任务初始化
	 * @details 初始化任务管理描述符指定的任务,检查任务描述符的有效性,并在需要时调用任务的初始化函数.
	 *          若任务已初始化或参数无效,则返回错误.
	 *
	 * @param f_taskmd_ptr 任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符,且其 m_taskd_ptr 非空
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 初始化成功
	 *         - \b ANOS_ERROR: 初始化失败(参数无效或任务已初始化)
	 * @note
	 *       - 使用 anos_taskd_assert_float 检查任务是否已初始化,防止重复初始化.
	 *       - 若任务定义了初始化函数(m_tInitFun_ptr 非空),则调用该函数执行初始化逻辑.
	 *       - 错误信息通过 LOCAL_PRINTF 输出,便于调试.
	 */
	static anos_err_t _anos_task_do_init(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r = ANOS_EOK;
		anos_taskd_t *tmpTaskd_ptr = ANOS_NULL;

		if (f_taskmd_ptr == ANOS_NULL || f_taskmd_ptr->m_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _anos_task_do_init Invalid!\n\r");
			return ANOS_ERROR;
		}
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (anos_taskd_assert_float(tmpTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: _anos_task_do_init : Task Invalid Error! [%s]\n\r", tmpTaskd_ptr->m_tName);
			return ANOS_ERROR;
		}

		// 如果有任务初始化函数则执行之
		if (f_taskmd_ptr->m_taskd_ptr->m_tInitFun_ptr != ANOS_NULL)
		{
			f_taskmd_ptr->m_taskd_ptr->m_tInitFun_ptr(f_taskmd_ptr->m_taskd_ptr->m_thisTaskmd_ptr,
													  f_taskmd_ptr->m_taskd_ptr->m_tInitFunPara_ptr);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 执行任务逆初始化
	 * @details 任务管理描述符逆初始化指定的任务,检查任务描述符的有效性,并在需要时调用任务的逆初始化函数.
	 *          若任务未初始化或参数无效,则返回错误.
	 *
	 * @param f_taskmd_ptr 任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符,且其 m_taskd_ptr 非空
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 逆初始化成功
	 *         - \b ANOS_ERROR: 逆初始化失败(参数无效或任务未初始化)
	 * @note
	 *       - 使用 anos_taskd_assert_float 检查任务是否未初始化,防止重复逆初始化.
	 *       - 若任务定义了逆初始化函数(m_tDeinitFun_ptr 非空),则调用该函数执行资源释放逻辑.
	 *       - 错误信息通过 LOCAL_PRINTF 输出,便于调试.
	 */
	static anos_err_t _anos_task_do_deinit(anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r = ANOS_EOK;
		anos_taskd_t *tmpTaskd_ptr = ANOS_NULL;

		if (f_taskmd_ptr == ANOS_NULL || f_taskmd_ptr->m_taskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _anos_task_do_deinit Invalid!\n\r");
			return ANOS_ERROR;
		}
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (anos_taskd_assert_float(tmpTaskd_ptr) == ANOS_TRUE)
		{
			LOCAL_PRINTF("ERR: _anos_task_do_deinit : Task Invalid Error! Error! [%s]\n\r", tmpTaskd_ptr->m_tName);
			return ANOS_ERROR;
		}

		// 如果有任务逆初始化函数先执行之
		if (f_taskmd_ptr->m_taskd_ptr->m_tDeinitFun_ptr != ANOS_NULL)
		{
			f_taskmd_ptr->m_taskd_ptr->m_tDeinitFun_ptr(f_taskmd_ptr->m_taskd_ptr->m_thisTaskmd_ptr,
														f_taskmd_ptr->m_taskd_ptr->m_tDeinitFunPara_ptr);
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 任务选择器搜索函数
	 * @details 遍历任务优先级队列(P0至P3),按优先级顺序查找可运行的任务.
	 *          对每个任务调用其断言函数,检查是否满足运行条件(返回 e_tAssert_run).
	 *          优先返回最高优先级(P0)中满足条件的任务,若无则依次检查较低优先级队列.
	 *          若所有队列中均无可运行任务,返回 ANOS_NULL.
	 *
	 * @return anos_taskd_t*
	 *         - \b 非 NULL: 指向将要执行的任务描述符
	 *         - \b ANOS_NULL: 未找到可运行任务(不视为错误,仅表示无任务需执行)
	 *
	 * @note
	 *       - 任务优先级队列从高到低为 fg_anos_taskdListP0_ptr(P0)至 fg_anos_taskdListP3_ptr(P3).
	 *       - 使用 anos_taskd_list_foreach_entry_safe 宏安全遍历链表,确保遍历过程中链表操作(如删除)不会导致错误.
	 *       - 断言函数(m_tAssertFun_ptr)由任务注册时提供,负责判断任务是否可运行.
	 *       - 函数设计为非阻塞,快速返回结果,适用于实时调度场景.
	 */
	static anos_taskd_t *anos_task_selector_search(void)
	{
		anos_taskd_t *tmpCTaskd_ptr; // 临时任务描述符指针,用于安全遍历
		anos_taskd_t *itTaskd_ptr;	 // 迭代任务描述符指针,用于遍历
		anos_taskd_t *r_taskd_ptr;	 // 返回的任务描述符指针

		// 遍历优先级0任务队列(最高优先级)
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP0_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			if (itTaskd_ptr->m_tAssertFun_ptr(itTaskd_ptr->m_thisTaskmd_ptr,
											  itTaskd_ptr->m_tAssertFunPara_ptr) == e_tAssert_run)
			{
				r_taskd_ptr = itTaskd_ptr;
				return r_taskd_ptr;
			}
		}

		// 遍历优先级1任务队列
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP1_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			if (itTaskd_ptr->m_tAssertFun_ptr(itTaskd_ptr->m_thisTaskmd_ptr,
											  itTaskd_ptr->m_tAssertFunPara_ptr) == e_tAssert_run)
			{
				r_taskd_ptr = itTaskd_ptr;
				return r_taskd_ptr;
			}
		}

		// 遍历优先级2任务队列
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP2_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			if (itTaskd_ptr->m_tAssertFun_ptr(itTaskd_ptr->m_thisTaskmd_ptr,
											  itTaskd_ptr->m_tAssertFunPara_ptr) == e_tAssert_run)
			{
				r_taskd_ptr = itTaskd_ptr;
				return r_taskd_ptr;
			}
		}

		// 遍历优先级3任务队列(最低优先级)
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP3_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			if (itTaskd_ptr->m_tAssertFun_ptr(itTaskd_ptr->m_thisTaskmd_ptr,
											  itTaskd_ptr->m_tAssertFunPara_ptr) == e_tAssert_run)
			{
				r_taskd_ptr = itTaskd_ptr;
				return r_taskd_ptr;
			}
		}

		return ANOS_NULL; // 未找到可运行任务,不视为错误
	}

	/**
	 * @brief 任务调度器
	 * 			查询待增加任务链表和待删除任务链表中是否有任务要增加或者删除
	 * 			有的话则将任务从待增加和待删除中删除,并添加任务和删除任务同时
	 * 			也对任务管理链表进行相应任务的链接和删除,最后选择下次要执行的
	 * 			任务
	 * @return
	 * @note 每个优先级队列轮询每个任务描述符前,先进行执行此函数
	 */
	static anos_taskd_t *anos_task_scheduler(void)
	{
		anos_taskd_t *tmpCTaskd_ptr;
		anos_taskd_t *itTaskd_ptr;
		anos_taskd_t *r_taskd_ptr;

		anos_taskmd_t *itTaskmd_ptr;
		anos_taskmd_t *tmpCTaskmd_ptr;

		//* 遍历管理链表并进行相应任务管理
		anos_taskmd_manage_list_foreach_entry_safe(fg_anos_taskmdCtrlList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
		{
			switch (itTaskmd_ptr->m_tCtrl)
			{
			case e_tCtrl_none:
			{
				LOCAL_PRINTF("CWR: this Taskmd's ctrl type improper, TID[%d]", itTaskmd_ptr->m_taskd_ptr->m_tid);
				break;
			}
			case e_tCtrl_waitSuspend:
			{
				anos_task_suspend(itTaskmd_ptr);
				break;
			}
			case e_tCtrl_waitResume:
			{
				anos_task_resume(itTaskmd_ptr);
				break;
			}
			case e_tCtrl_waitDelete:
			{
				_anos_task_do_deinit(itTaskmd_ptr);
				anos_task_delete(itTaskmd_ptr);
				break;
			}
			case e_tCtrl_waitAdd:
			{
				_anos_task_do_init(itTaskmd_ptr);
				anos_task_add(itTaskmd_ptr);
				break;
			}

			default:
			{
				LOCAL_PRINTF("ERR: this Taskmd's ctrl type Error, TID[%d]", itTaskmd_ptr->m_taskd_ptr->m_tid);
				break;
			}
			}
			anos_taskmd_manage_list_del(fg_anos_taskmdCtrlList_ptr, &(itTaskmd_ptr->m_taskmdNode));
			anos_taskmd_free(itTaskmd_ptr); // 这里free的是用户调用增删挂起恢复操作接口里alloc的任务管理描述符指针
		}

		//* 找下一次要执行的
		r_taskd_ptr = anos_task_selector_search();

		return (r_taskd_ptr);
	}

	// 修改
	/**
	 * @brief 执行确定要执行的任务(f_taskdRun_ptr),并根据任务类型收尾
	 * @param f_taskdRun_ptr 要执行的任务
	 * @return anos_err_t
	 */
	static anos_err_t anos_task_run(anos_taskd_t *f_taskdRun_ptr)
	{
		anos_time_t taskEndTime;

		if (__anos_unlikely(f_taskdRun_ptr == ANOS_NULL))
		{
			LOCAL_PRINTF("ERR: Run an Empty Task\n\r");
			return ANOS_ERROR;
		}

		//* 运行任务(出临界区)
		f_taskdRun_ptr->m_tInfo.m_tStatus = e_tStatus_running;
		f_taskdRun_ptr->m_tInfo.m_start_time = anos_get_gtime_us();
		if (f_taskdRun_ptr->m_tSvcFun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Run Task Svc Fun NULL!\n\r");
			return ANOS_ERROR;
		}
		(f_taskdRun_ptr->m_tSvcFun_ptr)(f_taskdRun_ptr->m_thisTaskmd_ptr, f_taskdRun_ptr->m_tSvcFunPara_ptr);
		taskEndTime = anos_get_gtime_us();
		f_taskdRun_ptr->m_tInfo.m_runtime = taskEndTime - (f_taskdRun_ptr->m_tInfo.m_start_time);
		f_taskdRun_ptr->m_tInfo.m_runCnt++;

		//* 运行完毕(临界区)
		// 常驻任务尾插回本优先级
		f_taskdRun_ptr->m_tInfo.m_tStatus = e_tStatus_waiting;

		_critical_sec_start();
		if (f_taskdRun_ptr->m_tType == e_tType_resident)
		{
			switch (f_taskdRun_ptr->m_tInfo.m_tLocation)
			{
			case e_tLocation_p0:
			{
				anos_taskd_list_del(fg_anos_taskdListP0_ptr, &(f_taskdRun_ptr->m_taskdNode));
				anos_taskd_list_add_tail(fg_anos_taskdListP0_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p1:
			{
				anos_taskd_list_del(fg_anos_taskdListP1_ptr, &(f_taskdRun_ptr->m_taskdNode));
				anos_taskd_list_add_tail(fg_anos_taskdListP1_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p2:
			{
				anos_taskd_list_del(fg_anos_taskdListP2_ptr, &(f_taskdRun_ptr->m_taskdNode));
				anos_taskd_list_add_tail(fg_anos_taskdListP2_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p3:
			{
				anos_taskd_list_del(fg_anos_taskdListP3_ptr, &(f_taskdRun_ptr->m_taskdNode));
				anos_taskd_list_add_tail(fg_anos_taskdListP3_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			default:
			{
				LOCAL_PRINTF("ERR: anos_task_run : Resident Task Location Error\n\r");
				_critical_sec_end();
				return ANOS_ERROR;
				break;
			}
			}
			_critical_sec_end();
			return ANOS_EOK;
		}

		// 自动删除任务
		if (f_taskdRun_ptr->m_tType == e_tType_autoDelete)
		{
			anos_taskmd_t *itTaskmd_ptr;
			anos_taskmd_t *tmpCTaskmd_ptr;
			anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
			{
				if (itTaskmd_ptr->m_taskd_ptr == f_taskdRun_ptr)
				{
					//* 删除任务
					switch (f_taskdRun_ptr->m_tInfo.m_tLocation)
					{
					case e_tLocation_p0:
					{
						_anos_task_do_deinit(itTaskmd_ptr);
						anos_taskd_list_del(fg_anos_taskdListP0_ptr, &(itTaskmd_ptr->m_taskd_ptr->m_taskdNode));
						break;
					}
					case e_tLocation_p1:
					{
						_anos_task_do_deinit(itTaskmd_ptr);
						anos_taskd_list_del(fg_anos_taskdListP1_ptr, &(itTaskmd_ptr->m_taskd_ptr->m_taskdNode));
						break;
					}
					case e_tLocation_p2:
					{
						_anos_task_do_deinit(itTaskmd_ptr);
						anos_taskd_list_del(fg_anos_taskdListP2_ptr, &(itTaskmd_ptr->m_taskd_ptr->m_taskdNode));
						break;
					}
					case e_tLocation_p3:
					{
						_anos_task_do_deinit(itTaskmd_ptr);
						anos_taskd_list_del(fg_anos_taskdListP3_ptr, &(itTaskmd_ptr->m_taskd_ptr->m_taskdNode));
						break;
					}
					default:
					{
						LOCAL_PRINTF("ERR: anos_task_delete: Not Such Taskd In Queue!\n\r");
						_critical_sec_end();
						return ANOS_ERROR;
						break;
					}
					}

					//* 释放任务
					anos_taskd_free(itTaskmd_ptr->m_taskd_ptr);
					//* 从管理链表删除管理描述符
					anos_taskmd_list_del(fg_anos_taskmdManageList_ptr, &(itTaskmd_ptr->m_taskmdNode));
					//* 释放任务管理描述符
					anos_taskmd_free(itTaskmd_ptr);
				}
			}

			_critical_sec_end();
			return ANOS_EOK;
		}

		// 自动挂起任务
		if (f_taskdRun_ptr->m_tType == e_tType_autoSuspend)
		{
			switch (f_taskdRun_ptr->m_tInfo.m_tLocation)
			{
			case e_tLocation_p0:
			{
				anos_taskd_list_del(fg_anos_taskdListP0_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p1:
			{
				anos_taskd_list_del(fg_anos_taskdListP1_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p2:
			{
				anos_taskd_list_del(fg_anos_taskdListP2_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			case e_tLocation_p3:
			{
				anos_taskd_list_del(fg_anos_taskdListP3_ptr, &(f_taskdRun_ptr->m_taskdNode));
				break;
			}
			default:
			{
				LOCAL_PRINTF("ERR: anos_task_run : Auto Suspend Task Location Error\n\r");
				_critical_sec_end();
				return ANOS_ERROR;
				break;
			}
			}

			anos_taskd_list_add_tail(fg_anos_taskdListSuspend_ptr, &(f_taskdRun_ptr->m_taskdNode));
			f_taskdRun_ptr->m_tInfo.m_tLocation = e_tLocation_suspend;
			f_taskdRun_ptr->m_tInfo.m_tStatus = e_tStatus_suspend;
			// anos_task_suspend(f_taskdRun_ptr);
			_critical_sec_end();
			return ANOS_EOK;
		}

		LOCAL_PRINTF("ERR: No Such Task Type!\n\r");
		_critical_sec_end();
		return ANOS_ERROR;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS 任务表初始化
	 * @return anos_err_t
	 * @note
	 * 		1.初始化了四个优先级任务链表
	 * 		2.初始化了一次任务 待增加任务 待删除任务 任务管理链表
	 *      3.初始化了任务和任务管理描述符节点和内存池
	 */
	anos_err_t ANOS_Task_Init(void)
	{
		uint32_t ix;
		anos_taskd_t *tmpTaskd_ptr;
		uint8_t *tmpTaskdAddrU8_ptr;
		anos_taskmd_t *tmpTaskmd_ptr;
		uint8_t *tmpTaskmdAddrU8_ptr;

		ANOS_DASSERT(sizeof(anos_taskd_t) < ANOS_TASKD_PER_SIZE,
					 "ERR: TASKD Size is too Large !\n\r", ANOS_EASSERT); // 要求任务描述符不能超过其存放内存大小
		ANOS_DASSERT(sizeof(anos_taskmd_t) < ANOS_TASKMD_PER_SIZE,
					 "ERR: TASKMD Size is too Large !\n\r", ANOS_EASSERT); // 要求任务管理描述符不能超过其存放内存大小

		// 队列链表头初始化
		fg_anos_taskdListPool_ptr = &fg_anos_taskdListPool; // Taskd池子
		fg_anos_taskdListP0_ptr = &fg_anos_taskdListP0;
		fg_anos_taskdListP1_ptr = &fg_anos_taskdListP1;
		fg_anos_taskdListP2_ptr = &fg_anos_taskdListP2;
		fg_anos_taskdListP3_ptr = &fg_anos_taskdListP3;
		fg_anos_taskdListSuspend_ptr = &fg_anos_taskdListSuspend;

		fg_anos_taskmdListPool_ptr = &fg_anos_taskmdListPool;
		fg_anos_taskmdCtrlList_ptr = &fg_anos_taskmdCtrlList; // Taskmd池子
		fg_anos_taskmdManageList_ptr = &fg_anos_taskmdManageList;

		anos_list_init(fg_anos_taskdListPool_ptr);
		anos_list_init(fg_anos_taskdListP0_ptr);
		anos_list_init(fg_anos_taskdListP1_ptr);
		anos_list_init(fg_anos_taskdListP2_ptr);
		anos_list_init(fg_anos_taskdListP3_ptr);
		anos_list_init(fg_anos_taskdListSuspend_ptr);

		anos_list_init(fg_anos_taskmdListPool_ptr);
		anos_list_init(fg_anos_taskmdCtrlList_ptr);
		anos_list_init(fg_anos_taskmdManageList_ptr);

		// 任务描述符内存池初始化
		if (g_anosTaskd_mpd.m_baseAddr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Task_Init: g_anosTaskd_mpd.m_baseAddr Error\n\r");
			return ANOS_ERROR;
		}
		memset((void *)g_anosTaskd_mpd.m_baseAddr, 0, g_anosTaskd_mpd.m_totalSize);
		tmpTaskdAddrU8_ptr = (uint8_t *)g_anosTaskd_mpd.m_baseAddr;
		for (ix = 0; ix < g_anosTaskd_mpd.m_blockTotalNum; ix++)
		{
			tmpTaskd_ptr = (anos_taskd_t *)tmpTaskdAddrU8_ptr;
			ANOS_LIST_INIT_NODE(&(tmpTaskd_ptr->m_taskdNode));
			tmpTaskd_ptr->m_tid = ix;
			tmpTaskd_ptr->m_tInfo.m_tLocation = e_tLocation_pool;
			tmpTaskd_ptr->m_tInfo.m_tStatus = e_tStatus_pool;
			anos_taskd_list_add_tail(fg_anos_taskdListPool_ptr, &(tmpTaskd_ptr->m_taskdNode));
			tmpTaskdAddrU8_ptr += ANOS_TASKD_PER_SIZE;
		}
		// LOCAL_PRINTF("anos_list_count(fg_anos_taskdListPool_ptr) = %d\n\r", anos_list_count(fg_anos_taskdListPool_ptr));
		if (anos_list_count(fg_anos_taskdListPool_ptr) != ANOS_TASKD_MAXNUM)
		{
			LOCAL_PRINTF("ERR: ANOS_Task_Init: Taskd Pool Error\n\r");
			return ANOS_ERROR;
		}

		LOCAL_PRINTF("INF: ANOS_Task_Init OK!\n\r");

		// 任务管理描述符内存池初始化
		memset((void *)g_anosTaskmd_mpd.m_baseAddr, 0, g_anosTaskmd_mpd.m_totalSize);
		tmpTaskmdAddrU8_ptr = (anos_taskmd_t *)g_anosTaskmd_mpd.m_baseAddr;
		for (ix = 0; ix < g_anosTaskmd_mpd.m_blockTotalNum; ix++)
		{
			tmpTaskmd_ptr = (anos_taskmd_t *)tmpTaskmdAddrU8_ptr;
			ANOS_LIST_INIT_NODE(&(tmpTaskmd_ptr->m_taskmdNode));
			tmpTaskmd_ptr->m_taskd_ptr = ANOS_NULL;
			tmpTaskmd_ptr->m_tCtrl = e_tCtrl_none;
			anos_taskd_list_add_tail(fg_anos_taskmdListPool_ptr, &(tmpTaskmd_ptr->m_taskmdNode));
			tmpTaskmdAddrU8_ptr += ANOS_TASKMD_PER_SIZE;
		}
		if (anos_list_count(fg_anos_taskmdListPool_ptr) != ANOS_TASKMD_MAXNUM)
		{
			LOCAL_PRINTF("ERR: ANOS_TaskManage_Init: TaskManaged Pool Error\n\r");
			return ANOS_ERROR;
		}

		LOCAL_PRINTF("INF: ANOS_TaskManage_Init OK!\n\r");
		return ANOS_EOK;
	}

	/**
	 * @brief ANOS 注册任务(中断启用)
	 * @param f_taskName 任务名称(非唯一,最大31字节)
	 * @param f_taskType 任务类型
	 *        有效参数:
	 *        - \b e_tType_suspend – 单次任务,运行后挂起
	 *        - \b e_tTypeCyclic – 循环任务,持续运行
	 * @param f_priority 任务优先级
	 *        有效参数:
	 *        - \b e_tPriority_0 – 优先级 0(最高优先级)
	 *        - \b e_tPriority_1 – 优先级 1
	 *        - \b e_tPriority_2 – 优先级 2
	 *        - \b e_tPriority_3 – 优先级 3(最低优先级)
	 * @param f_taskServiceFun_ptr 任务服务函数指针,定义任务核心逻辑
	 * @param f_task_fun_param_ptr 任务服务函数参数指针
	 * @param f_taskAssertFun_ptr 任务断言函数指针,用于运行条件检查
	 * @param f_task_assert_fun_param_ptr 任务断言函数参数指针
	 * @param f_tInitFun_ptr 任务初始化函数指针,用于任务初始化逻辑
	 * @param f_tInitFunPara_ptr 任务初始化函数参数指针
	 * @param f_tDeinitFun_ptr 任务逆初始化函数指针,用于资源释放
	 * @param f_tDeinitFunPara_ptr 任务逆初始化函数参数指针
	 * @return r_taskmd_ptr 注册的任务管理描述符指针,指向内存池中的任务管理描述符
	 * @note 任务名称为最多31字节的字符串
	 */
	anos_taskmd_t *ANOS_Task_Reg(uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
								 anos_task_type_t f_taskType,
								 anos_task_priority_t f_priority,
								 anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
								 void *f_task_fun_param_ptr,
								 anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
								 void *f_task_assert_fun_param_ptr,
								 anos_task_init_fun_ptr_t f_tInitFun_ptr,
								 void *f_tInitFunPara_ptr,
								 anos_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
								 void *f_tDeinitFunPara_ptr)
	{
		anos_taskd_t *tmpTaskd_ptr;
		anos_taskmd_t *r_taskmd_ptr;

		ANOS_DASSERT(f_taskType == e_tType_autoSuspend ||
						 f_taskType == e_tType_resident ||
						 f_taskType == e_tType_autoDelete,
					 "ERR: No Sucn Task Type\n\r", ANOS_NULL);
		ANOS_DASSERT(f_priority == e_tPriority_0 ||
						 f_priority == e_tPriority_1 ||
						 f_priority == e_tPriority_2 ||
						 f_priority == e_tPriority_3,
					 "ERR: No Sucn Task Priority\n\r", ANOS_NULL);
		ANOS_DASSERT(f_taskServiceFun_ptr != ANOS_NULL, "ERR: No Task Service Func\n\r", ANOS_NULL);
		ANOS_DASSERT(f_taskAssertFun_ptr != ANOS_NULL, "ERR: No Task Assert Func\n\r", ANOS_NULL);

		tmpTaskd_ptr = anos_taskd_alloc();
		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: Taskd Alloc Error in Reg\n\r");
			return ANOS_NULL;
		}

		// 任务名称可以重复,因为在初始化任务描述符内存池时,每个描述符的tid都是唯一的
		uint32_t ix = 0;
		for (ix = 0; ix < ANOS_TASK_NAME_MAXLEN; ix++)
		{
			if (ix == ANOS_TASK_NAME_MAXLEN - 1 || f_taskName[ix] == '\0')
			{
				tmpTaskd_ptr->m_tName[ix] = '\0';
			}
			else
			{
				tmpTaskd_ptr->m_tName[ix] = f_taskName[ix];
			}
		}

		tmpTaskd_ptr->m_tType = f_taskType;
		tmpTaskd_ptr->m_tPriority = f_priority;
		tmpTaskd_ptr->m_tSvcFun_ptr = f_taskServiceFun_ptr;
		tmpTaskd_ptr->m_tSvcFunPara_ptr = f_task_fun_param_ptr;
		tmpTaskd_ptr->m_tAssertFun_ptr = f_taskAssertFun_ptr;
		tmpTaskd_ptr->m_tAssertFunPara_ptr = f_task_assert_fun_param_ptr;
		tmpTaskd_ptr->m_tInitFun_ptr = f_tInitFun_ptr;
		tmpTaskd_ptr->m_tInitFunPara_ptr = f_tInitFunPara_ptr;
		tmpTaskd_ptr->m_tDeinitFun_ptr = f_tDeinitFun_ptr;
		tmpTaskd_ptr->m_tDeinitFunPara_ptr = f_tDeinitFunPara_ptr;

		// 申请用户所拿的任务管理描述符指针,至此用户的增删挂起恢复操作,都通过这个任务管理描述符指针来操作
		r_taskmd_ptr = anos_taskmd_alloc();
		if (r_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: anos_taskmd_alloc: Taskmd Run Out!\n\r");
			return ANOS_NULL;
		}
		// 任务描述符指针回指用户所拿的任务管理描述符指针,以便在服务函数中删除挂起恢复自己
		tmpTaskd_ptr->m_thisTaskmd_ptr = r_taskmd_ptr;
		r_taskmd_ptr->m_taskd_ptr = tmpTaskd_ptr;

		return r_taskmd_ptr;
	}

	/**
	 * @brief ANOS 注册任务(带临界区保护)
	 * @param f_taskName 任务名称(非唯一,最大31字节)
	 * @param f_taskType 任务类型
	 *        有效参数:
	 *        - \b e_tType_suspend – 单次任务,运行后挂起
	 *        - \b e_tTypeCyclic – 循环任务,持续运行
	 * @param f_priority 任务优先级
	 *        有效参数:
	 *        - \b e_tPriority_0 – 优先级 0(最高优先级)
	 *        - \b e_tPriority_1 – 优先级 1
	 *        - \b e_tPriority_2 – 优先级 2
	 *        - \b e_tPriority_3 – 优先级 3(最低优先级)
	 * @param f_taskServiceFun_ptr 任务服务函数指针,定义任务核心逻辑
	 * @param f_task_fun_param_ptr 任务服务函数参数指针
	 * @param f_taskAssertFun_ptr 任务断言函数指针,用于运行条件检查
	 * @param f_task_assert_fun_param_ptr 任务断言函数参数指针
	 * @param f_tInitFun_ptr 任务初始化函数指针,用于任务初始化逻辑
	 * @param f_tInitFunPara_ptr 任务初始化函数参数指针
	 * @param f_tDeinitFun_ptr 任务逆初始化函数指针,用于资源释放
	 * @param f_tDeinitFunPara_ptr 任务逆初始化函数参数指针
	 * @return r_taskmd_ptr 注册的任务管理描述符指针,指向内存池中的任务管理描述符
	 * @note 任务名称为最多31字节的字符串,调用时屏蔽中断以确保线程安全
	 */
	anos_taskmd_t *ANOS_Task_Reg_ItMask(uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
										anos_task_type_t f_taskType,
										anos_task_priority_t f_priority,
										anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
										void *f_task_fun_param_ptr,
										anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
										void *f_task_assert_fun_param_ptr,
										anos_task_init_fun_ptr_t f_tInitFun_ptr,
										void *f_tInitFunPara_ptr,
										anos_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
										void *f_tDeinitFunPara_ptr)
	{
		anos_taskmd_t *r_taskmd_ptr;

		_critical_sec_start();
		r_taskmd_ptr = ANOS_Task_Reg(f_taskName,
									 f_taskType,
									 f_priority,
									 f_taskServiceFun_ptr,
									 f_task_fun_param_ptr,
									 f_taskAssertFun_ptr,
									 f_task_assert_fun_param_ptr,
									 f_tInitFun_ptr,
									 f_tInitFunPara_ptr,
									 f_tDeinitFun_ptr,
									 f_tDeinitFunPara_ptr);
		_critical_sec_end();
		return r_taskmd_ptr;
	}

	/**
	 * @brief 中断调用,进行任务的添加(只是添加到待处理任务链表中)(It En)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 */
	anos_err_t ANOS_Task_Add(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_taskmd_t *tmpTaskmd_ptr;

		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Add:Add an Empty Taskmd!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tmpTaskmd_ptr = anos_taskmd_alloc();
		if (tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Add:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}
		tmpTaskmd_ptr->m_taskd_ptr = f_taskmd_ptr->m_taskd_ptr;
		tmpTaskmd_ptr->m_tCtrl = e_tCtrl_waitAdd;
		anos_taskmd_manage_list_add_tail(fg_anos_taskmdCtrlList_ptr, &(tmpTaskmd_ptr->m_taskmdNode));
		// 记录操作状态
		f_taskmd_ptr->m_tCtrl = e_tCtrl_waitAdd;
		return ANOS_EOK;
	}

	/**
	 * @brief 用户调用,进行任务的添加(只是添加到待处理任务链表中)(It Mask)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 */
	anos_err_t ANOS_Task_Add_ItMask(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_err_t r;

		_critical_sec_start();
		r = ANOS_Task_Add(f_taskmd_ptr);
		_critical_sec_end();

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: Add Task Error [ItMask]\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 中断调用,进行任务的删除(只是添加到待处理任务链表中)(It En)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note //! 注意:用户的 taskmd 也会被释放(但不在此函数,而是调度到任务删除后再释放)
	 */
	anos_err_t ANOS_Task_Del(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_taskmd_t *tmpTaskmd_ptr;

		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Del:passed an Empty Taskmd!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tmpTaskmd_ptr = anos_taskmd_alloc();
		if (tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Del:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tmpTaskmd_ptr->m_taskd_ptr = f_taskmd_ptr->m_taskd_ptr;
		tmpTaskmd_ptr->m_tCtrl = e_tCtrl_waitDelete;
		anos_taskmd_manage_list_add_tail(fg_anos_taskmdCtrlList_ptr, &(tmpTaskmd_ptr->m_taskmdNode));
		// 记录操作状态
		f_taskmd_ptr->m_tCtrl = e_tCtrl_waitDelete;
		return ANOS_EOK;
	}

	/**
	 * @brief 用户调用,进行任务的删除(只是添加到待处理任务链表中)(It Mask)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 * @note //! 注意:用户的 taskmd 也会被释放(但不在此函数,而是调度到任务删除后再释放)
	 */
	anos_err_t ANOS_Task_Del_ItMask(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_err_t r;

		_critical_sec_start();
		r = ANOS_Task_Del(f_taskmd_ptr);
		_critical_sec_end();

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Del_ItMask:Delete Task Error [ItMask]\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 中断调用 恢复任务 (It En)
	 * @param f_taskd_ptr 待恢复任务
	 * @return anos_err_t
	 * @note 只有被挂起的任务可以恢复,
	 */
	anos_err_t ANOS_Task_Resume(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_taskmd_t *tmpTaskmd_ptr;
		anos_taskd_t *tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;
		if (f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Task_Resume: Resume a Null Taskmd!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_px(tmpTaskd_ptr) == ANOS_TRUE)
		{
			return ANOS_EOK; // 用户恢复正在调度的任务视为合法操作,但直接返回
		}

		if (anos_taskd_assert_suspend(tmpTaskd_ptr) == ANOS_FALSE)
		{
			LOCAL_PRINTF("ERR: ANOS_Task_Resume:Resume a unsuspend Task!\n\r");
			return ANOS_ERROR;
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tmpTaskmd_ptr = anos_taskmd_alloc();
		if (tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Resume:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tmpTaskmd_ptr->m_taskd_ptr = tmpTaskd_ptr;
		tmpTaskmd_ptr->m_tCtrl = e_tCtrl_waitResume;
		anos_taskmd_manage_list_add_tail(fg_anos_taskmdCtrlList_ptr, &(tmpTaskmd_ptr->m_taskmdNode));
		// 记录操作状态
		f_taskmd_ptr->m_tCtrl = e_tCtrl_waitResume;
		return ANOS_EOK;
	}

	/**
	 * @brief 用户调用 恢复任务 (It Mask)
	 * @param f_taskmd_ptr 待恢复任务
	 * @return anos_err_t
	 */
	anos_err_t ANOS_Task_Resume_ItMask(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_err_t r;

		_critical_sec_start();
		r = ANOS_Task_Resume(f_taskmd_ptr);
		_critical_sec_end();

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Resume_ItMask:Resume Task Error [ItMask]\n\r");
			return ANOS_ERROR;
		}

		return r;
	}

	/**
	 * @brief 中断调用 挂起任务 (It En)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 */
	anos_err_t ANOS_Task_Suspend(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_taskmd_t *tmpTaskmd_ptr;
		anos_taskd_t *tmpTaskd_ptr;
		tmpTaskd_ptr = f_taskmd_ptr->m_taskd_ptr;

		if (tmpTaskd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Task_Suspend:Suspend a Null Task!\n\r");
			return ANOS_ERROR;
		}

		if (anos_taskd_assert_suspend(tmpTaskd_ptr) == ANOS_TRUE)
		{
			if (anos_taskd_find_suspend(tmpTaskd_ptr) != ANOS_NULL)
			{
				return ANOS_EOK; // 如果此任务本来就是挂起的则不操作
			}
			else
			{
				LOCAL_PRINTF("ERR: ANOS_Task_Suspend:Resuspend But NO Such Taskd In Suspend List!\n\r");
				return ANOS_ERROR; // 本来就是挂起任务却在挂起队列中找不到
			}
		}

		// 这里alloc的任务管理描述符指针是用来在调度器中进行相应处理的,处理完相应操作后,调度器会删除
		tmpTaskmd_ptr = anos_taskmd_alloc();
		if (tmpTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Suspend:alloc taskmd_ptr fail!\n\r");
			return ANOS_ERROR;
		}

		tmpTaskmd_ptr->m_tCtrl = e_tCtrl_waitSuspend;
		tmpTaskmd_ptr->m_taskd_ptr = tmpTaskd_ptr;
		// tmpTaskmd_ptr->m_taskmdNode
		anos_taskmd_manage_list_add_tail(fg_anos_taskmdCtrlList_ptr, &(tmpTaskmd_ptr->m_taskmdNode));
		// 记录操作状态
		f_taskmd_ptr->m_tCtrl = e_tCtrl_waitSuspend;
		return ANOS_EOK;
	}

	/**
	 * @brief 用户调用 挂起任务 (It Mask)
	 * @param f_taskmd_ptr 用户所拿的任务管理描述符指针,用来copy一个暂时的任务管理描述符指针,以添加到待处理任务链表中
	 * @return anos_err_t
	 */
	anos_err_t ANOS_Task_Suspend_ItMask(anos_taskmd_t *const f_taskmd_ptr)
	{
		anos_err_t r;

		_critical_sec_start();
		r = ANOS_Task_Suspend(f_taskmd_ptr);
		_critical_sec_end();

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR:ANOS_Task_Suspend_ItMask:Suspend Task Error [ItMask]\n\r");
			return ANOS_ERROR;
		}

		return r;
	}

	/**
	 * @brief 任务分配器
	 * @return anos_err_t
	 * @note 根据调度结果运行任务,其中任务调度部分进行了中断屏蔽
	 */
	anos_err_t ANOS_Task_Dispatch(void)
	{
		anos_taskd_t *nextRun_ptr;

		_critical_sec_start();
		nextRun_ptr = anos_task_scheduler();
		_critical_sec_end();

		if (nextRun_ptr == ANOS_NULL)
		{
			// 没有要执行的任务
			// LOCAL_PRINTF("DBG: ANOS_Task_Dispatch: Return!\n\r"); // 非测试时注释
			// ANOS_Task_ManageList_Info_Print();					  // 非测试时注释
			// ANOS_Task_SuspendList_Info_Print();					  // 非测试时注释
			return ANOS_EOK;
		}
		anos_task_run(nextRun_ptr);
		// LOCAL_PRINTF("DBG: ANOS_Task_Dispatch: Finish!\n\r"); // 非测试时注释
		// ANOS_Task_ManageList_Info_Print();					  // 非测试时注释
		// ANOS_Task_SuspendList_Info_Print();					  // 非测试时注释
		return ANOS_EOK;
	}

	/**
	 * @brief 任务完整信息输出
	 * @param f_taskd_ptr 待输出信息任务指针
	 */
	void ANOS_Task_Full_Info_Dump(const anos_taskd_t *const f_taskd_ptr)
	{
		LOCAL_PRINTF("| taskName | tid | priority | taskType | runCnt | runtime | start_time | task_Location | taskStatus\n\r");
		LOCAL_PRINTF("%-10s ", f_taskd_ptr->m_tName);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tid);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tPriority);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tType);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tInfo.m_runCnt);
		LOCAL_PRINTF("%-10d(us) ", (uint32_t)f_taskd_ptr->m_tInfo.m_runtime);
		LOCAL_PRINTF("%-10d(us) ", (uint32_t)f_taskd_ptr->m_tInfo.m_start_time);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tInfo.m_tLocation);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tInfo.m_tStatus);
		LOCAL_PRINTF("\n\r");
	}
	/**
	 * @brief 任务简单信息输出
	 * @param f_taskd_ptr 待输出信息任务指针
	 */
	void ANOS_Task_Sample_Info_Print(const anos_taskd_t *const f_taskd_ptr)
	{
		LOCAL_PRINTF("| taskName | tid | priority | taskType | runCnt \n\r");
		LOCAL_PRINTF("%-10s ", f_taskd_ptr->m_tName);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tid);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tPriority);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tType);
		LOCAL_PRINTF("%-10d ", (uint32_t)f_taskd_ptr->m_tInfo.m_runCnt);
		LOCAL_PRINTF("\n\r");
	}

	void ANOS_Task_SuspendList_Info_Print(void)
	{
		anos_taskd_t *itTaskd_ptr;
		anos_taskd_t *tmpCTaskd_ptr;
		LOCAL_PRINTF("anos_taskListSuspend:--->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListSuspend_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			// LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("\n\r");
	}

	void ANOS_Task_ManageList_Info_Print(void)
	{
		anos_taskmd_t *itTaskmd_ptr;
		anos_taskmd_t *tmpCTaskmd_ptr;
		LOCAL_PRINTF("anos_taskmdList:-------->\n\r");
		anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
		{
			// LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskmd_ptr->m_taskd_ptr);
		}

		LOCAL_PRINTF("\n\r");
	}

	/**
	 * @brief 所有队列内任务信息输出
	 */
	void ANOS_Task_Sample_Info_Dump_All(void)
	{
		anos_taskd_t *itTaskd_ptr;
		anos_taskd_t *tmpCTaskd_ptr;

		anos_taskmd_t *itTaskmd_ptr;
		anos_taskmd_t *tmpCTaskmd_ptr;

		LOCAL_PRINTF("Task Info:\n\r");
		LOCAL_PRINTF("|        List Name      | taskName | tid | priority | taskType |\n\r");

		LOCAL_PRINTF("anos_taskListP0:-------->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP0_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskListP1:-------->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP1_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskListP2:-------->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP2_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskListP3:-------->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListP3_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskListSuspend:--->\n\r");
		anos_taskd_list_foreach_entry_safe(fg_anos_taskdListSuspend_ptr, itTaskd_ptr, tmpCTaskd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskdListManage:--->\n\r");
		anos_taskmd_manage_list_foreach_entry_safe(fg_anos_taskmdCtrlList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskd_ptr);
		}

		LOCAL_PRINTF("anos_taskmdList:-------->\n\r");
		anos_taskmd_list_foreach_entry_safe(fg_anos_taskmdManageList_ptr, itTaskmd_ptr, tmpCTaskmd_ptr)
		{
			LOCAL_PRINTF("                        |");
			ANOS_Task_Sample_Info_Print(itTaskmd_ptr->m_taskd_ptr);
		}

		LOCAL_PRINTF("\n\r");
		return;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
