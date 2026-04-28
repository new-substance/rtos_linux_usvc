/*---------------------------*\
            Include
\*---------------------------*/
#include "ha_trx_txhw.h" //"this_task.h"
#include "ha_trx_svc.h"  //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

#include "anoscatlmac.h"
#include "anosratlmac.h"
#include "xbsp_sgdma.h"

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

#define HA_TRX_TXHW_TASK_NAME "svct#-ha_trx_txhw"
#define HA_TRX_TXHW_TASK_TYPE e_tType_resident
#define HA_TRX_TXHW_TASK_PRIORITY e_tPriority_1

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /**
     * @brief 本主线程任务管理描述符
     */
    static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
    static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

    static anos_err_t anos_cat_rat_to_hw(anos_usvcd_t *f_fatherSvc_ptr);
    static anos_err_t anos_cat_rat_wait_trans_enq(anos_usvcd_t *f_fatherSvc_ptr);
    // static anos_bool_t anos_cat_wait_transq_is_full(uint8_t f_priority);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief 处理混合接入设备的硬件发送任务
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前收发器服务描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 硬件发送任务处理流程:
     *       - 验证父服务存在且类型为e_uSvcType_hatrx
     *       - 第一阶段: 直接发送CAT和RAT队列中的包
     *       - 第二阶段: 收集源服务(nic/hamac)待发送包到本地队列
     *       - 第三阶段: 将收集的包入队到CAT/RAT传输队列
     *       - 第四阶段: 再次发送CAT和RAT队列中的包
     *       注意: 当前实现临界区较大,待优化为分阶段处理模式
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
        int i;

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

        // 直接接管混合接入发送队列
        // anos_queue_cat_transq_t **cat_wait_trans_pptr = &(fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_cat_trans_ptr);
        // anos_queue_rat_transq_t *rat_wait_trans_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_rat_trans_ptr;
        // xbsp_sgdma_devd_t *cat_dma_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_cat_sgdma_devd_ptr;
        // xbsp_sgdma_devd_t *rat_dma_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_rat_sgdma_devd_ptr;
        // anos_list_t *ThisSvc_TxWaitTrans_list_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_txWaitTransList_ptr;

        // anos_list_t *curFhubNode_ptr;

        //* 先直接发送一次 CAT 和 RAT(先发直接入队的)
        r = anos_cat_rat_to_hw(fatherSvc_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: CAT or RAT send to HW failed in ha_trx_txhw send directly stage!\n\r");
            return;
        }

        //* 收集再发送一次 //t_bug:待优化,现在这种写法临界区太大了(优化成取出来处理完放回去模式)
        anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_fhEntryListFromUsr);
        anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
        anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
        anos_usvcd_t *srcSvc_ptr;

        _critical_sec_start(hub);
        anos_fhub_list_foreach_entry_safe(fhEntryListFromUsr_ptr, fhub_it_ptr, fhub_tmp_ptr)
        {

            srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, fhub_it_ptr->m_srcSvcId); // 包源服务指针
            if (srcSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(srcSvc_ptr->m_uSvcId) == ANOS_FALSE))
            {
                // 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
                LOCAL_PRINTF("CWR: _task[%s:%d] Lost Src Svc\n\r", __FILE__, __LINE__);
                continue;
            }

            // 根据服务出入队 //!(特别注意源服务发送队列到底是Q还是List,一般来说都是List)
            switch (srcSvc_ptr->m_uSvcType)
            {
            case e_uSvcType_nic:
                if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList)) == ANOS_FALSE)
                {
                    anos_pktd_t *pktd_it_ptr = ANOS_NULL;
                    anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;

                    anos_pkt_list_foreach_entry_safe(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList),
                                                     pktd_it_ptr,
                                                     pktd_tmp_ptr)
                    {

                        r = ANOS_Pktd_Tx_Wait_ProcL_Add(pktd_it_ptr);
                        if (r != ANOS_EOK)
                        {
                            _critical_sec_end(hub);
                            LOCAL_PRINTF("ERR: add pkt to Tx wait proc list failed in ha_trx_txhw collect stage!\n\r");
                            return;
                        }
                    }
                }
                break;
            case e_uSvcType_hamac:
                if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList)) == ANOS_FALSE)
                {
                    anos_pktd_t *pktd_it_ptr = ANOS_NULL;
                    anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;

                    anos_pkt_list_foreach_entry_safe(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList),
                                                     pktd_it_ptr,
                                                     pktd_tmp_ptr)
                    {

                        r = ANOS_Pktd_Tx_Wait_ProcL_Add(pktd_it_ptr);
                        if (r != ANOS_EOK)
                        {
                            _critical_sec_end(hub);
                            LOCAL_PRINTF("ERR: add pkt to Tx wait proc list failed in ha_trx_txhw collect stage!\n\r");
                            return;
                        }
                    }
                }
                break;
            default:
                LOCAL_PRINTF("CWR: _task[%s:%d] Ha Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
                break;
            }
        }
        _critical_sec_end(hub);

        _critical_sec_start(enq); // t_bug:待优化,现在这种写法临界区太大了(优化成取出来处理完放回去模式)
        r = anos_cat_rat_wait_trans_enq(fatherSvc_ptr);
        _critical_sec_end(enq);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: enqueue wait trans failed in ha_trx_txhw in collect stage!\n\r");
        }

        _critical_sec_start(toHw); // t_bug:待优化,现在这种写法临界区太大了(优化成取出来处理完放回去模式)
        r = anos_cat_rat_to_hw(fatherSvc_ptr);
        _critical_sec_end(toHw);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: CAT or RAT send to HW failed in ha_trx_txhw second send stage!\n\r");
        }

        return;
    }

    /**
     * @brief 判断硬件发送任务是否需要运行
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_para_ptr 用户参数指针,指向当前收发器服务描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return anos_task_assert_t 任务断言状态:
     *         - \b e_tAssert_run: CAT/RAT队列非空或源服务有待发送包
     *         - \b e_tAssert_wait: 所有队列均为空
     *         - \b e_tAssert_err: 参数无效或服务类型错误
     * @note 检查顺序:
     *       1. CAT传输队列(8个优先级队列)
     *       2. RAT传输队列
     *       3. 集线器条目关联的源服务发送队列(nic/hamac)
     *       4. 本地待处理发送队列
     *       使用临界区保护队列检查操作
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
            return e_tAssert_err;
        }

        anos_queue_cat_transq_t **cat_wait_trans_pptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_cat_trans_ptr;
        anos_queue_rat_transq_t *rat_wait_trans_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_rat_trans_ptr;
        xbsp_sgdma_devd_t *cat_dma_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_cat_sgdma_devd_ptr;
        xbsp_sgdma_devd_t *rat_dma_devd_ptr = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_rat_sgdma_devd_ptr;

        anos_list_t *fhEntryListFromUsr_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_fhEntryListFromUsr);

        uint32_t qUsed = 0;
        int i;
        anos_bool_t isFhubNeedTrans = ANOS_FALSE;

        if ((cat_wait_trans_pptr == ANOS_NULL) ||
            (rat_wait_trans_ptr == ANOS_NULL) ||
            (cat_dma_devd_ptr == ANOS_NULL) ||
            (rat_dma_devd_ptr == ANOS_NULL) ||
            (fhEntryListFromUsr_ptr == ANOS_NULL))
        {
            LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc emac_devd Error\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }

        // 首先监视被接管MAC层CAT 和 RAT 的等待传输队列,如果调用过直接发送则直接进入任务
        //* CAT
        _critical_sec_start(CATCheckUsed);
        for (i = 0; i < 8; i++)
        {
            qUsed = anos_queue_get_used(cat_wait_trans_pptr[i]);
            if (cat_wait_trans_pptr[i]->m_q_errCode != ANOS_QEOK)
            {
                _critical_sec_end(CATCheckUsed);
                LOCAL_PRINTF("ERR: _task_ast[%s:%d] Get Queue Used Error\n\r", __FILE__, __LINE__);
                return e_tAssert_err;
            }
            if (qUsed > 0)
            {
                _critical_sec_end(CATCheckUsed);
                return e_tAssert_run;
            }
        }
        _critical_sec_end(CATCheckUsed);

        //* RAT
        _critical_sec_start(RATCheckUsed);
        qUsed = anos_queue_get_used(rat_wait_trans_ptr);
        if (rat_wait_trans_ptr->m_q_errCode != ANOS_QEOK)
        {
            _critical_sec_end(RATCheckUsed);
            LOCAL_PRINTF("ERR: _task_ast[%s:%d] Get Queue Used Error\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }
        if (qUsed > 0)
        {
            _critical_sec_end(RATCheckUsed);
            return e_tAssert_run;
        }
        _critical_sec_end(RATCheckUsed);

        _critical_sec_start(checkHubEntry);
        // 其次遍历所有被接管Svc的fhub条目,有包则发送
        anos_usvcd_t *srcSvc_ptr;
        anos_fhub_entry_t *fhub_it_ptr = ANOS_NULL;
        anos_fhub_entry_t *fhub_tmp_ptr = ANOS_NULL;
        anos_fhub_list_foreach_entry_safe(fhEntryListFromUsr_ptr, fhub_it_ptr, fhub_tmp_ptr)
        {
            srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, fhub_it_ptr->m_srcSvcId); // 包源服务指针
            if (srcSvc_ptr == ANOS_NULL || (ANOS_USvc_Is_Svc_Active(srcSvc_ptr->m_uSvcId) == ANOS_FALSE))
            {
                // 如果查找不到目标服务或目标服务关闭,则进入下一个已匹配过滤器条目
                LOCAL_PRINTF("CWR: _task[%s:%d] Lost Src Svc\n\r", __FILE__, __LINE__);
                continue;
            }

            // 根据服务类型查看是否有待发送包
            switch (srcSvc_ptr->m_uSvcType)
            {
            case e_uSvcType_nic:
                if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_netdevTxList)) == ANOS_FALSE)
                {
                    // 只要有包就发,当然你也可以在这里做控制,毕竟微服务就是为此而生的
                    _critical_sec_end(checkHubEntry);
                    return e_tAssert_run;
                }
                break;
            case e_uSvcType_hamac:
                if (anos_list_is_empty(&(srcSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList)) == ANOS_FALSE)
                {
                    // 只要有包就发,当然你也可以在这里做控制,毕竟微服务就是为此而生的
                    _critical_sec_end(checkHubEntry);
                    return e_tAssert_run;
                }
                break;
            default:
                LOCAL_PRINTF("CWR: _task[%s:%d] ETH0 Hub Unknow Src Svc Type\n\r", __FILE__, __LINE__);
                break;
            }
        }
        _critical_sec_end(checkHubEntry);

        anos_list_t *tx_wait_proc_l;

        tx_wait_proc_l = fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_txWaitTransList_ptr;
        if (anos_list_is_empty(tx_wait_proc_l) == ANOS_FALSE)
        {
            return e_tAssert_run;
        }

        // 不运行
        return e_tAssert_wait;
    }

    /**
     * @brief 初始化硬件发送任务的私有资源
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 此函数在任务启动前被调用:
     *       - 进行任务资源初始化准备
     *       - 当前实现仅包含参数有效性检查
     *       - 用户可在"Usr Init"标记处添加自定义初始化逻辑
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

        /* Usr Init End*/
    }

    /**
     * @brief 清理硬件发送任务的私有资源
     * @param f_thisTaskmd_ptr 当前任务描述符的指针.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
     * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
     * @return 无返回值.
     * @note 此函数在任务停止后被调用:
     *       - 执行任务级别的资源回收操作
     *       - 当前实现仅包含参数有效性检查
     *       - 用户可在"Usr Deinit"标记处添加自定义清理逻辑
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

        /* Usr Deinit End*/
    }

    /**
     * @brief 将CAT和RAT队列中的包发送到硬件
     * @param f_fatherSvc_ptr 父服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 发送成功
     *         - \b ANOS_ERROR: 发送失败
     * @note 硬件发送操作:
     *       - 使用SGDMA将CAT队列中的包发送到硬件
     *       - 使用SGDMA将RAT队列中的包发送到硬件
     *       - 每个操作使用独立的临界区保护
     *       - CAT有8个优先级队列,需分别处理
     */
    static anos_err_t anos_cat_rat_to_hw(anos_usvcd_t *f_fatherSvc_ptr)
    {

        anos_queue_cat_transq_t **cat_wait_trans_pptr = &(f_fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_cat_trans_ptr);
        anos_queue_rat_transq_t *rat_wait_trans_ptr = f_fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_queue_rat_trans_ptr;
        xbsp_sgdma_devd_t *cat_dma_devd_ptr = f_fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_cat_sgdma_devd_ptr;
        xbsp_sgdma_devd_t *rat_dma_devd_ptr = f_fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_rat_sgdma_devd_ptr;

        int i;
        // anos_err_t r;
        anos_err_t cat_r = ANOS_EOK, rat_r = ANOS_EOK;

        //* CAT
        _critical_sec_start(CatTx);
        cat_r = XBSP_SGDMA_CAT_Tx_BDRing_To_Hw(cat_dma_devd_ptr,
                                               cat_wait_trans_pptr);
        if (cat_r != ANOS_EOK)
        {
            // _critical_sec_end(CatTx);
            LOCAL_PRINTF("ERR: _task[%s:%d] Tx to HW failed!\n\r", __FILE__, __LINE__);
            // return ANOS_ERROR;
        }
        _critical_sec_end(CatTx);

        //* RAT
        _critical_sec_start(RatTx);
        if (anos_queue_get_used(rat_wait_trans_ptr) > 0)
        {
            rat_r = XBSP_SGDMA_RAT_Tx_BDRing_To_Hw(rat_dma_devd_ptr,
                                                   rat_wait_trans_ptr);
            if (rat_r != ANOS_EOK)
            {
                // _critical_sec_end(RatTx);
                LOCAL_PRINTF("ERR: _task[%s:%d] Tx to HW failed!\n\r", __FILE__, __LINE__);
                // return ANOS_ERROR;
            }
        }
        _critical_sec_end(RatTx);
        if (rat_r != ANOS_EOK || cat_r != ANOS_EOK)
        {
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    /**
     * @brief 将待处理发送队列中的包入队到CAT/RAT传输队列
     * @param f_fatherSvc_ptr 父服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 入队成功
     *         - \b ANOS_ERROR: 入队失败
     * @note 包分发逻辑:
     *       - 遍历待处理发送队列(m_txWaitTransList_ptr)
     *       - 根据包类型(CAT/RAT)分发到对应传输队列
     *       - 使用DISTINGUISH_CAT_RAT_MASK标识包类型
     *       - 失败时释放包资源并记录错误
     */
    static anos_err_t anos_cat_rat_wait_trans_enq(anos_usvcd_t *f_fatherSvc_ptr)
    {

        anos_list_t *ThisSvc_TxWaitTrans_list_ptr = f_fatherSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_txWaitTransList_ptr;

        while (anos_list_is_empty(ThisSvc_TxWaitTrans_list_ptr) == ANOS_FALSE)
        {

            anos_pktd_t *curPkt_ptr;
            anos_err_t r;
            curPkt_ptr = ANOS_Pktd_Tx_Wait_ProcL_Pop();
            if (curPkt_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: pop pkt form Tx wait proc list faield in ha_trx_txhw stage!\n\r");
                return ANOS_ERROR;
            }
            if ((curPkt_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type & DISTINGUISH_CAT_RAT_MASK) == DISTINGUISH_CAT_RAT_MASK)
            {
                // if (anos_cat_wait_transq_is_full(curPkt_ptr->m_priority))
                // {
                //     LOCAL_PRINTF("CWR: CAT wait trans %d priority queue is full, this pkt is back to wait proc list.\n\r", curPkt_ptr->m_priority);
                //     r = ANOS_Pktd_Tx_Wait_ProcL_Add(curPkt_ptr);
                //     if (r != ANOS_EOK)
                //     {
                //         LOCAL_PRINTF("ERR: CAT wait proc list add failed in ha_trx_txhw stage!\n\r");
                //         return ANOS_ERROR;
                //     }
                // }

                r = ANOS_CAT_LMAC_Trans(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: cat wait trans enqueue failed in ha_trx_txhw!\n\r");
                    return ANOS_ERROR;
                }
            }
            else
            {
                /*
                //! 如果要测试ETH0极限速率 可直接将转发包释放
                ANOS_Pktd_Free_ItMask(curPkt_ptr);
                */

                r = ANOS_RAT_LMAC_Trans(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    ANOS_Pktd_Free_ItMask(curPkt_ptr);
                    LOCAL_PRINTF("ERR: rat wait trans enqueue failed in ha_trx_txhw!\n\r");
                    return ANOS_ERROR;
                }
            }
        }
        return ANOS_EOK;
    }

    // /**
    //  * @brief 检测 CAT 等待传输队列是否已满
    //  * @param f_priority uint8_t
    //  *        有效参数:
    //  *        - \b 0~7
    //  * @return ANOS_TRUE 队列已满
    //  *         ANOS_FALSE 队列未满
    //  *         ANOS_ERROR 队列优先级有误
    //  * @note 流量控制,防止入等待传输队列失败
    //  */
    // static anos_bool_t anos_cat_wait_transq_is_full(uint8_t f_priority)
    // {
    //     if (f_priority > 7)
    //     {
    //         LOCAL_PRINTF("CWR: This priority is usr_define.\n\r");
    //         /*
    //          * 用户队列,待补充 t_bug
    //          */
    //         return ANOS_ERROR;
    //     }

    //     switch (f_priority)
    //     {
    //     case 0:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_ctrl0_ptr));
    //     }
    //     case 1:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_ctrl1_ptr));
    //     }
    //     case 2:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_ctrl2_ptr));
    //     }
    //     case 3:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_ctrl3_ptr));
    //     }
    //     case 4:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_data0_ptr));
    //     }
    //     case 5:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_data1_ptr));
    //     }
    //     case 6:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_data2_ptr));
    //     }
    //     case 7:
    //     {
    //         return (anos_queue_is_full(g_anosTxWaitTransQ_data3_ptr));
    //     }
    //     default:
    //     {
    //         return ANOS_ERROR;
    //     }
    //     }
    // }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 获取硬件发送任务的任务描述符
     * @return anos_taskmd_t* 任务描述符指针:
     *         - 成功: 有效的任务描述符指针
     *         - 失败: ANOS_NULL
     * @note 用于获取任务句柄,供任务管理函数使用
     */
    anos_taskmd_t *Ha_TRX_TxHw_Task_Get_Taskmd(void)
    {
        return (fg_taskmd_ptr);
    }

    /**
     * @brief 将硬件发送任务注册并添加到指定服务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 任务注册并添加成功
     *         - \b ANOS_ERROR: 注册或添加失败
     * @note 任务初始化流程:
     *       - 注册任务到微服务框架
     *       - 将任务添加到微服务的任务队列
     *       任务负责将数据包从软件队列发送到硬件
     */
    anos_err_t Ha_TRX_TxHw_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
    {
        anos_err_t r = ANOS_EOK;
        // 主线程任务
        fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
                                           HA_TRX_TXHW_TASK_NAME,
                                           HA_TRX_TXHW_TASK_TYPE,
                                           HA_TRX_TXHW_TASK_PRIORITY,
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
            LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", HA_TRX_TXHW_TASK_NAME);
            return ANOS_ERROR;
        }

        // 调用微服务版本任务添加
        r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", HA_TRX_TXHW_TASK_NAME);
            return ANOS_ERROR;
        }

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中删除硬件发送任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效极数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务销毁流程:
     *       - 从微服务任务队列删除任务
     *       - 重置任务描述符指针
     *       注意: 此操作不会清理硬件队列中的待发送包
     */
    anos_err_t Ha_TRX_TxHw_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
        fg_taskmd_ptr = ANOS_NULL;

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 在服务中挂起硬件发送任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务挂起操作:
     *       - 暂停任务执行
     *       - 硬件发送操作将暂停
     *       - 注意临界区可能中断在中间状态
     */
    anos_err_t Ha_TRX_TxHw_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中恢复硬件发送任务
     * @param thisSvc_ptr 目标微服务描述符指针
     *        有效参数:
     *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
     * @return anos_err_t 操作状态:
     *         - \b ANOS_EOK: 操作成功
     * @note 任务恢复操作:
     *       - 重新激活任务执行
     *       - 会处理挂起期间积累的待发送包
     *       - 根据队列长度可能需要较长时间处理
     */
    anos_err_t Ha_TRX_TxHw_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
