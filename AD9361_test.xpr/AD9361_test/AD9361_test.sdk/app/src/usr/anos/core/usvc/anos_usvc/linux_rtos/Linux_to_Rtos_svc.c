/*---------------------------*\
            Include
\*---------------------------*/

#include "anoscore.h"
#include "anosusvc.h"
#include "anostask.h"
#include "anostw.h"
#include "anoslist.h"
#include "anostwtim.h"
#include "anostime_ex.h"


//* prv task ...
#include "Linux_to_Rtos_svc.h" // Private Task .h Of This Svc

//* usr include
#include "Linux_to_Rtos_task.h"
#include "amp_service.h"
#include "cmm_ocm.h"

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

/**/ #define Linux_to_Rtos_SVC_OUT_SVC_SRC_ENABLE (0)

/**/ #define Linux_to_Rtos_SVC_NAME "svc#-OS_linux_tx"
/**/ #define Linux_to_Rtos_SVC_DEAMON_NAME "svcd#-OS_linux_tx"
/**/ #define Linux_to_Rtos_SVC_ID ANOS_USVC_LINUX_OS_ID
/**/ #define Linux_to_Rtos_SVC_GID0 (0)
/**/ #define Linux_to_Rtos_SVC_GID1 (0)
/**/ #define Linux_to_Rtos_SVC_GID2 (0)
/**/ #define Linux_to_Rtos_SVC_VERSION (0)

    /*-------------------------------------------------------*\
                            Static PV
    \*-------------------------------------------------------*/

    /**
     * @brief 本服务静态实例
     */
    static anos_usvcd_t fg_svc;

    /**
     * @brief 本服务指针
     */
    static anos_usvcd_t *fg_svc_ptr = ANOS_NULL;

    //* Usr Static Variable
    static volatile anos_bool_t g_linux_to_rtos_amp_pending = ANOS_FALSE;
    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void _svcd(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static anos_task_assert_t _svcd_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static void _svc_err_callback(void);
    static anos_err_t _svc_init(void *f_para_ptr);
    static anos_err_t _svc_deinit(void *f_para_ptr);

    //* Usr Static Fun

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/
    void Linux_to_Rtos_svc_Notify_AmpRx(void)
    {
        g_linux_to_rtos_amp_pending = ANOS_TRUE;
    }

    anos_bool_t Linux_to_Rtos_svc_Is_AmpRx_Pending(void)
    {
        if (g_linux_to_rtos_amp_pending == ANOS_TRUE)
            return ANOS_TRUE;

        /* 双保险：即使中断通知丢了，也看 ring 是否非空 */
        if (ocm != ANOS_NULL && ocm->C1_net_ring.head != ocm->C1_net_ring.tail)
            return ANOS_TRUE;

        return ANOS_FALSE;
    }

    void Linux_to_Rtos_svc_Clear_AmpRx_Pending(void)
    {
        g_linux_to_rtos_amp_pending = ANOS_FALSE;
    }

    /**
     * @brief 守护任务函数体
     * @param f_thisTaskmd_ptr 本任务管理描述符,指向当前任务的管理结构,用于任务状态管理和调度
     * @param f_usrPara_ptr 本服务指针,传入用户定义的服务结构体指针,类型为 void*,需转换为 anos_usvcd_t*
     * @return None 无返回值,函数通过返回语句提前退出或自然结束
     * @note 用户可以修改此函数逻辑,但不建议直接更改核心状态处理流程,以免影响服务状态机或任务管理的稳定性
     * @details 本函数作为服务守护任务的主体,负责根据服务状态执行相应操作:
     *          - 在 starting 状态下,检查子任务状态并在全部运行后标记服务为 running;
     *          - 在 shutting_down 状态下,检查子任务停止情况,清空任务和消息队列,自删除守护任务,并标记服务为 stopped;
     *          - 在 running 状态下,处理接收到的消息;
     *          - 其他状态视为错误并记录日志.
     *          函数通过条件分支管理服务生命周期,确保状态转换和资源清理的正确性.
     * @attention 若修改函数,需确保状态检查和资源释放逻辑完整,避免导致服务状态异常或内存泄漏.
     */
    static void _svcd(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
        anos_err_t r;

        if (thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _svcd[%s] Invalid\n\r", Linux_to_Rtos_SVC_NAME);
            return;
        }
        anos_usvc_task_status_t taskStatus = e_uSvcStatus_error;
        // 如果服务正在启动,则检查启动状态,完全启动后则将服务标记为 running
        if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_starting)
        {
            taskStatus = anos_usvc_get_all_task_status(thisSvc_ptr);
            if (taskStatus == e_uSvcTaskStatus_error)
            {
                LOCAL_PRINTF("ERR: _svcd[%s] <starting> get_all_task_status Error\n\r",
                             thisSvc_ptr->m_uSvcName);
                return;
            }
            if (taskStatus == e_uSvcTaskStatus_allRunning || e_uSvcTaskStatus_none)
            {
                // 设置服务运行状态
                thisSvc_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_running;
            }
            return;
        }
        // 如果服务正在关闭,则检查关闭状态,完全关闭后则将服务标记为 stopped
        else if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_shutting_down)
        {
            taskStatus = anos_usvc_get_all_task_status(thisSvc_ptr);
            if (taskStatus == e_uSvcTaskStatus_error)
            {
                LOCAL_PRINTF("ERR: _svcd[%s] <shutting_down> get_all_task_status Error\n\r",
                             thisSvc_ptr->m_uSvcName);
                return;
            }
            if (taskStatus == e_uSvcTaskStatus_allStopped || e_uSvcTaskStatus_none)
            {
                // 确认关闭后清空管理队列
                r = anos_usvc_clear_task_list(thisSvc_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: _svcd[%s] clear_task_list Error\n\r",
                                 thisSvc_ptr->m_uSvcName);
                    return;
                }
                // 清除自身消息队列
                if (anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr))
                {
                    r = anos_usvc_clear_msg_list(thisSvc_ptr);
                    if (r != ANOS_EOK)
                    {
                        LOCAL_PRINTF("ERR: _svcd[%s] clear_msg_list Error\n\r",
                                     thisSvc_ptr->m_uSvcName);
                        return;
                    }
                }
                // 守护任务自删除
                r = ANOS_Task_Del_ItMask(f_thisTaskmd_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: _svcd[%s] Task_Del Error\n\r",
                                 thisSvc_ptr->m_uSvcName);
                    return;
                }
                // 设置服务停止状态
                thisSvc_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_stopped;
            }
            // 未删除完成则等待下一次调度再次查看
            return;
        }
        else if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
        {
            if (anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr))
            {
                r = thisSvc_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr(thisSvc_ptr->m_uSvcMsgCtrld.m_msgProcPara_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: _svcd[%s] Msg Receive Error\n\r",
                                 thisSvc_ptr->m_uSvcName);
                    return;
                }
                return;
            }
            // 除了处理消息可能也有其他需要运行此任务情况,因此这里不报错
            return;
        }
        else
        {
            LOCAL_PRINTF("ERR: _svcd[%s] Error Status\n\r", Linux_to_Rtos_SVC_NAME);
            return;
        }
        return;
    }

    /**
     * @brief 服务守护任务断言函数函数体
     * @param f_thisTaskmd_ptr 本任务管理描述符,指向当前任务的管理结构,用于任务状态管理和调度
     * @param f_usrPara_ptr 本服务指针,传入用户定义的服务结构体指针,类型为 void*,需转换为 anos_usvcd_t*
     * @return anos_task_assert_t 返回任务断言状态,指示任务是否需要运行 等待或出错,具体枚举值包括:
     *         - e_tAssert_run: 任务需要运行
     *         - e_tAssert_wait: 任务等待
     *         - e_tAssert_err: 任务出错
     * @note 在服务状态为 starting 和 shutting_down 时会运行守护任务;
     *       当接收到消息时也会触发运行;
     *       在 error 状态时会调用私有错误回调函数;
     *       用户可以修改此函数逻辑,但不建议直接更改核心状态处理流程,以免影响系统稳定性
     */
    static anos_task_assert_t _svcd_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
        if (thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _svcmd_ast[%s] Invalid\n\r", Linux_to_Rtos_SVC_NAME);
            return e_tAssert_err;
        }

        if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_starting ||
            thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_shutting_down ||
            (anos_usvc_is_msg_compatible(thisSvc_ptr) && anos_usvc_is_msg_received(thisSvc_ptr)))
        {
            return e_tAssert_run;
        }

        if (thisSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_error)
        {
            thisSvc_ptr->mu_uSvcPrv.m_debug.m_err_callback();
            return e_tAssert_wait;
        }
        return e_tAssert_wait;
    }

    /**
     * @brief 错误回调函数
     * @note 可能不会调用
     */

    static void _svc_err_callback(void)
    {
        LOCAL_PRINTF("ERR: _svc_err_callback[%s] \n\r", Linux_to_Rtos_SVC_NAME);
        return;
    }

    /**
     * @brief 本服务初始化
     * @param f_para_ptr 参数,默认为本服务指针 fg_svc_ptr
     * @return anos_err_t
     * @note //!内部含守护任务初始化
     */
    static anos_err_t _svc_init(void *f_para_ptr)
    {
        if (f_para_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _svc_init[%s] Invalid\n\r", Linux_to_Rtos_SVC_NAME);
            return ANOS_ERROR;
        }

        anos_err_t r = ANOS_EOK;
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;

        //* 初始化守护任务
        thisSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr = ANOS_USvc_Daemon_Task_Reg(thisSvc_ptr,
                                                                                     Linux_to_Rtos_SVC_DEAMON_NAME,
                                                                                     e_tType_resident,
                                                                                     e_tPriority_1,
                                                                                     _svcd,
                                                                                     thisSvc_ptr,
                                                                                     _svcd_ast,
                                                                                     thisSvc_ptr);
        // 守护任务添加
        ANOS_USvc_Daemon_Task_Add(thisSvc_ptr, thisSvc_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr);

        //* Usr Svc Task & Tw Task Init
        r = Linux_to_Rtos_AmpRx_Task_Add_To(thisSvc_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: add Linux_to_Rtos_AmpRx_Task failed!\n\r");
            return ANOS_ERROR;
        }
        //* Usr Other Init
        /*
            此段初始化 Task & Tw Task 之外的资源
            此段初始化资源不会在服务销毁时自动释放
            需要在 _svc_deinit() 内手动释放
        */

        LOCAL_PRINTF("INF: %s Starting...\n\r", Linux_to_Rtos_SVC_NAME);

        return ANOS_EOK;
    }

    /**
     * @brief 本服务逆初始化
     * @param f_para_ptr 参数,默认为本服务指针 fg_svc_ptr
     * @return anos_err_t
     * @note //! 用户任务(Task & Tw Task)的逆初始化是自动的,这里不需要手动进行
     */
    static anos_err_t _svc_deinit(void *f_para_ptr)
    {
        if (f_para_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _svc_deinit[%s] Invalid\n\r", Linux_to_Rtos_SVC_NAME);
            return ANOS_ERROR;
        }
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;
        anos_err_t r = ANOS_EOK;

        //* Usr Svc Task & Tw Task Deinit
        /*
            -//! NONE
            因为主线程任务和时间轮任务都交由微服务管理,
            因此如果服务任务没有多余用户空间可以不用逆初始化
        */
       Linux_to_Rtos_AmpRx_Task_Delete_From(thisSvc_ptr);

        //* Usr Other Deinit
        /*
            此段初始化资源不会在服务销毁时自动释放
            需要在 _svc_deinit() 内手动释放
        */

        return ANOS_EOK;
    }

    /**
     * @brief 本服务消息处理函数
     * @param f_para_ptr 参数,默认为本服务指针 fg_svc_ptr
     * @return anos_err_t
     * @note //!一旦启用了消息处理函数就必须准备处理消息包
     */
    static anos_err_t _svc_msg_proc(void *f_usrPara_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
        anos_msg_frame_t *recvFrame_ptr;
        if (anos_usvc_is_msg_received(thisSvc_ptr))
        {
            // 接收
            recvFrame_ptr = ANOS_USvc_Recv_Msg(thisSvc_ptr);
            if (recvFrame_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Svc[%d]: Got Message Error\n\r", thisSvc_ptr->m_uSvcId);
                return ANOS_ERROR;
            }

            // 处理
            if (recvFrame_ptr->m_msgCtrl.m_msgErrCode != ANOS_MSG_ERR_CODE_OK)
            {
                LOCAL_PRINTF("ERR: Svc[%d]: Got An Err Message\n\r", thisSvc_ptr->m_uSvcId);
                // 用户错误消息处理
            }
            else
            {
                // 用户消息处理
            }

            // 释放
            ANOS_USvc_Free_Msg(recvFrame_ptr);
        }
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 上电测试服务
     * @return anos_err_t
     * @note 可以参考本服务为例程
     */
    anos_err_t Linux_to_Rtos_svc_Svc_Init(void)
    {
        anos_err_t r = ANOS_EOK;

        //* 通用注册
        fg_svc_ptr = &fg_svc;
        r |= ANOS_USvc_Reg(fg_svc_ptr,	   // 指向微服务描述符结构体的指针, 用于存储注册信息.
                           Linux_to_Rtos_SVC_NAME,	   // 微服务的名称, 固定长度数组, 最大长度为 ANOS_USVC_NAME_MAXLEN.
                           Linux_to_Rtos_SVC_ID,		   // 微服务的唯一 ID, 手动指定, 用作哈希键, 取值范围: 0-0xff00 (用户定义).
                           Linux_to_Rtos_SVC_VERSION,   // 微服务的版本号.
                           e_uSvcType_none, // 微服务的类型, 决定具体的操作和参数.
                           Linux_to_Rtos_SVC_GID0,	   // 微服务的组播组标识, 用于分组和消息传递.
                           Linux_to_Rtos_SVC_GID1,	   // 微服务的组播组标识, 用于分组和消息传递.
                           Linux_to_Rtos_SVC_GID2,	   // 微服务的组播组标识, 用于分组和消息传递.
                           _svc_init,	   // 微服务的初始化函数指针, 在服务启动时调用.
                           fg_svc_ptr,	   // 初始化函数的参数指针, 传递给初始化函数.
                           _svc_deinit,	   // 微服务的逆初始化函数指针, 在服务关闭时调用.
                           fg_svc_ptr,	   // 逆初始化函数的参数指针, 传递给逆初始化函数.
                           _svc_msg_proc,  // 消息处理函数指针
                           fg_svc_ptr);	   // 消息处理函数参数指针
        //* 私有注册
        // r |= ANOS_USvc_Dbg_Reg(fg_svc_ptr, _svc_err_callback, ANOS_NULL, ANOS_NULL);

        //* 服务创建
        r |= ANOS_USvc_Creat(fg_svc_ptr);

#if (Linux_to_Rtos_SVC_OUT_SVC_SRC_ENABLE)
//* Usr Out Svc Init
/*
    服务外资源初始化,此段一般是在调试时使用
    正常服务运行时不会使用,此段的逆初始化由
    用户在 Linux_to_Rtos_svc_Svc_Deinit() 内的对应部分实现
*/
#endif

        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Linux_to_Rtos_svc_Svc_Init[%s] Error\n\r", Linux_to_Rtos_SVC_NAME);
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /**
     * @brief 上电测试服务(逆初始化)
     * @return anos_err_t
     * @note 可以参考本服务为例程
     */
    anos_err_t Linux_to_Rtos_svc_Svc_Deinit(void)
    {
        anos_err_t r;
        r = ANOS_USvc_Destroy(fg_svc_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Linux_to_Rtos_svc_Svc_Deinit[%s] Error\n\r", Linux_to_Rtos_SVC_NAME);
            return ANOS_ERROR;
        }

#if (Linux_to_Rtos_SVC_OUT_SVC_SRC_ENABLE)
//* Usr Out Svc Deinit
/*
    服务外资源逆初始化,此段一般是在调试时
    使用正常服务运行时不会使用,此段的初始
    化由用户在 Linux_to_Rtos_svc_Svc_Init() 内的对应部分实现
*/
#endif

        return ANOS_EOK;
    }

    /**
     * @brief 返回 本 usvcd 指针
     * @note 无 NULL 校验
     */
    anos_usvcd_t *Linux_to_Rtos_svc_Svc_Get_Usvcd(void)
    {
        return fg_svc_ptr;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
