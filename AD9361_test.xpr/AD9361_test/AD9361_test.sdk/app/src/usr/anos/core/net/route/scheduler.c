
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004-2009, the olsr.org team - see HISTORY file
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in
 *   the documentation and/or other materials provided with the
 *   distribution.
 * * Neither the name of olsr.org, olsrd nor the names of its
 *   contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * Visit http://www.olsr.org for more information.
 *
 * If you find this software useful feel free to make a donation
 * to the project. For more information see the website or contact
 * the copyright holders.
 *
 */

#include "scheduler.h"
// #include "log.h"
#include "link_set.h"
#include "olsr.h"
#include "olsr_cookie.h"
// #include "net_os.h"
#include "mpr_selector_set.h"
#include "common/list.h"
#include <unistd.h>
#include <assert.h>

#ifdef _WIN32
#define close(x) closesocket(x)
#endif /* _WIN32 */

/* Timer data, global. Externed in scheduler.h */
extern uint32_t g_olsrNowTime; /* relative time compared to startup (in milliseconds */
struct timeval first_tv;	   /* timevalue during startup */
struct timeval last_tv;		   /* timevalue used for last olsr_times() calculation */

/* Hashed root of all timers */
static struct list_node timer_wheel[TIMER_WHEEL_SLOTS];
uint32_t timer_last_run; /* remember the last timeslot walk */

/* Memory cookie for the block based memory manager */
static struct olsr_cookie_info *timer_mem_cookie = NULL;

/* Head of all OLSR used sockets */
static struct list_node socket_head = {&socket_head, &socket_head};

/* Head of all OLSR used rcv node */
static struct list_node rcv_head = {&rcv_head, &rcv_head};

/* Prototypes */
// static void walk_timers(uint32_t *);
static uint32_t calc_jitter(unsigned int rel_time, uint8_t jitter_pct, unsigned int random_val);

/**
 * Add a socket and handler to the socketset
 * beeing used in the main select(2) loop
 * in listen_loop
 *
 *@param pf_pr the processing function
 *@param pf_imm the (immediate) processing function
 *@param data the data pointer for the processing function
 *@param flags the flags for the processing function
 */
void add_olsr_rcv(rcv_handler_func pf_pr, rcv_handler_func pf_imm, void *data, unsigned int flags)
{
	struct olsr_rcv_entry *new_entry;
	if (pf_pr == NULL && pf_imm == NULL)
	{
		OLSR_PRINTF(1, "Bogus socket entry - not registering...");
		return;
	}

	new_entry->process_immediate = pf_imm;
	new_entry->process_pollrate = pf_pr;
	new_entry->data = data;
	new_entry->flags = flags;

	list_node_init(&new_entry->rcv_node);
	list_add_before(&rcv_head, &new_entry->rcv_node);
}

/**
 * Add a socket and handler to the socketset
 * beeing used in the main select(2) loop
 * in listen_loop
 *
 *@param fd the socket
 *@param pf_pr the processing function
 *@param pf_imm the (immediate) processing function
 *@param data the data pointer for the processing function
 *@param flags the flags for the processing function
 */
void add_olsr_socket(int fd, socket_handler_func pf_pr, socket_handler_func pf_imm, void *data, unsigned int flags)
{
	struct olsr_socket_entry *new_entry;

	if (fd < 0 || (pf_pr == NULL && pf_imm == NULL))
	{
		OLSR_PRINTF(1, "Bogus socket entry - not registering...");
		return;
	}
	OLSR_PRINTF(3, "Adding OLSR socket entry %d\n\r", fd);

	new_entry = olsr_malloc(sizeof(*new_entry), "Socket entry");

	new_entry->fd = fd;
	new_entry->process_immediate = pf_imm;
	new_entry->process_pollrate = pf_pr;
	new_entry->data = data;
	new_entry->flags = flags;

	/* Queue */
	list_node_init(&new_entry->socket_node);
	list_add_before(&socket_head, &new_entry->socket_node);
}

/**
 * Remove a socket and handler to the socketset
 * beeing used in the main select(2) loop
 * in listen_loop
 *
 *@param fd the socket
 *@param pf_pr the processing function
 *@param pf_imm the (immediate) processing function
 */
int remove_olsr_socket(int fd, socket_handler_func pf_pr, socket_handler_func pf_imm)
{
	struct olsr_socket_entry *entry;

	if (fd < 0 || (pf_pr == NULL && pf_imm == NULL))
	{
		OLSR_PRINTF(1, "Bogus socket entry - not processing...");
		return 0;
	}
	OLSR_PRINTF(3, "Removing OLSR socket entry %d\n\r", fd);

	OLSR_FOR_ALL_SOCKETS(entry)
	{
		if (entry->fd == fd && entry->process_immediate == pf_imm && entry->process_pollrate == pf_pr)
		{
			/* just mark this node as "deleted", it will be cleared later at the end of handle_fds() */
			entry->process_immediate = NULL;
			entry->process_pollrate = NULL;
			entry->flags = 0;
			return 1;
		}
	}
	OLSR_FOR_ALL_SOCKETS_END(entry);
	return 0;
}

void enable_olsr_socket(int fd, socket_handler_func pf_pr, socket_handler_func pf_imm, unsigned int flags)
{
	struct olsr_socket_entry *entry;

	OLSR_FOR_ALL_SOCKETS(entry)
	{
		if (entry->fd == fd && entry->process_immediate == pf_imm && entry->process_pollrate == pf_pr)
		{
			entry->flags |= flags;
		}
	}
	OLSR_FOR_ALL_SOCKETS_END(entry);
}

void disable_olsr_socket(int fd, socket_handler_func pf_pr, socket_handler_func pf_imm, unsigned int flags)
{
	struct olsr_socket_entry *entry;

	OLSR_FOR_ALL_SOCKETS(entry)
	{
		if (entry->fd == fd && entry->process_immediate == pf_imm && entry->process_pollrate == pf_pr)
		{
			entry->flags &= ~flags;
		}
	}
	OLSR_FOR_ALL_SOCKETS_END(entry);
}

/**
 * Close and free all sockets.
 */
void olsr_flush_sockets(void)
{
	struct olsr_socket_entry *entry;

	OLSR_FOR_ALL_SOCKETS(entry)
	{
		close(entry->fd);
		list_remove(&entry->socket_node);
		free(entry);
	}
	OLSR_FOR_ALL_SOCKETS_END(entry);
}

/**
 * Main scheduler event loop. Polls at every
 * sched_poll_interval and calls all functions
 * that are timed out or that are triggered.
 * Also calls the olsr_process_changes()
 * function at every poll.
 *
 * @return nada
 */
// 没用
void __attribute__((noreturn))
olsr_scheduler(void)
{
	OLSR_PRINTF(1, "Scheduler started - polling every %d ms\n\r", (int)(olsr_cnf->pollrate * 1000));

	/* Main scheduler loop */
	while (true)
	{
		uint32_t next_interval;

		/*
		 * Update the global timestamp. We are using a non-wallclock timer here
		 * to avoid any undesired side effects if the system clock changes.
		 */

		// g_olsrNowTime = olsr_times();
		g_olsrNowTime = anos_get_ktime_accu_ms();
		next_interval = GET_TIMESTAMP(olsr_cnf->pollrate * 1000);

		/* Read incoming data */

		// olsr_input();

		// poll_sockets();

		/* Process timers */
		// walk_timers(&timer_last_run);

		/* Update */
		olsr_process_changes(ANOS_NULL, ANOS_NULL);

		/* Check for changes in topology */
		if (link_changes)
		{
			increase_local_ansn();
			OLSR_PRINTF(3, "ANSN UPDATED %d\n\r\n\r", get_local_ansn());
			link_changes = false;
		}
	}
}

/**
 * Decrement a relative timer by a random number range.
 *
 * @param rel_time the relative timer expressed in units of milliseconds.
 * @param jitter_pct the jitter in percent
 * @param random_val cached result of random() at system init.
 * @return the absolute timer in system clock tick units
 */
static uint32_t
calc_jitter(unsigned int rel_time, uint8_t jitter_pct, unsigned int random_val)
{
	unsigned int jitter_time;

	/*
	 * No jitter or, jitter larger than 99% does not make sense.
	 * Also protect against overflows resulting from > 25 bit timers.
	 */
	if (jitter_pct == 0 || jitter_pct > 99 || rel_time > (1 << 24))
	{
		return GET_TIMESTAMP(rel_time);
	}

	/*
	 * Play some tricks to avoid overflows with integer arithmetic.
	 */
	jitter_time = (jitter_pct * rel_time) / 100;
	jitter_time = random_val / (1 + RAND_MAX / (jitter_time + 1));

	OLSR_PRINTF(3, "TIMER: jitter %u%% rel_time %ums to %ums\n\r", jitter_pct, rel_time, rel_time - jitter_time);

	return GET_TIMESTAMP(rel_time - jitter_time);
}

/**
 * Init datastructures for maintaining timers.
 */
void olsr_init_route_timers(void)
{
	int idx;

	OLSR_PRINTF(3, "Initializing scheduler.\n\r");

	g_olsrNowTime = anos_get_ktime_accu_ms();
	// g_olsrNowTime = olsr_times();
	/*
	 * Reset the last timer run.
	 */
	timer_last_run = g_olsrNowTime;

	/* Allocate a cookie for the block based memeory manager. */
	timer_mem_cookie = olsr_alloc_cookie("timer_entry", OLSR_COOKIE_TYPE_MEMORY);
	olsr_cookie_set_memory_size(timer_mem_cookie, sizeof(anos_tw_taskd_t));
}

/**
 * Stop and delete all timers.
 */
void olsr_flush_timers(void)
{
	struct list_node *timer_head_node;
	unsigned int wheel_slot = 0;

	for (wheel_slot = 0; wheel_slot < TIMER_WHEEL_SLOTS; wheel_slot++)
	{
		timer_head_node = &timer_wheel[wheel_slot & TIMER_WHEEL_MASK];

		/* Kill all entries hanging off this hash bucket. */
		while (!list_is_empty(timer_head_node))
		{
			ANOS_Tw_Task_Del_ItMask(list2timer(timer_head_node->next)->m_thisTwTaskmd_ptr);
		}
	}
}

/**
 * Format an relative non-wallclock system time string.
 * May be called upto 4 times in a single printf() statement.
 * Displays millisecond resolution.
 *
 * @param clk absolute time expressed in clockticks
 * @return buffer to a formatted system time string.
 */
const char *
olsr_clock_string(uint32_t clk)
{
	static char buf[sizeof("00:00:00.000")];

	/* On most systems a clocktick is a 10ms quantity. */
	unsigned int msec = clk % 1000;
	unsigned int sec = clk / 1000;

	snprintf(buf, sizeof(buf), "%02u:%02u:%02u.%03u", sec / 3600, (sec % 3600) / 60, (sec % 60), (msec % MSEC_PER_SEC));

	return buf;
}

/**
 * Start a new timer.
 *
 * @param rel_time relative time expressed in milliseconds
 * @param jitter_pct jitter expressed in percent
 * @param periodical true for a repeating timer, false for a one-shot timer
 * @param cb_func timer callback function
 * @param context context for the callback function
 * @param ci timer cookie
 * @return a pointer to the created entry
 */
// anos_tw_taskd_t *
// olsr_start_timer(unsigned int rel_time,
//                  uint8_t jitter_pct, bool periodical, timer_cb_func cb_func, void *context, struct olsr_cookie_info *ci)
//{
//   anos_tw_taskd_t *timer;
//
//   if (ci == NULL) {
//     ci = def_timer_ci;
//   }
//   assert(cb_func);
//
//   timer = olsr_cookie_malloc(timer_mem_cookie);
//
//   /*
//    * Compute random numbers only once.
//    */
//   if (!timer->timer_random) {
//     timer->timer_random = random();
//   }
//
//   /* Fill entry */
//   timer->timer_clock = calc_jitter(rel_time, jitter_pct, timer->timer_random);
//   timer->timer_cb = cb_func;
//   timer->timer_cb_context = context;
//   timer->timer_jitter_pct = jitter_pct;
//   timer->timer_flags = OLSR_TIMER_RUNNING;
//
//   /* The cookie is used for debugging to traceback the originator */
//   timer->timer_cookie = ci;
//   olsr_cookie_usage_incr(ci->ci_id);
//
//   /* Singleshot or periodical timer ? */
//   timer->timer_period = periodical ? rel_time : 0;
//
//   /*
//    * Now insert in the respective timer_wheel slot.
//    */
//
//   /*
//    * nos_timer_start(timer);
//    */
//   list_add_before(&timer_wheel[timer->timer_clock & TIMER_WHEEL_MASK], &timer->timer_list);
//
//   // OLSR_PRINTF(7, "TIMER: start %s timer %p firing in %s, ctx %p\n\r",
//   // ci->ci_name, timer, olsr_clock_string(timer->timer_clock), context);
//
//   return timer;
// }

/**
 * Delete a timer.
 *
 * @param timer the timer_entry that shall be removed
 */
// void
// olsr_stop_timer(anos_tw_taskd_t *timer)
//{
//   /* It's okay to get a NULL here */
//   if (!timer) {
//     return;
//   }
//
//   assert(timer->timer_cookie);     /* we want timer cookies everywhere */
//
//   OLSR_PRINTF(7, "TIMER: stop %s timer %p, ctx %p\n\r",
//               timer->timer_cookie->ci_name, timer, timer->timer_cb_context);
//
//
//   /*
//    * Carve out of the existing wheel_slot and free.
//    */
//   list_remove(&timer->timer_list);
//   timer->timer_flags &= ~OLSR_TIMER_RUNNING;
//   olsr_cookie_usage_decr(timer->timer_cookie->ci_id);
//
//   olsr_cookie_free(timer_mem_cookie, timer);
// }

/**
 * Change a timer_entry.
 *
 * @param timer timer_entry to be changed.
 * @param rel_time new relative time expressed in units of milliseconds.
 * @param jitter_pct new jitter expressed in percent.
 * @param periodical true for a repeating timer, false for a one-shot timer
 */
// void
// olsr_change_timer(anos_tw_taskd_t *timer, unsigned int rel_time, uint8_t jitter_pct, bool periodical)
// {
//  /* Sanity check. */
//  if (!timer) {
//    return;
//  }

//  assert(timer->timer_cookie);     /* we want timer cookies everywhere */

//  /* Singleshot or periodical timer ? */
//  timer->timer_period = periodical ? rel_time : 0;

//  timer->timer_clock = calc_jitter(rel_time, jitter_pct, timer->timer_random);
//  timer->timer_jitter_pct = jitter_pct;

//  /*
//   * Changes are easy: Remove timer from the exisiting timer_wheel slot
//   * and reinsert into the new slot.
//   */
//  list_remove(&timer->timer_list);
//  list_add_before(&timer_wheel[timer->timer_clock & TIMER_WHEEL_MASK], &timer->timer_list);

//  OLSR_PRINTF(7, "TIMER: change %s timer %p, firing to %s, ctx %p\n\r",
//             timer->timer_cookie->ci_name, timer, olsr_clock_string(timer->timer_clock), timer->timer_cb_context);
// }

/*
 * This is the one stop shop for all sort of timer manipulation.
 * Depending on the paseed in parameters a new timer is started,
 * or an existing timer is started or an existing timer is
 * terminated.
 */
// // 该函数是一个多功能的定时器管理工具,根据参数的不同,它可以执行不同的操作(如创建 修改或删除定时器).
// // 它旨在简化定时器的使用,提供统一的接口.
// // 这里的最后一个参数cookie是操作系统版olsr自带的定时器池的cookies
// // 现在我们用的是自己制作的时间轮定时器,所以不用自带的定时器资源
// void anos_set_timer(anos_tw_taskd_t **timer_pptr,
//                     uint32_t rel_time,
//                     uint8_t jitter_pct, bool periodical, anos_tw_task_svc_fun_ptr_t timer_fn, void *context, struct olsr_cookie_info *cookie)
// {
//   anos_tw_taskmd_t *timer_md_ptr;
//   // 解引用二级指针,得到的是链路条目中的链路定时器,如果是初始化阶段,这个链路定时器可能是个空指针,所以要做判断
//   timer_md_ptr = (*timer_pptr)->m_thisTwTaskmd_ptr;

//   if (cookie == ANOS_NULL)
//   {
//     cookie = def_timer_ci;
//   }

//   if (rel_time == 0) // 如果相对时间为0,表示删除该定时器
//   {
//     /* No good future time provided, kill it. */
//     if ((*timer_pptr) == ANOS_NULL)
//     {
//       LOCAL_PRINTF("ERR:anos_set_timer:*timer_ptr is nullptr.\n\r");
//       return;
//     }
//     ANOS_Tw_Task_Del_ItMask(timer_md_ptr);
//     *timer_pptr = ANOS_NULL;
//   }
//   else if ((*timer_pptr) == ANOS_NULL) // 相对时间不为0,且定时器不存在,表示创建定时器
//   {
//     /* No timer running, kick it. */
//     *timer_pptr = anos_olsr_start_timer(rel_time, periodical, timer_fn, context);
//   }
//   else // 相对时间不为0,且定时器存在,重新刷新配置定时器
//   {
//     // olsr_change_timer(*timer_ptr, rel_time, jitter_pct, periodical);
//     // nos_timer_resetstart(*timer_ptr, rel_time * 1000);
//     // 链路更新的第二次,因为是oneshot,所以这此reset后,可能在下一路reset之前,这个定时器就已经消失了
//     anos_olsr_change_timer(*timer_pptr, rel_time, periodical);

//     // nos_timer_start(*timer_ptr);
//   }
// }

// anos_tw_taskd_t *anos_olsr_start_timer(uint32_t rel_time,
//                                        bool periodical, anos_tw_task_svc_fun_ptr_t cb_func, void *context)
// {
//   static uint32_t set_timer_count = 0;
//   anos_time_t period_time;
//   anos_tw_taskmd_t *olsr_timer_md_ptr;
//   anos_err_t r;
//   uint8_t buffer[32]; // 用于存储生成的字符串

//   // 使用 snprintf 将变量插入字符串
//   snprintf(buffer, sizeof(buffer), "olsr timer[%d]", set_timer_count++);

//   period_time = periodical ? rel_time : 0;
//   olsr_timer_md_ptr = ANOS_Tw_Task_Reg_ItMask(buffer, cb_func, context, (anos_tick_t)anos_absolute_ms_to_tick(rel_time), (anos_tick_t)anos_absolute_ms_to_tick(period_time));
//   if (olsr_timer_md_ptr == ANOS_NULL)
//   {
//     LOCAL_PRINTF("ERR:anos_olsr_start_timer:olsr_timer_md_ptr run out.\n\r");
//     return ANOS_NULL;
//   }
//   r = ANOS_Tw_Task_Add_ItMask(olsr_timer_md_ptr);
//   if (r != ANOS_EOK)
//   {
//     LOCAL_PRINTF("ERR:anos_olsr_start_timer:add task fail.\n\r");
//     return olsr_timer_md_ptr->m_twTaskd_ptr;
//   }

//   return olsr_timer_md_ptr->m_twTaskd_ptr;
// }

// void anos_olsr_change_timer(anos_tw_taskd_t *olsr_timer_d_ptr, uint32_t rel_time, bool periodical)
// {
//   anos_time_t period_time;
//   anos_tw_taskmd_t *olsr_timer_md_ptr;

//   if (olsr_timer_d_ptr == ANOS_NULL)
//   {
//     LOCAL_PRINTF("WAR:anos_olsr_change_timer:*timer_ptr is nullptr,but it may be Sanity.\n\r");
//     return;
//   }
//   olsr_timer_md_ptr = olsr_timer_d_ptr->m_thisTwTaskmd_ptr;
//   if (olsr_timer_md_ptr == ANOS_NULL)
//   {
//     LOCAL_PRINTF("ERR:anos_olsr_change_timer:*timer_md_ptr is nullptr.\n\r");
//     return;
//   }
//   period_time = periodical ? rel_time : 0;
//   ANOS_Tw_Task_Reset_ItMask(olsr_timer_md_ptr, (anos_tick_t)anos_absolute_ms_to_tick(rel_time), (anos_tick_t)anos_absolute_ms_to_tick(period_time));
// }

// // 该函数是一个多功能的定时器管理工具,根据参数的不同,它可以执行不同的操作(如创建 修改或删除定时器).
// // 它旨在简化定时器的使用,提供统一的接口.
// // 这里的最后一个参数cookie是操作系统版olsr自带的定时器池的cookies
// // 现在我们用的是自己制作的时间轮定时器,所以不用自带的定时器资源
// void anos_set_timer(software_olsr_timer_t *timer_ptr,
//                     uint32_t rel_time,
//                     uint8_t jitter_pct,
//                     bool periodical,
//                     olsr_timer_func_ptr timer_fn,
//                     void *context,
//                     void *f_backoff_ptr,
//                     olsr_backptr_type f_backptr_type,
//                     struct olsr_cookie_info *cookie)
// {
//   olsr_timer_func_ptr timer_CallBack_Func;
//   olsr_timer_status timer_status;

//   if (ANOS_NULL == timer_ptr)
//   {
//     LOCAL_PRINTF("ERR:anos_set_timer:timer_ptr is nullptr.\n\r");
//     return;
//   }
//   _critical_sec_start();
//   timer_CallBack_Func = timer_ptr->m_ocallbackPara_ptr;

//   timer_status = timer_ptr->m_status;

//   if (cookie == ANOS_NULL)
//   {
//     cookie = def_timer_ci;
//   }

//   if (0 == rel_time) // 如果相对时间为0,表示删除该定时器
//   {
//     /* No good future time provided, kill it. */
//     ANOS_Olsr_Timer_Del(timer_ptr);
//     _critical_sec_end();
//     return;
//   }
//   // 这里为何判断olsr定时器的回调函数指针是否为空,因为现在的olsr定时器都是以类型嵌套在大的描述符里,
//   // 所以该指针的内容一定存在,所以只能以回调函数指针是否为空来判断,那这样就要求每次真正del后要将定时器描述符置0
//   else if (ANOS_NULL == timer_CallBack_Func) // 相对时间不为0,且定时器不存在,表示创建定时器
//   {
//     /* No timer running, kick it. */
//     anos_olsr_start_timer(timer_ptr, rel_time, periodical, timer_fn, context, f_backoff_ptr, f_backptr_type);
//     _critical_sec_end();
//     return;
//   }
//   else // 相对时间不为0,且定时器存在,重新刷新配置定时器,由于现在的定时器类型资源是嵌套在外部的结构体中,Del定时器后,我们并不会对定时器的内部数据重新进行初始化,只会将status置为e_olsr_timer_deleted
//   {

//     // 不能单看回调函数指针是否为空,因为有可能是已经del的定时器,并不会将定时器的回调函数指针置空,所以还需在此基础上进一步判断该定时器是否是已经删除的
//     if (e_olsr_timer_running == timer_status)
//     {
//       anos_olsr_change_timer(timer_ptr, rel_time, periodical);
//     }
//   }
//   _critical_sec_end();
// }

// anos_err_t anos_olsr_start_timer(software_olsr_timer_t *timer_ptr,
//                                  uint32_t rel_time,
//                                  bool periodical,
//                                  olsr_timer_func_ptr cb_func,
//                                  void *context,
//                                  void *f_backoff_ptr,
//                                  olsr_backptr_type f_backptr_type)
// {
//   anos_time_t period_time;
//   anos_bool_t is_Period;
//   anos_err_t r;

//   period_time = periodical ? rel_time : 0;
//   if (0 == period_time)
//   {
//     is_Period = ANOS_FALSE;
//   }
//   else
//   {
//     is_Period = ANOS_TRUE;
//   }

//   r = ANOS_Olsr_Timer_Reg(timer_ptr,
//                           cb_func,
//                           context,
//                           anos_time_tw_set_abs_ms(rel_time),
//                           is_Period,
//                           f_backoff_ptr,
//                           f_backptr_type);

//   r |= ANOS_Olsr_Timer_Add(timer_ptr);
//   if (r != ANOS_EOK)
//   {
//     LOCAL_PRINTF("ERR:anos_olsr_start_timer:add task fail.\n\r");
//     return r;
//   }

//   return ANOS_EOK;
// }

// void anos_olsr_change_timer(software_olsr_timer_t *olsr_timer_d_ptr, uint32_t rel_time, bool periodical)
// {
//   anos_bool_t is_Period;
//   anos_time_t period_time;

//   if (olsr_timer_d_ptr == ANOS_NULL)
//   {
//     LOCAL_PRINTF("WAR:anos_olsr_change_timer:*timer_ptr is nullptr,but it may be Sanity.\n\r");
//     return;
//   }

//   period_time = periodical ? rel_time : 0;

//   if (0 == period_time)
//   {
//     is_Period = ANOS_FALSE;
//   }
//   else
//   {
//     is_Period = ANOS_TRUE;
//   }
//   if (olsr_timer_d_ptr->m_status != e_olsr_timer_deleted)
//   {
//     ANOS_Olsr_Timer_Reset(olsr_timer_d_ptr,
//                           anos_time_tw_set_abs_ms(rel_time),
//                           is_Period);
//   }
// }

// 该函数是一个多功能的定时器管理工具,根据参数的不同,它可以执行不同的操作(如创建 修改或删除定时器).
// 它旨在简化定时器的使用,提供统一的接口.
// 这里的最后一个参数cookie是操作系统版olsr自带的定时器池的cookies
// 现在我们用的是自己制作的时间轮定时器,所以不用自带的定时器资源
void anos_set_timer(anos_twtim_t **timer_pptr,
					uint32_t rel_time,
					uint8_t jitter_pct,
					bool periodical,
					anos_twtim_callback_fun_ptr_t timer_fn,
					void *context,
					void *f_backoff_ptr,
					anos_twtim_ctype f_backptr_type,
					struct olsr_cookie_info *cookie)
{
	// olsr_timer_func_ptr timer_CallBack_Func;
	// olsr_timer_status timer_status;

	// if (ANOS_NULL == timer_ptr)
	// {
	//   LOCAL_PRINTF("ERR:anos_set_timer:timer_ptr is nullptr.\n\r");
	//   return;
	// }
	// _critical_sec_start();
	// timer_CallBack_Func = timer_ptr->m_ocallbackPara_ptr;

	// timer_status = timer_ptr->m_status;

	// if (e_twtim_ctype_olsrTCEntry == f_backptr_type)
	// 	printf("%d reset tc vaild timer.\n\r", (uint32_t)anos_get_gtime_ms());

	if (cookie == ANOS_NULL)
	{
		cookie = def_timer_ci;
	}

	if (0 == rel_time) // 如果相对时间为0,表示删除该定时器
	{
		/* No good future time provided, kill it. */
		if ((*timer_pptr) == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:anos_set_timer:*timer_ptr is nullptr.\n\r");
			return;
		}
		anos_twtim_del(*timer_pptr);
		*timer_pptr = ANOS_NULL;
		// _critical_sec_end();
		return;
	}
	// 这里为何判断olsr定时器的回调函数指针是否为空,因为现在的olsr定时器都是以类型嵌套在大的描述符里,
	// 所以该指针的内容一定存在,所以只能以回调函数指针是否为空来判断,那这样就要求每次真正del后要将定时器描述符置0
	else if (ANOS_NULL == (*timer_pptr)) // 相对时间不为0,且定时器不存在,表示创建定时器
	{
		/* No timer running, kick it. */
		// anos_olsr_start_timer(timer_ptr, rel_time, periodical, timer_fn, context, f_backoff_ptr, f_backptr_type);
		// _critical_sec_end();
		*timer_pptr = anos_olsr_start_timer(rel_time,
											periodical,
											timer_fn,
											context,
											f_backoff_ptr,
											f_backptr_type);
		// if (e_twtim_ctype_olsrTCEntry == f_backptr_type)
		// 	printf("%d start tc  timer.\n\r", (uint32_t)anos_get_gtime_ms());
		return;
	}
	else // 相对时间不为0,且定时器存在,重新刷新配置定时器,由于现在的定时器类型资源是嵌套在外部的结构体中,Del定时器后,我们并不会对定时器的内部数据重新进行初始化,只会将status置为e_olsr_timer_deleted
	{

		// // 不能单看回调函数指针是否为空,因为有可能是已经del的定时器,并不会将定时器的回调函数指针置空,所以还需在此基础上进一步判断该定时器是否是已经删除的
		// if (e_olsr_timer_running == timer_status)
		// {
		//   anos_olsr_change_timer(timer_ptr, rel_time, periodical);
		// }
		anos_olsr_change_timer(*timer_pptr, rel_time);
		// if (e_twtim_ctype_olsrTCEntry == f_backptr_type)
		// 	printf("%d reset tc timer.\n\r", (uint32_t)anos_get_gtime_ms());
	}
	// _critical_sec_end();
}

anos_twtim_t *anos_olsr_start_timer(
	uint32_t rel_time,
	bool periodical,
	anos_twtim_callback_fun_ptr_t cb_func,
	void *context,
	void *f_backoff_ptr,
	anos_twtim_ctype f_backptr_type)
{
	static uint32_t set_timer_count = 0;
	anos_twtim_t *tmpTimer_ptr;
	anos_time_t period_time;
	anos_bool_t is_Period;
	anos_err_t r;
	uint8_t buffer[32]; // 用于存储生成的字符串

	// 使用 snprintf 将变量插入字符串
	snprintf(buffer, sizeof(buffer), "olsr timer[%d]", set_timer_count++);
	period_time = periodical ? rel_time : 0;

	if (0 == period_time)
	{
		is_Period = ANOS_FALSE;
	}
	else
	{
		is_Period = ANOS_TRUE;
	}

	tmpTimer_ptr = anos_twtim_alloc();
	if (ANOS_NULL == tmpTimer_ptr)
	{
		LOCAL_PRINTF("ERR:anos_olsr_start_timer:alloc timer failed.\n\r");
		return ANOS_NULL;
	}
	r = anos_twtim_reg(tmpTimer_ptr,
					   anos_time_tw_set_abs_ms(rel_time),
					   e_twtimCountMode_down,
					   f_backptr_type,
					   f_backoff_ptr,
					   cb_func,
					   context);
	if (r == ANOS_ERROR)
	{
		LOCAL_PRINTF("ERR:anos_olsr_start_timer:reg timer failed.\n\r");
		return ANOS_NULL;
	}

	r = anos_twtim_add(tmpTimer_ptr);
	if (r == ANOS_ERROR)
	{
		LOCAL_PRINTF("ERR:anos_olsr_start_timer:add timer failed.\n\r");
		return ANOS_NULL;
	}
	anos_twtim_it_enable(tmpTimer_ptr);
	if (ANOS_TRUE == is_Period)
	{
		anos_twtim_autoreload_enable(tmpTimer_ptr);
	}
	anos_twtim_start(tmpTimer_ptr);
	return tmpTimer_ptr;

	// r = ANOS_Olsr_Timer_Reg(timer_ptr,
	//                         cb_func,
	//                         context,
	//                         anos_time_tw_set_abs_ms(rel_time),
	//                         is_Period,
	//                         f_backoff_ptr,
	//                         f_backptr_type);

	// r |= ANOS_Olsr_Timer_Add(timer_ptr);
	// if (r != ANOS_EOK)
	// {
	//   LOCAL_PRINTF("ERR:anos_olsr_start_timer:add task fail.\n\r");
	//   return r;
	// }

	// return ANOS_EOK;
}

void anos_olsr_change_timer(anos_twtim_t *olsr_timer_d_ptr, uint32_t rel_time)
{
	// anos_bool_t is_Period;
	// anos_time_t period_time;
	anos_err_t r;

	// if (olsr_timer_d_ptr == ANOS_NULL)
	// {
	//   LOCAL_PRINTF("WAR:anos_olsr_change_timer:*timer_ptr is nullptr,but it may be Sanity.\n\r");
	//   return;
	// }

	// period_time = periodical ? rel_time : 0;

	// if (0 == period_time)
	// {
	//   is_Period = ANOS_FALSE;
	// }
	// else
	// {
	//   is_Period = ANOS_TRUE;
	// }
	// if (olsr_timer_d_ptr->m_status != e_olsr_timer_deleted)
	// {
	//   ANOS_Olsr_Timer_Reset(olsr_timer_d_ptr,
	//                         anos_time_tw_set_abs_ms(rel_time),
	//                         is_Period);
	// }

	// r = anos_twtim_set_load(olsr_timer_d_ptr, anos_time_tw_set_abs_ms(rel_time));
	r = anos_twtim_set_load(olsr_timer_d_ptr, anos_time_twtim_set_abs_ms(rel_time));
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:anos_olsr_change_timer:reset load timer failed.\n\r");
	}
	r = anos_twtim_set_cur(olsr_timer_d_ptr, anos_time_twtim_set_abs_ms(rel_time));
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:anos_olsr_change_timer:reset timer failed.\n\r");
	}
}
/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
