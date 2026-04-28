//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-02 14:55:02
 * File Name: xbsp_sgdam_test.c
 * Module Name: XBSP SGDMA Test Code
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-02
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
/*---------------------------*\
            Include
\*---------------------------*/
#include "xbsp_sgdma_test.h"
#include "xbsp_scugic.h"
#include "xbsp_scutimer.h"
#include "xparameters.h"
#include "anospktd.h"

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

    static anos_err_t XBSP_SGDMA_Test_Tx_Static_Mem(xbsp_sgdma_devd_t *const f_sgdma_d_ptr, anos_mpd_t *const f_data_mpd_ptr, uint32_t f_usedBDNum);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief XBSP_SGDMA_Test_Tx_Static_Mem
     * @param f_sgdma_d_ptr xbsp_sgdma_devd_t *
     *        有效参数:
     *        - \b g_sgdma_d_ratTx
     *        - \b g_sgdma_d_catTx
     *        - \b g_sgdma_d_rx
     * @param f_data_mpd_ptr anos_mpd_t *
     *        有效参数:
     *        - \b g_anosRATTxDMABD_mpd
     *        - \b g_anosCATTxDMABD_mpd
     *        - \b g_anosRxDMABD_mpd
     *        - \b g_anosEthDMABD_mpd
     *        - \b g_anosPbuf_mpd
     *        - \b g_anosPktd_mpd
     *        - \b g_anosStad_mpd
     * @param f_usedBDNum uint32_t 测试使用的BD总数
     *        有效参数:
     *        - \b num 小于mpd内块数量(x_mpd.m_blockTotalNum)且小于最大BD数(ANOS_NET_BD_MAXNUM)
     * @return anos_err_t
     * @note SGDMA Tx 上电测试静态内存
     */
    static anos_err_t XBSP_SGDMA_Test_Tx_Static_Mem(xbsp_sgdma_devd_t *const f_sgdma_d_ptr, anos_mpd_t *const f_data_mpd_ptr, uint32_t f_usedBDNum)
    {
        anos_err_t r = 0;
        uint32_t *txDataPktFirst_ptr = f_data_mpd_ptr->m_baseAddr;                                       // 首DATA指针(8bits -> 32bits)
        uint32_t testDataPerSize = (f_data_mpd_ptr->m_blockPerSize / ANOS_SGDMA_INIT_TEST_DATA_LEN_DIV); // ECHO 测试下每块DATA的大小
        uint32_t txDataLenPerTrans = testDataPerSize * XBSP_SGDMA_INIT_TEST_TX_PKT_NUM_PER_TRANS;
        XAxiDma_BdRing *tmpTxRing_ptr;
        uint32_t testDataVal = ANOS_SGDMA_INIT_TEST_VAL;
        uint32_t ix;
        uint32_t jx;

        uint32_t freeBDNum;         // 空闲BD数
        uint32_t bdCtrBits;         // BD控制比特
        XAxiDma_Bd *tmpBDFirst_ptr; // 首BD指针
        XAxiDma_Bd *tmpBDCur_ptr;   // 现BD指针
        uint8_t *txDataPktCur_ptr;  // 现DATA指针

        if (__anos_unlikely(f_usedBDNum > f_sgdma_d_ptr->m_dmaBDBufNum))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Alloc to Much BD.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        tmpTxRing_ptr = XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        if (txDataLenPerTrans > tmpTxRing_ptr->MaxTransferLen)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Tx Total Tramsfer Length Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        for (ix = 0; ix < f_usedBDNum; ix++)
        {
            for (jx = 0; jx < testDataPerSize / 4; jx++)
            {
                txDataPktFirst_ptr[jx + ix * (testDataPerSize / 4)] = (uint32_t)(testDataVal & 0xFFFFFFFF);
                testDataVal = testDataVal + 1;
            }
            testDataVal = ANOS_SGDMA_INIT_TEST_VAL;
        }

        //* 在DMA传输之前刷新源数据缓存
        ANOS_DCacheFlushRange(txDataPktFirst_ptr, f_data_mpd_ptr->m_totalSize);

        //* 申请 tmpTxRing_ptr
        freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpTxRing_ptr);
        if (freeBDNum > f_sgdma_d_ptr->m_dmaBDBufNum)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD freeBDNum Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }
        else if (freeBDNum < f_usedBDNum)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD Need More freeBDNum.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        r = XAxiDma_BdRingAlloc(tmpTxRing_ptr, f_usedBDNum, &tmpBDFirst_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD Ring Alloc Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        txDataPktCur_ptr = txDataPktFirst_ptr;
        tmpBDCur_ptr = tmpBDFirst_ptr;

        //* BD内部成员信息设置
        // 每次传输有 XBSP_SGDMA_INIT_TEST_TX_PKT_NUM_PER_TRANS 块(默认为1)
        for (ix = 0; ix < f_usedBDNum; ix++)
        {
            bdCtrBits = 0;
            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, txDataPktCur_ptr);
            if (r != XST_SUCCESS)
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD_ix[%d] SetBufAddr Error.\n\r", f_sgdma_d_ptr->m_dmaDevID, ix);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, testDataPerSize, tmpTxRing_ptr->MaxTransferLen);
            if (r != XST_SUCCESS)
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD_ix[%d] SetLength Error.\n\r", f_sgdma_d_ptr->m_dmaDevID, ix);
                goto TAG_BDRingUnalloc;
            }

            uint32_t tmp_lenVal = XAxiDma_BdGetLength(tmpBDCur_ptr, tmpTxRing_ptr->MaxTransferLen);
            if (tmp_lenVal != testDataPerSize)
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD_ix[%d] SetLengthVal Error.\n\r", f_sgdma_d_ptr->m_dmaDevID, ix);
                LOCAL_PRINTF("	   Need Val is %08x, got %d .\n\r", testDataPerSize, tmp_lenVal);
                goto TAG_BDRingUnalloc;
            }

            //* 设置BD控制位(一般是起始BD-SOF和停止BD-EOF)和ID
            if (XBSP_SGDMA_INIT_TEST_TX_PKT_NUM_PER_TRANS == 1)
            {
                bdCtrBits |= XAXIDMA_BD_CTRL_TXSOF_MASK;
                bdCtrBits |= XAXIDMA_BD_CTRL_TXEOF_MASK;
            }
            else
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] No Such TX_PKT_NUM_PER_TRANS.\n\r", f_sgdma_d_ptr->m_dmaDevID);
                goto TAG_BDRingUnalloc;
            }

            XAxiDma_BdSetCtrl(tmpBDCur_ptr, bdCtrBits);
            XAxiDma_BdSetId(tmpBDCur_ptr, txDataPktCur_ptr);

            //* 选取下一个DATA和BD
            txDataPktCur_ptr += testDataPerSize;
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpTxRing_ptr, tmpBDCur_ptr);
        }

        //* 设置中断合并
        // 中断超时机制使DMA引擎在延迟时间段结束后生成中断
        // 1 Timeout Interval = 125´ (clock period of SG clock)
        r = XAxiDma_BdRingSetCoalesce(tmpTxRing_ptr, f_usedBDNum, 0);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Set Coalesce Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            goto TAG_BDRingUnalloc;
        }

        //* 将BD传递给硬件
        r = XAxiDma_BdRingToHw(tmpTxRing_ptr, f_usedBDNum, tmpBDFirst_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BD Ring To Hw Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingUnAlloc(tmpTxRing_ptr, f_usedBDNum, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief XBSP_SGDMA_Init_Test
     * @param none
     * @return anos_err_t
     * @note
     * XBSP_SGDMA_INIT_TEST_TX_STATIC_MEM 模式下:
     * SGDMA上电测试 仅在 ANOS_SGDMA_INIT_TEST_ENABLE == 1 模式下使用的测试内存初始化函数
     * 		RAT使用 Pbuf缓冲区的 0至1/4部分, CAT使用 Pbuf缓冲区的 1/4至1/2部分
     *		Rx 使用 Pbuf缓冲区的 1/2至3/4部分
     *
     * XBSP_SGDMA_INIT_TEST_TX_ALLOC_MEM 模式下:
     * 将使用 ANOS_Pktd_Alloc_ItMask 自动申请内存
     */
    anos_err_t XBSP_SGDMA_Init_Test(uint8_t f_testMod)
    {

        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Test Invalid.\n\r", g_sgdma_d_catTx.m_dmaDevID);

        // 		anos_err_t r = 0;

        // 		//* STATIC MEME 测试
        // 		if (f_testMod == XBSP_SGDMA_INIT_TEST_TX_STATIC_MEM)
        // 		{
        // 			//* g_sgdma_d_ratTx pwr test
        // 			r = XBSP_SGDMA_Test_Tx_Static_Mem(&g_sgdma_d_ratTx, &g_ratPbufTest_mpd, ANOS_SGDMA_INIT_TEST_PKT_NUM); // 内存对半分开测试
        // 			// r = XBSP_SGDMA_Test_Tx_Static_Mem(&g_sgdma_d_ratTx, &g_anosPbuf_mpd, ANOS_RAT_TX_DMA_BD_MAXNUM);	//全内存测试
        // 			if (r != ANOS_EOK)
        // 			{
        // 				LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] STATIC MEM Test Error.\n\r", g_sgdma_d_ratTx.m_dmaDevID);
        // 				return ANOS_ERROR;
        // 			}

        // 			//* g_sgdma_d_catTx pwr test
        // 			r = XBSP_SGDMA_Test_Tx_Static_Mem(&g_sgdma_d_catTx, &g_catPbufTest_mpd, ANOS_SGDMA_INIT_TEST_PKT_NUM); // 内存对半分开测试
        // 			// r = XBSP_SGDMA_Test_Tx_Static_Mem(&g_sgdma_d_catTx, &g_anosPbuf_mpd, ANOS_CAT_TX_DMA_BD_MAXNUM);	//全内存测试
        // 			if (r != ANOS_EOK)
        // 			{
        // 				LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] STATIC MEM Test Error.\n\r", g_sgdma_d_catTx.m_dmaDevID);
        // 				return ANOS_ERROR;
        // 			}
        // 		}

        // 		//* ALLOC MEME 测试
        // 		if (f_testMod == XBSP_SGDMA_INIT_TEST_TX_ALLOC_MEM)
        // 		{
        // 			anos_pktd_t *tmpPktdPtrArr_rat[ANOS_SGDMA_INIT_TEST_PKT_NUM];
        // 			anos_pktd_t *tmpPktdPtrArr_cat[ANOS_SGDMA_INIT_TEST_PKT_NUM];
        // 			uint32_t ix = 0;

        // #if (ANOS_SGDMA_INIT_TEST_MOD == XBSP_SGDMA_CAT_ECHO_MOD)
        // 			//* 使能 CAT Echo Mod 的时候 CAT 与Rx 内部互联 RAT 发送设为一直通过
        // 			for (ix = 0; ix < ANOS_SGDMA_INIT_TEST_PKT_NUM; ix++)
        // 			{
        // 				tmpPktdPtrArr_rat[ix] = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, 1024);
        // 			}
        // 			for (ix = 0; ix < ANOS_SGDMA_INIT_TEST_PKT_NUM; ix++)
        // 			{
        // 				// 强制改变处理状态以便穿透入队
        // 				tmpPktdPtrArr_rat[ix]->m_pktd_proc_sts[0] = ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK;
        // 				r = ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq(tmpPktdPtrArr_rat[ix]);
        // 				if (r != ANOS_EOK)
        // 				{
        // 					LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] ALLOC MEM Test Enq Error.\n\r", g_sgdma_d_ratTx.m_dmaDevID);
        // 					return ANOS_ERROR;
        // 				}
        // 			}
        // 			LOCAL_PRINTF("INF: DMA_DEV_ID[%d] After Tx_Wait_TransQ_Enq TxWaitTransQ used = %d\n\r",
        // 						 g_sgdma_d_ratTx.m_dmaDevID, anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr));
        // 			r = XBSP_SGDMA_RAT_Tx_BDRing_To_Hw(&g_sgdma_d_ratTx, g_anosTxWaitTransQ_rat_ptr);
        // 			if (r != ANOS_EOK)
        // 			{
        // 				LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] ALLOC MEM Test To HW Error.\n\r", g_sgdma_d_ratTx.m_dmaDevID);
        // 				return ANOS_ERROR;
        // 			}
        // #elif ((ANOS_SGDMA_INIT_TEST_MOD == XBSP_SGDMA_RAT_ECHO_MOD))
        // 		//* 使能 RAT Echo Mod 的时候 RAT 与Rx 内部互联 CAT 发送设为一直通过
        // 		for (ix = 0; ix < ANOS_SGDMA_INIT_TEST_PKT_NUM; ix++)
        // 		{
        // 			tmpPktdPtrArr_cat[ix] = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, 1024);
        // 		}
        // 		for (ix = 0; ix < ANOS_SGDMA_INIT_TEST_PKT_NUM; ix++)
        // 		{
        // 			// 强制改变处理状态以便穿透入队
        // 			tmpPktdPtrArr_cat[ix]->m_pktd_proc_sts[0] = ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK;
        // 			r = ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(g_anosTxWaitTransQ_ctrl0_ptr->m_priority,
        // 												  tmpPktdPtrArr_cat[ix]);
        // 			if (r != ANOS_EOK)
        // 			{
        // 				LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] ALLOC MEM Test Enq Error.\n\r", g_sgdma_d_catTx.m_dmaDevID);
        // 				return ANOS_ERROR;
        // 			}
        // 		}
        // 		LOCAL_PRINTF("INF: DMA_DEV_ID[%d] After Tx_Wait_TransQ_Enq TxWaitTransQ used = %d\n\r",
        // 					 g_sgdma_d_catTx.m_dmaDevID, anos_queue_get_used(g_anosTxWaitTransQ_ctrl0_ptr));
        // 		r = XBSP_SGDMA_CAT_Tx_BDRing_To_Hw(&g_sgdma_d_catTx, g_anosTxWaitTransQ_ctrl0_ptr);
        // 		if (r != ANOS_EOK)
        // 		{
        // 			LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] ALLOC MEM Test To HW Error.\n\r", g_sgdma_d_catTx.m_dmaDevID);
        // 			return ANOS_ERROR;
        // 		}
        // #else
        // 		LOCAL_PRINTF("CWR: No Such SGDMA Test Mode, If Work Mode, Don't Call This Function!\n\r");
        // #endif
        // 		}

        // 		return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
