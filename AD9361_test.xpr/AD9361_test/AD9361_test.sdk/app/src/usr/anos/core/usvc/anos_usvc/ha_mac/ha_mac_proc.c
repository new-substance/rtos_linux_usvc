/*---------------------------*\
            Include
\*---------------------------*/
#include "ha_mac_proc.h" //"this_task.h"
#include "ha_mac_svc.h"  //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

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

#define HA_MAC_PROC_TASK_NAME "svct#-ha_mac-tx"
#define HA_MAC_PROC_TASK_TYPE e_tType_resident
#define HA_MAC_PROC_TASK_PRIORITY e_tPriority_1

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

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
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
        // 获取父服务
        anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
        fatherSvc_ptr = HA_Mac_Svc_Get_Usvcd();
        if (fatherSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
            return;
        }
        if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hamac)
        {
            LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
            return;
        }

        anos_list_t *thisHaMacRxList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacRxList);
        anos_list_t *curPktNode_ptr = ANOS_NULL;
        anos_pktd_t *curPkt_ptr = ANOS_NULL;
        anos_pktd_t *tmpPkt_ptr = ANOS_NULL;
        anos_pktd_t *itPkt_ptr = ANOS_NULL;
        while (1)
        {
            _critical_sec_start(pop);
            curPktNode_ptr = anos_pkt_list_pop_head(thisHaMacRxList_ptr);
            if (curPktNode_ptr == ANOS_NULL)
            {
                _critical_sec_end(pop);
                // LOCAL_PRINTF("------\n\r");
                break;
            }
            curPkt_ptr = anos_pkt_list_entry(curPktNode_ptr);
            _critical_sec_end(pop);

            // 根据帧类型分发给不同处理器
            uint8_t type = curPkt_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_frmCtrl.u.frm_type;
            switch (type)
            {
            case e_ieee80211_frm_type_probeRequest:
                r = ieee80211_ibss_mgmt_probe_req(&g_anos_ibss0, curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_mgmt_probe_req err\n\r");
                }
                r = ANOS_Pktd_Free_ItMask(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: free pbuf_ptr failed\n\r");
                }
                // anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
                break;
            case e_ieee80211_frm_type_probeResponse:
                r = ieee80211_ibss_rx_mgmt_probe_resp(&g_anos_ibss0, curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_probe_resp err\n\r");
                }
                r = ANOS_Pktd_Free_ItMask(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: free pbuf_ptr failed\n\r");
                }
                // itPkt_ptr =
                // anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
                break;
            case e_ieee80211_frm_type_beacon:
                r = ieee80211_ibss_rx_mgmt_beacon(&g_anos_ibss0, curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon err\n\r");
                }
                r = ANOS_Pktd_Free_ItMask(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: free pbuf_ptr failed\n\r");
                }
                // itPkt_ptr =
                // anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
                break;
            case e_ieee80211_frm_type_authentication:
                r = ieee80211_ibss_rx_mgmt_auth(&g_anos_ibss0, curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_auth err\n\r");
                }
                r = ANOS_Pktd_Free_ItMask(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: free pbuf_ptr failed\n\r");
                }
                // itPkt_ptr =
                //  anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
                break;
            case e_ieee80211_frm_type_deauthentication:
                r = ieee80211_ibss_rx_mgmt_deauth(&g_anos_ibss0, curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_deauth err\n\r");
                }
                r = ANOS_Pktd_Free_ItMask(curPkt_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: ieee80211_ibss_rx_mgmt_beacon: free pbuf_ptr failed\n\r");
                }
                // itPkt_ptr =
                //  anos_pkt_list_add_tail(&(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacTxList), itPkt_ptr);
                break;
            default:
                // LOCAL_PRINTF("CWR: _task[%s:%d] HAmac Management Unknow Frm Type\n\r", __FILE__, __LINE__);
                ANOS_Pktd_Free_ItMask(curPkt_ptr);
                break;
            }
        }

        return;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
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
        anos_err_t r = ANOS_EOK;
        anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
        fatherSvc_ptr = HA_Mac_Svc_Get_Usvcd();
        if (fatherSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("CWR: _task_ast[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }
        if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hamac)
        {
            LOCAL_PRINTF("ERR: _task_ast[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }

        anos_list_t *thisHaMacRxList_ptr = &(fatherSvc_ptr->mu_uSvcPrv.m_hamac.m_hamacRxList);
        if (thisHaMacRxList_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_ast[%s:%d] Rx List Invalid\n\r", __FILE__, __LINE__);
            return e_tAssert_err;
        }
        _critical_sec_start();
        if (anos_list_is_empty(thisHaMacRxList_ptr) == ANOS_FALSE)
        {
            return e_tAssert_run;
        }
        _critical_sec_end();

        // 不运行
        return e_tAssert_wait;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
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
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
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
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 获取任务描述符
     * @note
     */
    anos_taskmd_t *HA_Mac_PROC_TASK_Get_Taskmd(void)
    {
        return (fg_taskmd_ptr);
    }

    /**
     * @brief 在服务中注册并添加此任务
     * @note
     */
    anos_err_t HA_Mac_PROC_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
    {
        anos_err_t r = ANOS_EOK;
        // 主线程任务
        fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
                                           HA_MAC_PROC_TASK_NAME,
                                           HA_MAC_PROC_TASK_TYPE,
                                           HA_MAC_PROC_TASK_PRIORITY,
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
            LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", HA_MAC_PROC_TASK_NAME);
            return ANOS_ERROR;
        }

        // 调用微服务版本任务添加
        r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", HA_MAC_PROC_TASK_NAME);
            return ANOS_ERROR;
        }

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中删除此任务
     * @note
     */
    anos_err_t HA_Mac_PROC_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
        fg_taskmd_ptr = ANOS_NULL;

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 在服务中挂起此任务
     * @note
     */
    anos_err_t HA_Mac_PROC_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中恢复此任务
     * @note
     */
    anos_err_t HA_Mac_PROC_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++