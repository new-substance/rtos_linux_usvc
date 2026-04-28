/*---------------------------*\
            Include
\*---------------------------*/
#include "ha_trx_retrans.h" //"this_task.h"
#include "ha_trx_svc.h"     //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

#include "anostwtim.h"
#include "anostime_ex.h"
#include "anoscatlmac.h"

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

#define _TASK_NAME "svct#-ha_trx_retrans"
#define _TASK_TYPE e_tType_resident
#define _TASK_PRIORITY e_tPriority_1

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /**
     * @brief 本主线程任务管理描述符
     */
    static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

    /**
     * @brief 本主线程重传任务定时器
     */
    static anos_twtim_t *fg_testTimer0_ptr = ANOS_NULL;

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
    static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

    static void retrans_timer_callback(void);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief 处理混合接入收发器的重传任务
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前收发器服务描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 此任务当前仅作框架预留:
     *       - 实际重传功能通过定时器回调函数实现
     *       - 主要进行参数有效性验证和父服务类型验证(e_uSvcType_hatrx)
     *       - 功能实现见retrans_timer_callback()函数
     */
    static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
        if (f_thisTaskmd_ptr == ANOS_NULL || thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task[%s:%d] Invalid\n\r", __FILE__, __LINE__);
            return;
        }

        anos_err_t r = ANOS_EOK;
        anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;

        fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
        if (fatherSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
            return;
        }
        if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
        {
            LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
            return;
        }

        return;
    }

    /**
     * @brief 判断重传任务是否需要运行
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_para_ptr 用户参数指针,指向当前收发器服务描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return anos_task_assert_t 任务断言状态:
     *         - \b e_tAssert_run: 父服务有效时始终返回运行状态
     *         - \b e_tAssert_wait: 父服务不存在或类型错误
     *         - \b e_tAssert_err: 参数无效
     * @note 简化版断言函数:
     *       - 主要验证父服务是否存在且类型正确
     *       - 实际任务调度由定时器驱动,此断言保持任务持续运行
     */
    static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;
        if (thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_ast[%s:%d] Invalid\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }

        // Usr Assert Logic

        anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;

        fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
        if (fatherSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
            return e_tAssert_wait;
        }
        if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
        {
            LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
            return e_tAssert_wait;
        }

        return e_tAssert_run;

        // 不运行
        return e_tAssert_wait;
    }

    /**
     * @brief 初始化重传任务的私有资源
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 初始化操作:
     *       - 创建并配置定时器(fg_testTimer0_ptr)
     *       - 定时参数: 1000ms周期, 递减计数, 浮点计时
     *       - 注册重传回调函数(retrans_timer_callback)
     *       - 启动定时器并启用自动重载
     */
    static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        if (f_thisTaskmd_ptr == ANOS_NULL ||
            f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
            f_usrPara_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_init[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
            return;
        }
        anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

        /* Usr Init */
        fg_testTimer0_ptr = anos_twtim_alloc();
        anos_twtim_reg(fg_testTimer0_ptr,
                       anos_time_twtim_set_abs_ms(500),
                       e_twtimCountMode_down,
                       e_twtim_ctype_float,
                       ANOS_NULL,
                       retrans_timer_callback,
                       ANOS_NULL);
        anos_twtim_add(fg_testTimer0_ptr);
        anos_twtim_it_enable(fg_testTimer0_ptr);
        anos_twtim_autoreload_enable(fg_testTimer0_ptr);
        anos_twtim_start(fg_testTimer0_ptr);
    }

    /**
     * @brief 清理重传任务的私有资源
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 资源回收操作:
     *       - 停止并删除定时器(fg_testTimer0_ptr)
     *       - 释放定时器资源
     */
    static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        if (f_thisTaskmd_ptr == ANOS_NULL ||
            f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
            f_usrPara_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_deinit[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
            return;
        }
        anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

        /* Usr Deinit */

        anos_twtim_stop(fg_testTimer0_ptr);
        anos_twtim_del(fg_testTimer0_ptr);
    }

    /**
     * @brief 重传任务定时器回调函数
     * @return 无返回值
     * @note 执行核心重传操作:
     *       - 调用ANOS_CAT_BA_Timeout_Handle()处理重传和超时
     */
    static void retrans_timer_callback(void)
    {
        anos_err_t r;
        r = ANOS_CAT_BA_Session_Pre_build();
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: ANOS_CAT_BA_Session_Pre_build failed in ha_trx_retrans !\n\r");
            return;
        }
        r = ANOS_CAT_BA_Timeout_Handle();
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: ANOS_CAT_BA_Timeout_Handle failed in ha_trx_retrans !\n\r");
            return;
        }
        return;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 获取重传任务的描述符
     * @return anos_taskmd_t* 任务描述符指针
     * @note 用于获取任务句柄,供任务管理函数使用
     */
    anos_taskmd_t *Ha_TRX_Retrans_Task_Get_Taskmd(void)
    {
        return (fg_taskmd_ptr);
    }

    /**
     * @brief 将重传任务添加到指定服务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 任务注册并添加成功
     *         - \b ANOS_ERROR: 注册或添加失败
     * @note 任务初始化流程:
     *       - 注册任务到微服务框架
     *       - 将任务添加到微服务的任务队列
     */
    anos_err_t Ha_TRX_Retrans_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
    {
        anos_err_t r = ANOS_EOK;
        // 主线程任务
        fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
                                           _TASK_NAME,
                                           _TASK_TYPE,
                                           _TASK_PRIORITY,
                                           _task,
                                           thisSvc_ptr,
                                           _task_ast,
                                           thisSvc_ptr,
                                           _task_init,
                                           thisSvc_ptr,
                                           _task_deinit,
                                           thisSvc_ptr);
        if (fg_taskmd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", _TASK_NAME);
            return ANOS_ERROR;
        }

        // 调用微服务版本任务添加
        r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", _TASK_NAME);
            return ANOS_ERROR;
        }

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中删除重传任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务销毁流程:
     *       - 从微服务任务队列删除任务
     *       - 重置任务描述符指针
     */
    anos_err_t Ha_TRX_Retrans_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
        fg_taskmd_ptr = ANOS_NULL;

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 在服务中挂起重传任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务挂起操作:
     *       - 暂停任务执行
     *       - 不影响定时器的运行(如需要暂停定时器需单独处理)
     */
    anos_err_t Ha_TRX_Retrans_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中恢复重传任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务恢复操作:
     *       - 重新激活任务执行
     *       - 需要单独恢复定时器(如定时器在挂起期间被停止)
     */
    anos_err_t Ha_TRX_Retrans_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++