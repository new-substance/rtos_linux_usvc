//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-29 19:48:14
 * File Name: anospkt_test.c
 * Module Name: anos net packet test
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-29
 * ------------------
 * Description:
 * 网络包测试
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
            Include
\*---------------------------*/
#include "anospkt_test.h"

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

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/
    // ANOS_Pktd_Alloc
    // ANOS_Pktd_Free
    // ANOS_Pktd_Alloc_ItMask
    // ANOS_Pktd_Free_ItMask
    // ANOS_Pktd_Rx_Wait_RcvL_Add
    // ANOS_Pktd_Rx_Wait_RcvL_Pop
    // ANOS_Pktd_Rx_Wait_ProcQ_Enq
    // ANOS_Pktd_Rx_Wait_ProcQ_Deq
    // ANOS_Pktd_Tx_Wait_ProcL_Add
    // ANOS_Pktd_Tx_Wait_ProcL_Pop
    // ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq
    // ANOS_Pktd_RAT_Tx_Wait_TransQ_Deq
    // ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq
    // ANOS_Pktd_CAT_Tx_Wait_TransQ_Deq

#define ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM (ANOS_PBUF_BUFFER_MAXNUM / 4) //! 以太网也会和这个抢pktd
#define ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM (ANOS_PBUF_BUFFER_MAXNUM / 4)

    /**
     * @brief ANOS_Pkt_Process_Test 网络包处理流程测试
     */
    void ANOS_Pkt_Process_Test(void)
    {
        anos_pktd_t *tmpTxPktd_ptr[ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM];
        anos_pktd_t *tmpRxPktd_ptr[ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM];
        uint32_t ix = 0;
        anos_err_t r;

        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM; ix++)
        {
            tmpTxPktd_ptr[ix] = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, 100);
        }
        LOCAL_PRINTF("DBG: Alloc Pktd Num = %d\n\r", ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM);
        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM; ix++)
        {
            tmpRxPktd_ptr[ix] = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, 100);
        }
        LOCAL_PRINTF("DBG: Alloc Pktd Num = %d\n\r", ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM);

        LOCAL_PRINTF("DBG: Tx Test Start!\n\r");
        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM; ix++)
        {
            r = ANOS_Pktd_Tx_Wait_ProcL_Add(tmpTxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: Tx_Wait_ProcL Add Num = %d\n\r", anos_list_count(g_anosTxWaitProcList_ptr));
        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM; ix++)
        {
            tmpTxPktd_ptr[ix] = ANOS_Pktd_Tx_Wait_ProcL_Pop();
            if (ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM / 2)
            {
                ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq(tmpTxPktd_ptr[ix]);
            }
            else
            {
                ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(e_txQ_priority_ctrl0, tmpTxPktd_ptr[ix]);
            }
        }
        LOCAL_PRINTF("DBG: TxWaitProcList After Pop Num = %d\n\r", anos_list_count(g_anosTxWaitProcList_ptr));
        LOCAL_PRINTF("DBG: TxWaitTransQ_rat Enq Num = %d\n\r", anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr));
        LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl0 Enq Num = %d\n\r", anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr));
        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM; ix++)
        {
            if (ix < ANOS_PKTD_PROCESS_TEST_PKTD_TX_NUM / 2)
            {
                tmpTxPktd_ptr[ix] = ANOS_Pktd_RAT_Tx_Wait_TransQ_Deq();
            }
            else
            {
                tmpTxPktd_ptr[ix] = ANOS_Pktd_CAT_Tx_Wait_TransQ_Deq(e_txQ_priority_ctrl0);
            }
            ANOS_Pktd_Free_ItMask(tmpTxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: TxWaitTransQ_rat After Deq Num = %d\n\r", anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr));
        LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl0 After Deq Num = %d\n\r", anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr));
        LOCAL_PRINTF("DBG: Tx Test Finished\n\r");
        LOCAL_PRINTF("DBG: \n\r");

        LOCAL_PRINTF("DBG: Rx Test Start!\n\r");
        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM; ix++)
        {
            r = ANOS_Pktd_Rx_Wait_RcvL_Add(tmpRxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: Rx_Wait_RcvL Add Num = %d\n\r", anos_list_count(g_anosRxWaitRcvList_ptr));

        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM; ix++)
        {
            tmpRxPktd_ptr[ix] = ANOS_Pktd_Rx_Wait_RcvL_Pop();
            ANOS_Pktd_Rx_Wait_AckQ_Enq(tmpRxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: Rx_Wait_RcvL After Pop Num = %d\n\r", anos_list_count(g_anosRxWaitRcvList_ptr));
        LOCAL_PRINTF("DBG: Rx_Wait_AckcQ Enq Num = %d\n\r", anos_queue_get_used(g_anosRxWaitAckQ_ptr));

        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM; ix++)
        {
            tmpRxPktd_ptr[ix] = ANOS_Pktd_Rx_Wait_AckQ_Deq();
            ANOS_Pktd_Rx_Wait_ProcQ_Enq(tmpRxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: Rx_Wait_AckcQ After Deq Num = %d\n\r", anos_queue_get_used(g_anosRxWaitAckQ_ptr));
        LOCAL_PRINTF("DBG: Rx_Wait_ProcQ After Rx_Wait_AckQ Deq Num = %d\n\r", anos_queue_get_used(g_anosRxWaitProcQ_ptr));

        for (ix = 0; ix < ANOS_PKTD_PROCESS_TEST_PKTD_RX_NUM; ix++)
        {
            tmpRxPktd_ptr[ix] = ANOS_Pktd_Rx_Wait_ProcQ_Deq();
            ANOS_Pktd_Free_ItMask(tmpRxPktd_ptr[ix]);
        }
        LOCAL_PRINTF("DBG: Rx_Wait_ProcQ Deq Num = %d\n\r", anos_queue_get_used(g_anosRxWaitProcQ_ptr));
        LOCAL_PRINTF("DBG: Rx Test Finished\n\r");

        LOCAL_PRINTF("DBG: Test Finished, Pktd Pool Idle Num = %d\n\r", anos_list_count(g_anosPktdList_ptr));
    }

#ifdef __cplusplus
}
#endif // Compatible C++