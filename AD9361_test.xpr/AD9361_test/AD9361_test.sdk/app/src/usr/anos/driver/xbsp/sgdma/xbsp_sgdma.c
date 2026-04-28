//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-26 14:33:35
 * File Name: xbsp_sgdma.c
 * Module Name: xbsp_sgdma
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-26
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
#include "anosmp.h"
#include "xbsp_sgdma.h"
#include "xbsp_sgdma_test.h"
#include "xbsp_scugic.h"
#include "xparameters.h"
#include "xbsp_aux.h"
#include "anoscatlmac.h"
#include "anostime.h"
#include "ha_xat_dma_fifo.h"
//xyb_change
#include "Linux_to_Rtos_task.h"
#include "cmm_block.h"
#include "cmm_ocm.h"
#include "amp_service.h"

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

    XAxiDma g_sgdma_ratTx;
    XAxiDma g_sgdma_rx;
    XAxiDma g_sgdma_catTx;

    xbsp_sgdma_devd_t g_sgdma_d_ratTx;
    xbsp_sgdma_devd_t g_sgdma_d_rx;
    xbsp_sgdma_devd_t g_sgdma_d_catTx;

    uint32_t num_pkt_temp = 0;
    uint64_t start_time = 0;
    uint64_t end_time = 0;
    uint16_t pky_index = 0;

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    //* DMA中断处理(句柄)

    static void XBSP_SGDMA_RAT_Tx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr);
    static void XBSP_SGDMA_Rx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr);
    static void XBSP_SGDMA_CAT_Tx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr);

    //* DMA中断回调

    static anos_err_t XBSP_SGDMA_RAT_Tx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr);
    static anos_err_t XBSP_SGDMA_Rx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr);
    static anos_err_t XBSP_SGDMA_CAT_Tx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr);

    //* DMA设备初始化

    static anos_err_t XBSP_SGDMA_Tx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr);

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
    static anos_err_t XBSP_SGDMA_Rx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr, anos_mpd_t *const f_data_mpd_ptr);
#else
static anos_err_t XBSP_SGDMA_Rx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr);
#endif

    static uint32_t xbsp_cat_get_current_queue(int f_ix, uint32_t *f_queue_num_ptr);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief XBSP_SGDMA_RAT_Tx_Callback
     * @param f_sgdma_d_ptr XBSP SGDMA描述符
     * @return anos_err_t
     * @note RAT SGDMA发送回调函数 //t_bug:需要考虑CSMA协议完成中断才严谨!!!
     */
    static anos_err_t XBSP_SGDMA_RAT_Tx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {

        anos_err_t r = 0;
        XAxiDma_BdRing *tmpBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        int bdCnt;
        uint32_t bdSts;
        XAxiDma_Bd *tmpBDFirst_ptr;
        XAxiDma_Bd *tmpBDCur_ptr;
        uint32_t ix;

        //* 进入发送中断次数统计
        f_sgdma_d_ptr->m_dmaIntrCallbackNum++;

        //* 在DMA传输之前刷新源数据缓存
        ANOS_DCacheFlushRange((uint8_t *)f_sgdma_d_ptr->m_dmaBDBufBaseaddr, f_sgdma_d_ptr->m_dmaBDBufSize);

        //* 读取本次传输BD数目
        bdCnt = XAxiDma_BdRingFromHw(tmpBDRing_ptr, XAXIDMA_ALL_BDS, &tmpBDFirst_ptr);
        // LOCAL_PRINTF("INF: DMA_DEV_ID[%d] BdRingFromHw = %d\n\r", f_sgdma_d_ptr->m_dmaDevID, bdCnt);

        //* 检测BD发送状态
        tmpBDCur_ptr = tmpBDFirst_ptr;
        for (ix = 0; ix < bdCnt; ix++)
        {
            // 如果发生错误,DMA引擎将在BD处理停止后停止
            bdSts = XAxiDma_BdGetSts(tmpBDCur_ptr);
            if ((bdSts & XAXIDMA_BD_STS_ALL_ERR_MASK) ||
                (!(bdSts & XAXIDMA_BD_STS_COMPLETE_MASK)))
            {
                LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Tx Data Error In It Callback\n\r", f_sgdma_d_ptr->m_dmaDevID);
                r = XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
                if (r != XST_SUCCESS)
                {
                    LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Tx Data Error In It Callback and Free BD Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
                    return (ANOS_ERROR);
                }
                return (ANOS_ERROR);
                break;
            }

            // 获取绑定到该 BD 的 pktd 指针
            anos_pktd_t *pktd_ptr = (anos_pktd_t *)XAxiDma_BdGetId(tmpBDCur_ptr);
            if (pktd_ptr != ANOS_NULL)
            {
                // 1. 尝试从 Linux-RTOS 映射表中解绑 blk_idx
                uint32_t blk_idx = Linux_to_Rtos_Amp_Blk_Detach(pktd_ptr);

                if (blk_idx != INVALID_BLOCK_HANDLE)
                {
                    // 2. 如果是 Linux 发送的包，回馈通知 Linux 释放内存
                    Linux_to_Rtos_Notify_Linux_Free(blk_idx);
                }

                // 3. 释放 ANOS 内部的 pktd 描述符
                ANOS_Pktd_Free_ItMask(pktd_ptr);
            }

            // 如果使用RTOS我们可能需要释放连接到已处理BD的数据包缓冲区
            f_sgdma_d_ptr->m_damTxPktNum += 1;

            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpBDRing_ptr, tmpBDCur_ptr);
        }

        //* 释放所有已申请BD
        r = XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            return (ANOS_ERROR);
        }
        return ANOS_EOK;
    }

    /**
     * @brief XBSP_SGDMA_Rx_Callback
     * @param f_sgdma_d_ptr XBSP SGDMA描述符
     * @return anos_err_t
     * @note RX SGDMA回调函数
     */
    static anos_err_t XBSP_SGDMA_Rx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {
        anos_err_t r = ANOS_EOK;
        XAxiDma_BdRing *tmpBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetRxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        int bdCnt; // t_bug uint32_t ????
        uint32_t bdSts;
        XAxiDma_Bd *tmpBDFirst_ptr;
        XAxiDma_Bd *tmpBDCur_ptr;
        uint32_t ix;
        uint32_t pktRxWaitAckNum;

        uint16_t tmpPbufLen;
        anos_pktd_t *pktd_rxWaitAckQDeq_ptr;
        anos_pktd_t *tmp_pktd_ptr = ANOS_NULL;
        // XAxiDma_BdRing *rxBDRing_ptr;
        uint32_t bufLen;
        uint8_t *tmpBDLenAddr_ptr;

        //* 进入发送中断次数统计
        f_sgdma_d_ptr->m_dmaIntrCallbackNum++;

        //* 读取本次传输BD数目
        bdCnt = XAxiDma_BdRingFromHw(tmpBDRing_ptr, XAXIDMA_ALL_BDS, &tmpBDFirst_ptr);
        if (bdCnt == 0)
        {
            LOCAL_PRINTF("WAR: the bd cnt get from HW is 0!\n\r");
            return ANOS_EOK;
        }
        // LOCAL_PRINTF("INF: DMA_DEV_ID[%d] BdRingFromHw = %d\n\r", f_sgdma_d_ptr->m_dmaDevID, bdCnt);

        //* 检测BD接收状态
        tmpBDCur_ptr = tmpBDFirst_ptr;
        for (ix = 0; ix < bdCnt; ix++)
        {
            // 如果发生错误,DMA引擎将在BD处理停止后停止
            bdSts = XAxiDma_BdGetSts(tmpBDCur_ptr);
            if ((bdSts & XAXIDMA_BD_STS_ALL_ERR_MASK) ||
                (!(bdSts & XAXIDMA_BD_STS_COMPLETE_MASK)))
            {
                LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Rx Data Error In It Callback\n\r", f_sgdma_d_ptr->m_dmaDevID);
                XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
                return ANOS_ERROR;
            }

            f_sgdma_d_ptr->m_damRxPktNum += 1;
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpBDRing_ptr, tmpBDCur_ptr);
        }

        //* 用户入队函数
        // 获取等待确认队列(g_anosRxWaitAckQ)中成员数
        pktRxWaitAckNum = anos_queue_get_used(g_anosRxWaitAckQ_ptr);
        if (pktRxWaitAckNum == 0)
        {
            LOCAL_PRINTF("ERR: Rx wait Ack queue is empty\n\r");
            goto TAG_BDRingUnalloc;
        }
        if (__anos_unlikely(pktRxWaitAckNum < bdCnt))
        {
            // LOCAL_PRINTF("ERR: bdcnt doesn't match the num of g_anosRxWaitAckQ\n\r");
            LOCAL_PRINTF("ERR: bdcnt is more than the num of g_anosRxWaitAckQ\n\r");
            goto TAG_BDRingUnalloc;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;

        for (ix = 0; ix < bdCnt; ix++)
        {
            pktd_rxWaitAckQDeq_ptr = ANOS_Pktd_Rx_Wait_AckQ_Deq();
            if (__anos_unlikely(pktd_rxWaitAckQDeq_ptr == ANOS_NULL))
            {
                LOCAL_PRINTF("ERR: Rx Wait AckQ queue dequeues failed\n\r");
                goto TAG_BDRingUnalloc;
            }
            // // t_bug  (old) bufLen 和 BD内的长度 以及 帧内长度都能对上,这里要校验一下
            // (2025/6/30 20:23 update) 更新了收端 DMA 处理逻辑,现在包描述符申请的长度均为 最大长度,实际使用的长度从 BD 中获取

            // bufLen = anos_pktd_get_pbuf_len(pktd_rxWaitAckQDeq_ptr);
            tmpBDLenAddr_ptr = ((uint8_t *)tmpBDCur_ptr) + XBSP_SGDMA_BD_TRANS_LENGTH_REG_ADDR_OFFSET;
            bufLen = (*((uint32_t *)tmpBDLenAddr_ptr)) & XBSP_SGDMA_BD_TRANS_LENGTH_MASK;
            if (bufLen == 0)
            {
                LOCAL_PRINTF("ERR: Rx Wait AckQ PBUF Length = 0\n\r");
                goto TAG_BDRingUnalloc;
            }
            //* 更新包描述符相关成员信息
            pktd_rxWaitAckQDeq_ptr->m_payloadLen = bufLen;
            pktd_rxWaitAckQDeq_ptr->m_payload_end_ptr = pktd_rxWaitAckQDeq_ptr->m_payload_start_ptr + pktd_rxWaitAckQDeq_ptr->m_payloadLen - 1;

            //* 在CPU操作内存之前标记缓存无效
            ANOS_DCacheInvalidateRange(pktd_rxWaitAckQDeq_ptr->m_payload_start_ptr, pktd_rxWaitAckQDeq_ptr->m_payloadLen);
            r = ANOS_Pktd_Rx_Wait_ProcQ_Enq(pktd_rxWaitAckQDeq_ptr);
            if (__anos_unlikely(r != ANOS_EOK))
            {
                LOCAL_PRINTF("ERR: Rx Wait AckQ Rx_Wait_RcvL_Add Error\n\r");
                goto TAG_BDRingUnalloc;
            }

            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpBDRing_ptr, tmpBDCur_ptr);
        }

        r = XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Rx Data Noerror But Free BD Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return (ANOS_ERROR);
        }

        //* 重新分配 BD

        tmpBDRing_ptr = XAxiDma_GetRxRing(g_sgdma_d_rx.m_dmaInst_ptr);

        r = XAxiDma_BdRingAlloc(tmpBDRing_ptr, bdCnt, &tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ Failed BD Alloc\r\n");
            return ANOS_ERROR;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;

        tmpPbufLen = ANOS_PBUF_BUFFER_PER_SIZE - ANOS_PBUF_START_OFFSET_SIZE;

        if (__anos_unlikely(tmpPbufLen > tmpBDRing_ptr->MaxTransferLen || tmpPbufLen > ANOS_PBUF_BUFFER_PER_SIZE))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ Set Excessive BD Length Error.\n\r");
            goto TAG_BDRingUnalloc;
        }

        for (ix = 0; ix < bdCnt; ix++)
        {
            tmp_pktd_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, tmpPbufLen);
            if (__anos_unlikely(tmp_pktd_ptr == NULL))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Pop from Rx_Wait_RcvL Error.");
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, tmp_pktd_ptr->m_payload_start_ptr);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR:  Rx to AckQ Set BD Addr Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, tmpPbufLen, tmpBDRing_ptr->MaxTransferLen);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Set BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            XAxiDma_BdSetCtrl(tmpBDCur_ptr, 0);
            XAxiDma_BdSetId(tmpBDCur_ptr, tmp_pktd_ptr->m_payload_start_ptr);

            // * 将 PKTD 放入接受等待确认队列(g_anosRxWaitAckQ)中,并选取下一个BD
            // * 设置穿透
            anos_pktd_process_trace(tmp_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK);
            r = ANOS_Pktd_Rx_Wait_AckQ_Enq(tmp_pktd_ptr);
            if (__anos_unlikely(r != ANOS_EOK))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Rx_Wait_AckQ_Enq Error.\n\r");
                goto TAG_BDRingUnalloc;
            }
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpBDRing_ptr, tmpBDCur_ptr);
        }

        r = XAxiDma_BdRingToHw(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ BdRingToHw Error\n\r");
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief XBSP_SGDMA_CAT_Tx_Callback
     * @param f_sgdma_d_ptr XBSP SGDMA描述符
     * @return anos_err_t
     * @note CAT SGDMA发送回调函数
     */
    static anos_err_t XBSP_SGDMA_CAT_Tx_Callback(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {

        anos_err_t r = 0;
        XAxiDma_BdRing *tmpBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        int bdCnt;
        uint32_t bdSts;
        XAxiDma_Bd *tmpBDFirst_ptr;
        XAxiDma_Bd *tmpBDCur_ptr;
        uint32_t ix;
        anos_pktd_t *tmp_pktd_ptr;

        //* 进入发送中断次数统计
        f_sgdma_d_ptr->m_dmaIntrCallbackNum++;

        //* 在DMA传输刷新源数据缓存(在此处不是必须的,可以放进CPU内执行,只要保证每次处理前内存正确即可,写在这里是为了测试方便)
        // ANOS_DCacheFlushRange((uint8_t *)f_sgdma_d_ptr->m_dmaBDBufBaseaddr, f_sgdma_d_ptr->m_dmaBDBufSize);

        //* 读取本次传输BD数目
        bdCnt = XAxiDma_BdRingFromHw(tmpBDRing_ptr, XAXIDMA_ALL_BDS, &tmpBDFirst_ptr);
        // LOCAL_PRINTF("INF: DMA_DEV_ID[%d] BdRingFromHw = %d\n\r", f_sgdma_d_ptr->m_dmaDevID, bdCnt);

        //* 检测BD发送状态
        tmpBDCur_ptr = tmpBDFirst_ptr;
        for (ix = 0; ix < bdCnt; ix++)
        {
            // 如果发生错误,DMA引擎将在BD处理停止后停止
            bdSts = XAxiDma_BdGetSts(tmpBDCur_ptr);
            if ((bdSts & XAXIDMA_BD_STS_ALL_ERR_MASK) ||
                (!(bdSts & XAXIDMA_BD_STS_COMPLETE_MASK)))
            {
                LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Tx Data Error In It Callback\n\r", f_sgdma_d_ptr->m_dmaDevID);
                r = XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
                if (r != XST_SUCCESS)
                {
                    LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Tx Data Error And Free BD Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
                    return (ANOS_ERROR);
                }
                return (ANOS_ERROR);
            }
            // 释放已发送完成的 PKTD
            tmp_pktd_ptr = ANOS_Pktd_CAT_Tx_Wait_DoneQ_Deq();
            if (tmp_pktd_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Deq from CAT_Tx_Wait_DoneQ failed!\n\r");
                return ANOS_ERROR;
            }

            // if (tmp_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl == 0)
            // {
            // 	_critical_sec_start();
            // 	start_time = anos_queue_get_used(g_anosTxWaitDoneQ_cat_ptr);
            // 	_critical_sec_end();
            // 	start_time = (uint64_t)anos_get_gtime_us();
            // }

            // if (tmp_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl >= 32000)
            // {
            // 	end_time = (uint64_t)anos_get_gtime_us();
            // 	end_time++;
            // }
            // uint64_t usedTime = end_time - start_time;

            // if(pky_index == tmp_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_seqCtrl){
            //     pky_index++;
            // }
            // else{
            //     LOCAL_PRINTF("ERR: pkt seq_ctrl not matches!\n\r");
            // }
            // 需要ACK的包加入等待ACK队列
            if (tmp_pktd_ptr->m_retrans_ctr.m_needAck)
            {
                // 获取待ACK包现在时间
                tmp_pktd_ptr->m_recOpTimestamp = anos_get_gtime_ms();
                r = ANOS_CAT_Tx_Wait_ACK_Add(tmp_pktd_ptr);
                if (r != ANOS_EOK)
                {
                    LOCAL_PRINTF("ERR: add pkt to wait ack list failed in sgdma cat tx to hw!\n\r");
                    return ANOS_ERROR;
                }
            }
            else
            {
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
            }
            // 如果使用RTOS我们可能需要释放连接到已处理BD的数据包缓冲区
            f_sgdma_d_ptr->m_damTxPktNum += 1;
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpBDRing_ptr, tmpBDCur_ptr);
        }

        //* 释放所有已申请BD
        r = XAxiDma_BdRingFree(tmpBDRing_ptr, bdCnt, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Tx Data Noerror But Free BD Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return (ANOS_ERROR);
        }
    }

    /**
     * @brief XBSP_SGDMA_RAT_Tx_It_Handler
     * @param none
     * @return anos_err_t
     * @note RAT发送DMA中断服务句柄
     */
    static void XBSP_SGDMA_RAT_Tx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {
        XAxiDma_BdRing *tmpRATBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        uint32_t irqStatus;

        //* 读取并响应中断状态
        irqStatus = XAxiDma_BdRingGetIrq(tmpRATBDRing_ptr);

        //* 检测到无中断
        if (__anos_unlikely(!(irqStatus & XAXIDMA_IRQ_ALL_MASK)))
        {
            LOCAL_PRINTF("WAR: DMA_DEV_ID[%d] Got No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return;
        }

        //* 检测到错误中断
        if (__anos_unlikely((irqStatus & XAXIDMA_IRQ_ERROR_MASK)))
        {
            LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Got Error No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            if (DEBUG_LOCAL_LOG_OUTPUT == 1)
            {
                XAxiDma_BdRingDumpRegs(tmpRATBDRing_ptr);
            }
            return;
        }

        //* 检测到发送完成中断或DELAY中断
        if (__anos_likely((irqStatus & (XAXIDMA_IRQ_DELAY_MASK | XAXIDMA_IRQ_IOC_MASK))))
        {
            XBSP_SGDMA_RAT_Tx_Callback(f_sgdma_d_ptr);
        }
        //* 响应中断(防止重复中断)
        XAxiDma_BdRingAckIrq(tmpRATBDRing_ptr, irqStatus);
        return;
    }

    /**
     * @brief XBSP_SGDMA_Rx_It_Handler
     * @param none
     * @return anos_err_t
     * @note 接收DMA中断服务句柄
     */
    static void XBSP_SGDMA_Rx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {
        XAxiDma_BdRing *tmpRxBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetRxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        uint32_t irqStatus;

        //* 读取并响应中断状态
        irqStatus = XAxiDma_BdRingGetIrq(tmpRxBDRing_ptr);
        //* 检测到无中断
        if (__anos_unlikely(!(irqStatus & XAXIDMA_IRQ_ALL_MASK)))
        {
            LOCAL_PRINTF("WAR: DMA_DEV_ID[%d] Got No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return;
        }
        //* 检测到错误中断
        if (__anos_unlikely((irqStatus & XAXIDMA_IRQ_ERROR_MASK)))
        {
            LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Got Error No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            if (DEBUG_LOCAL_LOG_OUTPUT == 1)
            {
                XAxiDma_BdRingDumpRegs(tmpRxBDRing_ptr);
            }
            return;
        }
        //* 检测到发送完成中断或DELAY中断
        if (__anos_likely((irqStatus & (XAXIDMA_IRQ_DELAY_MASK | XAXIDMA_IRQ_IOC_MASK))))
        {
            XBSP_SGDMA_Rx_Callback(f_sgdma_d_ptr);
        }
        //* 响应中断(防止重复中断)
        XAxiDma_BdRingAckIrq(tmpRxBDRing_ptr, irqStatus);
        return;
    }

    /**
     * @brief XBSP_SGDMA_CAT_Tx_It_Handler
     * @param none
     * @return anos_err_t
     * @note CAT发送DMA中断服务句柄
     */
    static void XBSP_SGDMA_CAT_Tx_It_Handler(xbsp_sgdma_devd_t *f_sgdma_d_ptr)
    {

        XAxiDma_BdRing *tmpCATBDRing_ptr = (XAxiDma_BdRing *)XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr);
        uint32_t irqStatus;

        //* 读取并响应中断状态
        irqStatus = XAxiDma_BdRingGetIrq(tmpCATBDRing_ptr);

        //* 检测到无中断
        if (__anos_unlikely(!(irqStatus & XAXIDMA_IRQ_ALL_MASK)))
        {
            LOCAL_PRINTF("WAR: DMA_DEV_ID[%d] Got No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return;
        }

        //* 检测到错误中断
        if (__anos_unlikely((irqStatus & XAXIDMA_IRQ_ERROR_MASK)))
        {
            LOCAL_PRINTF("CWR: DMA_DEV_ID[%d] Got Error No It\n\r", f_sgdma_d_ptr->m_dmaDevID);
            if (DEBUG_LOCAL_LOG_OUTPUT == 1)
            {
                XAxiDma_BdRingDumpRegs(tmpCATBDRing_ptr);
            }
            return;
        }

        //* 检测到发送完成中断或DELAY中断
        if (__anos_likely((irqStatus & (XAXIDMA_IRQ_DELAY_MASK | XAXIDMA_IRQ_IOC_MASK))))
        {
            XBSP_SGDMA_CAT_Tx_Callback(f_sgdma_d_ptr);
        }
        //* 响应中断(防止重复中断)
        XAxiDma_BdRingAckIrq(tmpCATBDRing_ptr, irqStatus);
        return;
    }

    /**
     * @brief XBSP_SGDMA_Tx_Dev_Init
     * @param f_sgdma_d_ptr xbsp_sgdma_devd_t *
     *        有效参数:
     *        - \b g_sgdma_d_ratTx
     *        - \b g_sgdma_d_rx
     *        - \b g_sgdma_d_catTx
     * @return anos_err_t
     * @note SGDMA Tx 通用初始化
     */
    static anos_err_t XBSP_SGDMA_Tx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr)
    {
        anos_err_t r = 0;
        XAxiDma_Config *tmpAXIDMACfg_ptr;

        XAxiDma_BdRing *tmpBDRing_ptr;
        uint32_t tmpBDCnt;
        XAxiDma_Bd tmpBDTemplate;

        //* DMA 基本配置初始化
        // l2 设备初始化自检(注意自检会RSCAT设置!)
        r = XAxiDma_Selftest(f_sgdma_d_ptr->m_dmaInst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Selftest Error!\n\r", f_sgdma_d_ptr->m_dmaDevID);
        }

        tmpAXIDMACfg_ptr = XAxiDma_LookupConfig(f_sgdma_d_ptr->m_dmaDevID);
        if (__anos_unlikely(!tmpAXIDMACfg_ptr))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Lost Config\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        r = XAxiDma_CfgInitialize(f_sgdma_d_ptr->m_dmaInst_ptr, tmpAXIDMACfg_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Initialization Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        // SGDMA自检
        if (__anos_unlikely(!XAxiDma_HasSg(f_sgdma_d_ptr->m_dmaInst_ptr)))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA No SG Mod! \n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        //* SG模式 初始化
        tmpBDRing_ptr = XAxiDma_GetTxRing(f_sgdma_d_ptr->m_dmaInst_ptr); // GET BD环
        XAxiDma_BdRingIntDisable(tmpBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);   // 关闭DMA外设中断
        tmpBDCnt = XAxiDma_BdRingCntCalc(XAXIDMA_BD_MINIMUM_ALIGNMENT,
                                         f_sgdma_d_ptr->m_dmaBDBufSize); // 计数BD环内BD数目
        if (__anos_unlikely(tmpBDCnt != f_sgdma_d_ptr->m_dmaBDBufNum))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Block Num Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        r = XAxiDma_BdRingCreate(tmpBDRing_ptr,
                                 f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                                 f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                                 XAXIDMA_BD_MINIMUM_ALIGNMENT,
                                 tmpBDCnt); // 创建BD环
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Initialization Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        // 初始化BD并创建BD环克隆模版
        XAxiDma_BdClear(&tmpBDTemplate);
        r = XAxiDma_BdRingClone(tmpBDRing_ptr, &tmpBDTemplate);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Ring Clone Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        //* DMA 中断设置
        XScuGic_SetPriorityTriggerType(&g_scugic,
                                       f_sgdma_d_ptr->m_dmaIntrID,
                                       f_sgdma_d_ptr->m_dmaIntrPriority,
                                       f_sgdma_d_ptr->m_dmaIntrTrigger); // 设置较高中断优先级
        r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic,
                                          f_sgdma_d_ptr->m_dmaIntrID,
                                          (Xil_InterruptHandler)f_sgdma_d_ptr->m_dmaItHandler_ptr,
                                          (xbsp_sgdma_devd_t *)f_sgdma_d_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Connect Interrupt Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        XAxiDma_BdRingIntEnable(tmpBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);
        XScuGic_Enable(&g_scugic, f_sgdma_d_ptr->m_dmaIntrID);

        //* 开启BD环
        r = XAxiDma_BdRingStart(tmpBDRing_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Bd Ring Start Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
    /**
     * @brief XBSP_SGDMA_Rx_Dev_Init
     * @param f_sgdma_d_ptr xbsp_sgdma_devd_t *
     *        有效参数:
     *        - \b g_sgdma_d_ratTx
     *        - \b g_sgdma_d_rx
     *        - \b g_sgdma_d_catTx
     * @param f_data_mpd_ptr anos_mpd_t *
     *        有效参数:
     *        - \b g_rxPbufTest_mpd 测试内存
     * @return anos_err_t
     * @note SGDMA Rx 通用初始化(Test)
     */
    static anos_err_t XBSP_SGDMA_Rx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr, anos_mpd_t *const f_data_mpd_ptr)
    {
        anos_err_t r = 0;
        XAxiDma_Config *tmpAXIDMACfg_ptr;

        XAxiDma_BdRing *rxBDRing_ptr;
        uint32_t tmpBDCnt;
        uint32_t rxfreeBDCnt;
        XAxiDma_Bd tmpBDTemplate;
        XAxiDma_Bd *tmpBDFirst_ptr;
        XAxiDma_Bd *tmpBDCur_ptr;
        uint8_t *rxDataPktCur_ptr;
        uint32_t testDataPerSize = (f_data_mpd_ptr->m_blockPerSize / ANOS_SGDMA_INIT_TEST_DATA_LEN_DIV); // ECHO 测试下每块DATA的大小
        uint32_t ix;
        anos_pktd_t *temp_pkt_d;
        uint16_t temp_len;

        //* DMA 基本配置初始化

        // l2 设备初始化自检(注意自检会RSCAT设置!)
        r = XAxiDma_Selftest(f_sgdma_d_ptr->m_dmaInst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Selftest Error!\n\r", f_sgdma_d_ptr->m_dmaDevID);
        }

        tmpAXIDMACfg_ptr = XAxiDma_LookupConfig(f_sgdma_d_ptr->m_dmaDevID);
        if (__anos_unlikely(!tmpAXIDMACfg_ptr))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Lost Config\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        r = XAxiDma_CfgInitialize(f_sgdma_d_ptr->m_dmaInst_ptr, tmpAXIDMACfg_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Initialization Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        if (__anos_unlikely(!XAxiDma_HasSg(f_sgdma_d_ptr->m_dmaInst_ptr)))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA No SG Mod! \n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        //* SG模式 初始化
        rxBDRing_ptr = XAxiDma_GetRxRing(f_sgdma_d_ptr->m_dmaInst_ptr); // GET BD环
        XAxiDma_BdRingIntDisable(rxBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);   // 关闭DMA外设中断
        tmpBDCnt = XAxiDma_BdRingCntCalc(XAXIDMA_BD_MINIMUM_ALIGNMENT,
                                         f_sgdma_d_ptr->m_dmaBDBufSize); // 计数BD环内BD数目
        if (__anos_unlikely(tmpBDCnt != f_sgdma_d_ptr->m_dmaBDBufNum))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Block Num Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        r = XAxiDma_BdRingCreate(rxBDRing_ptr,
                                 f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                                 f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                                 XAXIDMA_BD_MINIMUM_ALIGNMENT,
                                 tmpBDCnt); // 创建BD环
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Initialization Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        // 初始化BD并创建BD环克隆模版
        XAxiDma_BdClear(&tmpBDTemplate);
        r = XAxiDma_BdRingClone(rxBDRing_ptr, &tmpBDTemplate);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Ring Clone Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        //* DMA 中断初始化
        XScuGic_SetPriorityTriggerType(&g_scugic,
                                       f_sgdma_d_ptr->m_dmaIntrID,
                                       f_sgdma_d_ptr->m_dmaIntrPriority,
                                       f_sgdma_d_ptr->m_dmaIntrTrigger); // 设置较高中断优先级
        r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, f_sgdma_d_ptr->m_dmaIntrID,
                                          (Xil_InterruptHandler)f_sgdma_d_ptr->m_dmaItHandler_ptr,
                                          (xbsp_sgdma_devd_t *)f_sgdma_d_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Connect Interrupt Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        // 默认每个中断均进行响应,这同时需要PL进行中断合并来配合
        // 最终达到的效果是 发端每次调度仅触发1个中断,收端仅响应触发1个中断
        // r = XAxiDma_BdRingSetCoalesce(rxBDRing_ptr, 16, 0); // t_bug 此函数在此意义不大
        // r = XAxiDma_BdRingSetCoalesce(rxBDRing_ptr, ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM, 0);
        // if (__anos_unlikely(r != XST_SUCCESS))
        // {
        //     LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Set Coalesce Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        //     return ANOS_ERROR;
        // }
        // (2025/6/30 20:27 update) 更新了收端 DMA 处理逻辑,收端不再设置中断合并,Xilinx 支持一个接收中断处理多个 BD

        // 开启DMA外设中断
        XAxiDma_BdRingIntEnable(rxBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);
        XScuGic_Enable(&g_scugic, f_sgdma_d_ptr->m_dmaIntrID);

        // 开启BD环
        r = XAxiDma_BdRingStart(rxBDRing_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Bd Ring Start Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        /**
         * @note 以下代码在初期测试时使用,后期 Rx Free BD 的申请放入了
         * 		由 DMA_DATA_CTRL_RX 控制的中断中,此处上电分配初始化已经
         * 		不需要
         *      (2025/6/30 20:29 update) 更新了收端 DMA 处理逻辑,在初始化时直接把所有 BD 分配下去,动态维持
         *                               BD 数量稳定在可分配的最大数目.
         *                               以下参数需要重新考虑或修改:
         *                                  ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM
         */

        //* 计数Free BD
        rxfreeBDCnt = XAxiDma_BdRingGetFreeCnt(rxBDRing_ptr);
        // LOCAL_PRINTF("INF: Rx DMA DMA_DEV_ID[%d] Initial Free BD = %d.\n\r", f_sgdma_d_ptr->m_dmaDevID, rxfreeBDCnt);
        if (__anos_unlikely(rxfreeBDCnt < ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM)) // t_bug 坑
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Get Free BD Error.\r\n", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        //* 将Free BD与对应内存绑定
        r = XAxiDma_BdRingAlloc(rxBDRing_ptr, ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM, &tmpBDFirst_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Ring Alloc Error.\r\n", f_sgdma_d_ptr->m_dmaDevID);
            return ANOS_ERROR;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;
        // rxDataPktCur_ptr = f_data_mpd_ptr->m_baseAddr;

        for (ix = 0; ix < ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM; ix++)
        {

            temp_len = ANOS_PBUF_BUFFER_PER_SIZE - ANOS_PBUF_START_OFFSET_SIZE;
            if (__anos_unlikely(temp_len > rxBDRing_ptr->MaxTransferLen || temp_len > ANOS_PBUF_BUFFER_PER_SIZE))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Set Excessive BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(temp_pkt_d);
                goto TAG_BDRingUnalloc;
            }

            temp_pkt_d = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, temp_len);
            if (temp_pkt_d == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Rx DMA Initilization allocates pktd failed in XBSP_SGDMA_Rx_Dev_Init !\n\r");
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, temp_pkt_d->m_payload_start_ptr);
            if (r != XST_SUCCESS)
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Rx Set Data Buffer Addr = %08x Error on BD [%08x] .\r\n",
                             f_sgdma_d_ptr->m_dmaDevID, temp_pkt_d->m_payload_start_ptr, tmpBDCur_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, temp_len, rxBDRing_ptr->MaxTransferLen);
            if (r != XST_SUCCESS)
            {
                LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Rx Set Data Length = %d Error on BD [%08x] .\r\n",
                             f_sgdma_d_ptr->m_dmaDevID, temp_len, tmpBDCur_ptr);
                goto TAG_BDRingUnalloc;
            }

            //* 接收BD不需要设置任何 SOF/EOF 控制位, 硬件会自动将每个流的 SOF/EOF 状态置位
            XAxiDma_BdSetCtrl(tmpBDCur_ptr, 0);
            XAxiDma_BdSetId(tmpBDCur_ptr, temp_pkt_d->m_payload_start_ptr);

            //* 设置穿透
            anos_pktd_process_trace(temp_pkt_d, ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK);
            ANOS_Pktd_Rx_Wait_AckQ_Enq(temp_pkt_d);

            // rxDataPktCur_ptr += testDataPerSize;
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(rxBDRing_ptr, tmpBDCur_ptr);
        }

        r = XAxiDma_BdRingToHw(rxBDRing_ptr, ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM, tmpBDFirst_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BdRingToHw Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingUnAlloc(rxBDRing_ptr, ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }
#else
/**
 * @brief XBSP_SGDMA_Rx_Dev_Init
 * @param f_sgdma_d_ptr xbsp_sgdma_devd_t *
 *        有效参数:
 *        - \b g_sgdma_d_ratTx
 *        - \b g_sgdma_d_rx
 *        - \b g_sgdma_d_catTx
 * @return anos_err_t
 * @note SGDMA Rx 通用初始化(Normal)
 */
static anos_err_t XBSP_SGDMA_Rx_Dev_Init(xbsp_sgdma_devd_t *const f_sgdma_d_ptr)
{
    anos_err_t r = 0;
    XAxiDma_Config *tmpAXIDMACfg_ptr;
    XAxiDma_BdRing *rxBDRing_ptr;
    uint32_t tmpBDCnt;
    uint32_t rxfreeBDCnt;
    XAxiDma_Bd tmpBDTemplate;
    XAxiDma_Bd *tmpBDFirst_ptr;
    XAxiDma_Bd *tmpBDCur_ptr;
    uint8_t *rxDataPktCur_ptr;
    uint32_t ix;
    anos_pktd_t *temp_pkt_d = ANOS_NULL;
    uint16_t temp_len;

    //* DMA 基本配置初始化

    // l2 设备初始化自检(注意自检会RESET设置!)
    r = XAxiDma_Selftest(f_sgdma_d_ptr->m_dmaInst_ptr);
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Selftest Error!\n\r", f_sgdma_d_ptr->m_dmaDevID);
    }

    tmpAXIDMACfg_ptr = XAxiDma_LookupConfig(f_sgdma_d_ptr->m_dmaDevID);
    if (__anos_unlikely(!tmpAXIDMACfg_ptr))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Lost Config\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    r = XAxiDma_CfgInitialize(f_sgdma_d_ptr->m_dmaInst_ptr, tmpAXIDMACfg_ptr);
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Initialization Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    if (__anos_unlikely(!XAxiDma_HasSg(f_sgdma_d_ptr->m_dmaInst_ptr)))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA No SG Mod! \n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    //* SG模式 初始化
    rxBDRing_ptr = XAxiDma_GetRxRing(f_sgdma_d_ptr->m_dmaInst_ptr); // GET BD环
    XAxiDma_BdRingIntDisable(rxBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);   // 关闭DMA外设中断
    tmpBDCnt = XAxiDma_BdRingCntCalc(XAXIDMA_BD_MINIMUM_ALIGNMENT,
                                     f_sgdma_d_ptr->m_dmaBDBufSize); // 计数BD环内BD数目
    if (__anos_unlikely(tmpBDCnt != f_sgdma_d_ptr->m_dmaBDBufNum))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Block Num Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    r = XAxiDma_BdRingCreate(rxBDRing_ptr,
                             f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                             f_sgdma_d_ptr->m_dmaBDBufBaseaddr,
                             XAXIDMA_BD_MINIMUM_ALIGNMENT,
                             tmpBDCnt); // 创建BD环
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Initialization Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    // 初始化BD并创建BD环克隆模版
    XAxiDma_BdClear(&tmpBDTemplate);
    r = XAxiDma_BdRingClone(rxBDRing_ptr, &tmpBDTemplate);
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Ring Clone Error.\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    //* DMA 中断初始化
    XScuGic_SetPriorityTriggerType(&g_scugic,
                                   f_sgdma_d_ptr->m_dmaIntrID,
                                   f_sgdma_d_ptr->m_dmaIntrPriority,
                                   f_sgdma_d_ptr->m_dmaIntrTrigger); // 设置较高中断优先级
    r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, f_sgdma_d_ptr->m_dmaIntrID,
                                      (Xil_InterruptHandler)f_sgdma_d_ptr->m_dmaItHandler_ptr,
                                      (xbsp_sgdma_devd_t *)f_sgdma_d_ptr);
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Connect Interrupt Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    // 开启DMA外设中断
    XAxiDma_BdRingIntEnable(rxBDRing_ptr, XAXIDMA_IRQ_ALL_MASK);
    XScuGic_Enable(&g_scugic, f_sgdma_d_ptr->m_dmaIntrID);

    // 开启BD环
    r = XAxiDma_BdRingStart(rxBDRing_ptr);
    if (__anos_unlikely(r != XST_SUCCESS))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Bd Ring Start Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    //* 计数Free BD
    rxfreeBDCnt = XAxiDma_BdRingGetFreeCnt(rxBDRing_ptr);
    // LOCAL_PRINTF("INF: Rx DMA DMA_DEV_ID[%d] Initial Free BD = %d.\n\r", f_sgdma_d_ptr->m_dmaDevID, rxfreeBDCnt);
    if (__anos_unlikely(rxfreeBDCnt != ANOS_RX_DMA_BD_MAXNUM))
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA Get Free BD Error.\r\n", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    //* 将Free BD与对应内存绑定
    r = XAxiDma_BdRingAlloc(rxBDRing_ptr, rxfreeBDCnt, &tmpBDFirst_ptr);
    if (r != XST_SUCCESS)
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] DMA BD Ring Alloc Error.\r\n", f_sgdma_d_ptr->m_dmaDevID);
        return ANOS_ERROR;
    }

    tmpBDCur_ptr = tmpBDFirst_ptr;
    for (ix = 0; ix < rxfreeBDCnt; ix++)
    {
        temp_len = ANOS_PBUF_BUFFER_PER_SIZE - ANOS_PBUF_START_OFFSET_SIZE;
        if (__anos_unlikely(temp_len > rxBDRing_ptr->MaxTransferLen || temp_len > ANOS_PBUF_BUFFER_PER_SIZE))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ Set Excessive BD Length Error.\n\r");
            goto TAG_BDRingUnalloc;
        }

        temp_pkt_d = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, temp_len);
        if (temp_pkt_d == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Rx DMA Initilization allocates pktd failed in XBSP_SGDMA_Rx_Dev_Init !\n\r");
            goto TAG_BDRingUnalloc;
        }

        r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, temp_pkt_d->m_payload_start_ptr);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Rx Set Data Buffer Addr = %08x Error on BD [%08x] .\r\n",
                         f_sgdma_d_ptr->m_dmaDevID, temp_pkt_d->m_payload_start_ptr, tmpBDCur_ptr);
            goto TAG_BDRingUnalloc;
        }

        r = XAxiDma_BdSetLength(tmpBDCur_ptr, temp_len, rxBDRing_ptr->MaxTransferLen);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] Rx Set Data Length = %d Error on BD [%08x] .\r\n",
                         f_sgdma_d_ptr->m_dmaDevID, temp_len, tmpBDCur_ptr);
            goto TAG_BDRingUnalloc;
        }

        //* 接收BD不需要设置任何 SOF/EOF 控制位, 硬件会自动将每个流的 SOF/EOF 状态置位
        XAxiDma_BdSetCtrl(tmpBDCur_ptr, 0);
        XAxiDma_BdSetId(tmpBDCur_ptr, temp_pkt_d->m_payload_start_ptr);

        //* 设置穿透
        anos_pktd_process_trace(temp_pkt_d, ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK);
        ANOS_Pktd_Rx_Wait_AckQ_Enq(temp_pkt_d);
        tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(rxBDRing_ptr, tmpBDCur_ptr);
    }

    r = XAxiDma_BdRingToHw(rxBDRing_ptr, rxfreeBDCnt, tmpBDFirst_ptr);
    if (r != XST_SUCCESS)
    {
        LOCAL_PRINTF("ERR: DMA_DEV_ID[%d] BdRingToHw Error\n\r", f_sgdma_d_ptr->m_dmaDevID);
        goto TAG_BDRingUnalloc;
    }

    return ANOS_EOK;

TAG_BDRingUnalloc:
    XAxiDma_BdRingUnAlloc(rxBDRing_ptr, rxfreeBDCnt, tmpBDFirst_ptr);
    return ANOS_ERROR;
}
#endif

    static uint32_t xbsp_cat_get_current_queue(int f_ix, uint32_t *f_queue_num_ptr)
    {
        uint32_t i;
        for (i = 0; i < 8; i++)
        {
            if (f_ix < f_queue_num_ptr[i])
            {
                break;
            }
        }

        return i;
    }

    /**
     * @brief XBSP_SGDMA_Set_Work_Mod
     * @param f_workMod uint8_t
     *        有效参数:
     *        - \b XBSP_SGDMA_WORK_MOD
     *        - \b XBSP_SGDMA_RAT_ECHO_MOD
     *        - \b XBSP_SGDMA_CAT_ECHO_MOD
     * @return anos_err_t
     * @note 设置SGDAM工作模式,仅建议在DAM初始化中调用,因此并未extern
     * 		 虽然本人测试过了"内部模块"的快速切换能力,但没有严格考虑AXIS
     * 		 协议(虽然大概率不会出问题),因此不建议在初始化流程结束后再改变
     * 		 DMA工作模式
     *						cat_to_phy
     * 			       ,---- -----------------------> to_rat
     * 			      /
     * 	fm_rat	---->/
     * 			     \
     * 			      \ 	cat_to_mux
     * 			       '---- ----------------.
     * 			                             |
     * 	 (Set_Work_Mod Ctr)		 .           |
     * 	aaio_dmaTestCtr_iw2	-->,/ |          |
     * 			               /  |<----------\
     * 			               |  |
     * 			               |  |
     * 	to_rx <----------------|  |<----------------- fm_mac
     * 			               |  |
     * 			               |  |
     * 			               |  |<----------.
     * 			               -, |          |
     * 			                 '\          |
     * 			            cat_to_mux      |
     * 			       ,-------------------- \
     * 			      /
     * 	fm_mslt ---->/
     * 			     \
     * 			      \     cat_to_phy
     * 			       '---- -------------------------> to_cat
     */
    anos_err_t XBSP_SGDMA_Set_Work_Mod(uint8_t f_workMod)
    {
        uint32_t curWorkMod = 0;
        switch (f_workMod)
        {
        case XBSP_SGDMA_WORK_MOD:
        {
            XBSP_Aux_Set_SGDMA_Work_Mod(XBSP_AUX_SGDMA_WORK_MOD);
            break;
        }
        case XBSP_SGDMA_RAT_ECHO_MOD:
        {
            XBSP_Aux_Set_SGDMA_Work_Mod(XBSP_AUX_SGDMA_RAT_ECHO_MOD);
            break;
        }
        case XBSP_SGDMA_CAT_ECHO_MOD:
        {
            XBSP_Aux_Set_SGDMA_Work_Mod(XBSP_AUX_SGDMA_CAT_ECHO_MOD);
            break;
        }

        default:
        {
            XBSP_Aux_Set_SGDMA_Work_Mod(XBSP_AUX_SGDMA_WORK_MOD);
            break;
        }
        }

        curWorkMod = XBSP_Aux_Get_SGDMA_Work_Mod();
        if (curWorkMod != f_workMod)
        {
            LOCAL_PRINTF("ERR: Set DMA Work Mod Error\n\r");
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                Related referential function body
    \*-------------------------------------------------------*/

    /**
     * @brief XBSP_SGDMA_Init
     * @param none
     * @return anos_err_t
     * @note 必须在GIC初始化完成后调用,另外注意此模块依赖 ANOS_PKTD 的正确初始化
     */
    anos_err_t XBSP_SGDMA_Init(void)
    {
        anos_err_t r = 0;

        //* SGDMA描述符初始化
        g_sgdma_d_ratTx.m_dmaInst_ptr = &g_sgdma_ratTx;
        g_sgdma_d_ratTx.m_dmaDevID = XBSP_AXIDMA_RAT_TX_DEV_ID;
        g_sgdma_d_ratTx.m_dmaIntrID = XBSP_AXIDMA_RAT_TX_INTR_ID;
        g_sgdma_d_ratTx.m_dmaIntrCallbackNum = 0;
        g_sgdma_d_ratTx.m_dmaBDBufBaseaddr = ANOS_RAT_TX_DMA_BD_BASEADDR;
        g_sgdma_d_ratTx.m_dmaBDBufSize = ANOS_RAT_TX_DMA_BD_BUFFER_SIZE;
        g_sgdma_d_ratTx.m_dmaIntrPriority = 0x30;
        g_sgdma_d_ratTx.m_dmaIntrTrigger = 0x01;
        g_sgdma_d_ratTx.m_dmaBDBufNum = ANOS_RAT_TX_DMA_BD_MAXNUM;
        g_sgdma_d_ratTx.m_dmaItHandler_ptr = XBSP_SGDMA_RAT_Tx_It_Handler;
        g_sgdma_d_ratTx.m_damTxPktNum = 0;
        g_sgdma_d_ratTx.m_damRxPktNum = 0;

        g_sgdma_d_rx.m_dmaInst_ptr = &g_sgdma_rx;
        g_sgdma_d_rx.m_dmaDevID = XBSP_AXIDMA_RX_DEV_ID;
        g_sgdma_d_rx.m_dmaIntrID = XBSP_AXIDMA_RX_INTR_ID;
        g_sgdma_d_rx.m_dmaIntrCallbackNum = 0;
        g_sgdma_d_rx.m_dmaBDBufBaseaddr = ANOS_RX_DMA_BD_BASEADDR;
        g_sgdma_d_rx.m_dmaBDBufSize = ANOS_RX_DMA_BD_BUFFER_SIZE;
        g_sgdma_d_rx.m_dmaIntrPriority = 0x10;
        g_sgdma_d_rx.m_dmaIntrTrigger = 0x01;
        g_sgdma_d_rx.m_dmaBDBufNum = ANOS_RX_DMA_BD_MAXNUM;
        g_sgdma_d_rx.m_dmaItHandler_ptr = XBSP_SGDMA_Rx_It_Handler;
        g_sgdma_d_rx.m_damTxPktNum = 0;
        g_sgdma_d_rx.m_damRxPktNum = 0;

        g_sgdma_d_catTx.m_dmaInst_ptr = &g_sgdma_catTx;
        g_sgdma_d_catTx.m_dmaDevID = XBSP_AXIDMA_CAT_TX_DEV_ID;
        g_sgdma_d_catTx.m_dmaIntrID = XBSP_AXIDMA_CAT_TX_INTR_ID;
        g_sgdma_d_catTx.m_dmaIntrCallbackNum = 0;
        g_sgdma_d_catTx.m_dmaBDBufBaseaddr = ANOS_CAT_TX_DMA_BD_BASEADDR;
        g_sgdma_d_catTx.m_dmaBDBufSize = ANOS_CAT_TX_DMA_BD_BUFFER_SIZE;
        g_sgdma_d_catTx.m_dmaIntrPriority = 0x20;
        g_sgdma_d_catTx.m_dmaIntrTrigger = 0x01;
        g_sgdma_d_catTx.m_dmaBDBufNum = ANOS_CAT_TX_DMA_BD_MAXNUM;
        g_sgdma_d_catTx.m_dmaItHandler_ptr = XBSP_SGDMA_CAT_Tx_It_Handler;
        g_sgdma_d_catTx.m_damTxPktNum = 0;
        g_sgdma_d_catTx.m_damRxPktNum = 0;

        //* 关闭 PL DMA BD缓存 (不启用特殊DMA功能的话不需要)
        // Xil_SetTlbAttributes(g_anosRATTxDMABD_mpd.m_baseAddr, 0xc02);

        //* 设备初始化

#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
        XBSP_SGDMA_Set_Work_Mod(ANOS_SGDMA_INIT_TEST_MOD);
#else
    XBSP_SGDMA_Set_Work_Mod(XBSP_SGDMA_WORK_MOD);
#endif

        XBSP_SGDMA_Tx_Dev_Init(&g_sgdma_d_ratTx);
        XBSP_SGDMA_Tx_Dev_Init(&g_sgdma_d_catTx);
#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
        XBSP_SGDMA_Rx_Dev_Init(&g_sgdma_d_rx, &g_rxPbufTest_mpd);
#else
    XBSP_SGDMA_Rx_Dev_Init(&g_sgdma_d_rx);
#endif

        return ANOS_EOK;
    }

    /**
     * @brief XBSP_SGDMA_RAT_Tx_BDRing_To_Hw
     * @param f_sgdma_rat_d_ptr (xbsp_sgdma_devd_t *const)
     *        有效参数:
     *        - \b &g_sgdma_d_ratTx
     * @param f_ratTransQ_ptr (anos_queue_rat_transq_t *const)
     *        有效参数:
     *        - \b g_anosTxWaitTransQ_rat_ptr
     * @return anos_err_t
     * @note 读取RAT待发送队列,计数队列长度后根据可用BD数自动申请BD数目,打包
     * 设置起始终止BD,释放 PKTD,设置中断合并(仅触发1次中断,除非发送长度过长),
     * 并最终上交 DMA Hw
     */
    static uint32_t fg_ratTotalTxNum = 0;
    anos_err_t XBSP_SGDMA_RAT_Tx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_rat_d_ptr,
                                              anos_queue_rat_transq_t *const f_ratTransQ_ptr) // (Out It) ItMask
    {
        anos_err_t r = 0;

        uint32_t pktNeedToTransNum; // 本次需要发送的包数
        // uint32_t txDataLenPerTrans;	   // 本次传输的多个BD指向内容的总长度
        uint32_t freeBDNum;            // 空闲BD数
        uint32_t bdCtrBits;            // BD控制比特
        XAxiDma_BdRing *tmpTxRing_ptr; // 发送BD环
        XAxiDma_Bd *tmpBDFirst_ptr;    // 首BD指针
        XAxiDma_Bd *tmpBDCur_ptr;      // 现BD指针
        anos_pktd_t *tmp_pktd_ptr;
        uint16_t tmpPbufLen;
        uint32_t ix;

        if (f_sgdma_rat_d_ptr == ANOS_NULL || f_ratTransQ_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: SGDMA_RAT_Tx_BDRing_To_Hw Invalid.\n\r");
            return ANOS_ERROR;
        }

        pktNeedToTransNum = anos_queue_get_used(f_ratTransQ_ptr);
        // uint32_t pktNeedToTransNum_tmp = pktNeedToTransNum;
        // if (pktNeedToTransNum_tmp == 4)
        // {
        // 	LOCAL_PRINTF("DBG: pktNeedToTransNum_tmp\n\r");
        // }
        if (pktNeedToTransNum == 0)
        {
            // 无待发送包则直接返回
            return ANOS_EOK;
        }

        tmpTxRing_ptr = XAxiDma_GetTxRing(f_sgdma_rat_d_ptr->m_dmaInst_ptr);
        freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpTxRing_ptr);

        // if (freeBDNum != ANOS_RAT_TX_DMA_BD_MAXNUM)
        // {
        // 	// 存在BD未被释放,DMA传输可能未完成
        // 	LOCAL_PRINTF("CWR: RAT Tx DMA Busy\n\r");
        // }

        // 限制单次发送最大包数,以防 BD 被缓存的包干爆
        if (freeBDNum == 0)
        {
            LOCAL_PRINTF("CWR: RAT TransQ No Enough Free BDs.\n\r");
            return ANOS_EOK;
        }
        else
        {
            if (freeBDNum > pktNeedToTransNum)
            {
                if (pktNeedToTransNum > XBSP_SGDMA_RAT_TX_BD_MAXNUM_PER_TRANS)
                {
                    pktNeedToTransNum = XBSP_SGDMA_RAT_TX_BD_MAXNUM_PER_TRANS;
                }
                // pktNeedToTransNum = pktNeedToTransNum;
            }
            else
            {
                if (freeBDNum > XBSP_SGDMA_RAT_TX_BD_MAXNUM_PER_TRANS)
                {
                    pktNeedToTransNum = XBSP_SGDMA_RAT_TX_BD_MAXNUM_PER_TRANS;
                }
                else
                {
                    pktNeedToTransNum = freeBDNum;
                }
            }
        }

        // 读取一级缓冲FIFO余量 注意,乘8是因为 fifo 是64 bit的,并且留了四个时钟余量
        uint32_t ratFifoLeftTmp = ANOS_RAT_Get_DMA_FIFO_Left();
        uint32_t ratFIFOLeft = ratFifoLeftTmp > 200 ? (ratFifoLeftTmp - 200) : 0;
        ratFIFOLeft *= 8;

        // 计数要发包字节数
        uint32_t byteNeedTrans = 0;
        if (pktNeedToTransNum > g_anosTxWaitTransQ_rat_ptr->m_cap)
        {
            LOCAL_PRINTF("ERR: RAT TransQ Not Enough\r\n");
            return ANOS_ERROR;
        }

        anos_pktd_t *peakPktd_ptr = ANOS_NULL;
        uint32_t qIxCur = (g_anosTxWaitTransQ_rat_ptr->m_front_ix + 1) % (g_anosTxWaitTransQ_rat_ptr->m_cap); // 加1是因为队列m_front_ix后一个才是有效数据
        for (ix = 0; ix < pktNeedToTransNum; ix++)
        {
            peakPktd_ptr = (anos_pktd_t *)(g_anosTxWaitTransQ_rat_ptr->m_elemArr_ptr[qIxCur]);
            byteNeedTrans += anos_pktd_get_pbuf_len(peakPktd_ptr) + 8; // +8字节 为包括配置头
            qIxCur = anos_queue_get_next_ix(g_anosTxWaitTransQ_rat_ptr, g_anosTxWaitTransQ_rat_ptr->m_front_ix);
            if (byteNeedTrans > ratFIFOLeft)
            {
                pktNeedToTransNum = ix;
                break;
            }
        }

        //* DBG Printf
        fg_ratTotalTxNum += pktNeedToTransNum;
        if (fg_ratTotalTxNum > 50000)
        {
            // LOCAL_PRINTF("DBG: RAT PKT Len(DMA) Sum = %d\n\r", byteNeedTrans);
            // LOCAL_PRINTF("DBG: RAT FIFO Left = %d (Bytes)\n\r", ratFIFOLeft);
            LOCAL_PRINTF("DBG: RAT PKT pktNeedToTransNum = %d\n\r", pktNeedToTransNum);
            // LOCAL_PRINTF("DBG: RAT PKT Total Tx = %d\n\r", fg_ratTotalTxNum);
            // LOCAL_PRINTF("DBG: RAT PKT Test Timer = %d (ms)\n\r", (uint32_t)anos_get_gtime_ms());
            fg_ratTotalTxNum = 0;
        }

        if (pktNeedToTransNum == 0)
        {
            // 判断后无法发送任何包则直接返回
            return ANOS_EOK;
        }

        // 准备发送
        r = XAxiDma_BdRingAlloc(tmpTxRing_ptr, pktNeedToTransNum, &tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: RAT TransQ Failed BD Alloc\r\n");
            return ANOS_ERROR;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;

        for (ix = 0; ix < pktNeedToTransNum; ix++)
        {
            bdCtrBits = 0;
            tmp_pktd_ptr = ANOS_Pktd_RAT_Tx_Wait_TransQ_Deq();
            if (__anos_unlikely(tmp_pktd_ptr == ANOS_NULL))
            {
                LOCAL_PRINTF("ERR: RAT TransQ Deq from RAT_Tx_Wait_TransQ Error.\n\r");
                goto TAG_BDRingUnalloc;
            }

            tmpPbufLen = anos_pktd_get_pbuf_len(tmp_pktd_ptr) + 8; // +8字节 为包括配置头
            // tmpPbufLen = anos_pktd_get_pbuf_len(tmp_pktd_ptr); // 回环测试不需要配置头
            if (__anos_unlikely(tmpPbufLen > tmpTxRing_ptr->MaxTransferLen || tmpPbufLen > ANOS_PBUF_BUFFER_PER_SIZE))
            {
                LOCAL_PRINTF("ERR: RAT TransQ Set Excessive BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            // 刷包缓存
            ANOS_DCacheFlushRange(tmp_pktd_ptr->m_pbuf_start_offset_ptr - 8, tmpPbufLen);

            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr - 8); // 重新移动到 配置头
            // r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr); // 回环测试不需要重新移动到 配置头
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: RAT TransQ Set BD Addr Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, tmpPbufLen, tmpTxRing_ptr->MaxTransferLen);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: RAT TransQ Set BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            bdCtrBits |= XAXIDMA_BD_CTRL_TXSOF_MASK;
            bdCtrBits |= XAXIDMA_BD_CTRL_TXEOF_MASK;

            XAxiDma_BdSetCtrl(tmpBDCur_ptr, bdCtrBits);
            
            // 将 pktd 指针存入 BD ID，方便调试或后续追踪（虽然目前主要靠 DoneQ FIFO）
            XAxiDma_BdSetId(tmpBDCur_ptr, tmp_pktd_ptr);

            //* 将此 PKTD 入等待发送完成队列并选取下一个BD
            r = ANOS_Pktd_RAT_Tx_Wait_DoneQ_Enq(tmp_pktd_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Enq RAT_Tx_Wait_DoneQ failed!\n\r");
                goto TAG_BDRingUnalloc;
            }

            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpTxRing_ptr, tmpBDCur_ptr);
        }

        //* 设置中断合并
        // 中断超时机制使DMA引擎在延迟时间段结束后生成中断
        // 1 Timeout Interval = 125´ (clock period of SG clock)
        // 我们让每个包都在底层允许中断,但设置中断合并,这样可以大大降低多包总长度
        // 累积过长的超过 MaxTransferLen 的问题,代价就是性能有所下降,若果真的
        // 需要追求极限性能,那么在出队时要记录长度,分批设置BD起始位和停止位 bdCtrBits
        // 然后再合并中断,这是一个改进思路留给后人优化(白送给你的进度,看了注释你就能对付一次组会)
        // 注意中断合并最大为 255,因此BD数目超过255在每一包都中断的调度下就没有意义了
        r = XAxiDma_BdRingSetCoalesce(tmpTxRing_ptr, pktNeedToTransNum, 0);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: RAT TransQ DMA Set Coalesce Error\n\r");
            goto TAG_BDRingUnalloc;
        }

        //* 将BD传递给硬件
        r = XAxiDma_BdRingToHw(tmpTxRing_ptr, pktNeedToTransNum, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: RAT TransQ BD Ring To Hw Error.\n\r");
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingUnAlloc(tmpTxRing_ptr, pktNeedToTransNum, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief XBSP_SGDMA_CAT_Tx_BDRing_To_Hw
     * @param f_sgdma_cat_d_ptr (xbsp_sgdma_devd_t *const)
     *        有效参数:
     *        - \b &g_sgdma_d_catTx
     * @param f_catTransQ_ptr (anos_queue_cat_transq_t *const)
     *        有效参数:
     *        - \b g_anosTxWaitTransQ_ctrl0_ptr
     *        - \b g_anosTxWaitTransQ_ctrl1_ptr
     *        - \b g_anosTxWaitTransQ_ctrl2_ptr
     *        - \b g_anosTxWaitTransQ_ctrl3_ptr
     *        - \b g_anosTxWaitTransQ_data0_ptr
     *        - \b g_anosTxWaitTransQ_data1_ptr
     *        - \b g_anosTxWaitTransQ_data2_ptr
     *        - \b g_anosTxWaitTransQ_data3_ptr
     * @return anos_err_t
     * @note 读取CAT待发送队列,计数队列长度后根据可用BD数自动申请BD数目,打包
     * 设置起始终止BD,释放 PKTD,设置中断合并(仅触发1次中断),并最终上交 DMA Hw
     */
    anos_err_t XBSP_SGDMA_CAT_Tx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_cat_d_ptr,
                                              anos_queue_cat_transq_t **f_catTransQ_pp) // t_bug:中断屏蔽忘搞了 (Out It) ItMask
    {
        anos_err_t r = 0;
        // anos_queue_cat_transq_t **f_catTransQ_pp;
        uint32_t cat_queue_pkt_num[8] = {0};
        uint32_t queue_ind = 0;

        uint32_t pktNeedToTransNum; // 本次需要发送的包数
        // uint32_t txDataLenPerTrans;	   // 本次传输的多个BD指向内容的总长度
        uint32_t freeBDNum;            // 空闲BD数
        uint32_t bdCtrBits;            // BD控制比特
        XAxiDma_BdRing *tmpTxRing_ptr; // 发送BD环
        XAxiDma_Bd *tmpBDFirst_ptr;    // 首BD指针
        XAxiDma_Bd *tmpBDCur_ptr;      // 现BD指针
        anos_pktd_t *tmp_pktd_ptr;
        uint16_t tmpPbufLen;
        uint32_t ix;

        if (f_sgdma_cat_d_ptr == ANOS_NULL || f_catTransQ_pp == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: SGDMA_CAT_Tx_BDRing_To_Hw Invalid.\n\r");
            return ANOS_ERROR;
        }

        for (ix = 0, pktNeedToTransNum = 0; ix < 8; ix++)
        {
            pktNeedToTransNum += anos_queue_get_used(f_catTransQ_pp[ix]);
            cat_queue_pkt_num[ix] = pktNeedToTransNum;
        }

        // pktNeedToTransNum = anos_queue_get_used(f_catTransQ_ptr);
        if (pktNeedToTransNum == 0)
        {
            // 队列里没有要处理的PKTD就直接返回
            return ANOS_EOK;
        }

        tmpTxRing_ptr = XAxiDma_GetTxRing(f_sgdma_cat_d_ptr->m_dmaInst_ptr);
        freeBDNum = XAxiDma_BdRingGetFreeCnt(tmpTxRing_ptr);

        if (ANOS_CAT_DMA_FIFO_Is_Prog_Full())
        {
            // LOCAL_PRINTF("CWR: the first CAT FIFO is FULL!\n\r");
            return ANOS_EOK;
        }

        // 限制单次发送最大包数,以防 BD 被缓存的包干爆
        if (freeBDNum == 0)
        {
            LOCAL_PRINTF("CWR: CAT TransQ No Enough Free BDs\n\r");
            // 这里不释放,因为有可能在高负载下不发送,等待下一次发送
            return ANOS_EOK;
        }
        else
        {
            if (freeBDNum > pktNeedToTransNum)
            {
                if (pktNeedToTransNum > XBSP_SGDMA_CAT_TX_BD_MAXNUM_PER_TRANS)
                {
                    pktNeedToTransNum = XBSP_SGDMA_CAT_TX_BD_MAXNUM_PER_TRANS;
                }
                // pktNeedToTransNum = pktNeedToTransNum;
            }
            else
            {
                if (freeBDNum > XBSP_SGDMA_CAT_TX_BD_MAXNUM_PER_TRANS)
                {
                    pktNeedToTransNum = XBSP_SGDMA_CAT_TX_BD_MAXNUM_PER_TRANS;
                }
                else
                {
                    pktNeedToTransNum = freeBDNum;
                }
            }
        }

        r = XAxiDma_BdRingAlloc(tmpTxRing_ptr, pktNeedToTransNum, &tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: CAT TransQ Failed BD Alloc\r\n");
            return ANOS_ERROR;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;

        for (ix = 0; ix < pktNeedToTransNum; ix++)
        {
            bdCtrBits = 0;

            queue_ind = xbsp_cat_get_current_queue(ix, cat_queue_pkt_num);
            if (queue_ind >= 8)
            {
                LOCAL_PRINTF("ERR: cat no such priority: %d !\n\r", queue_ind);
                goto TAG_BDRingUnalloc;
            }

            tmp_pktd_ptr = ANOS_Pktd_CAT_Tx_Wait_TransQ_Deq(f_catTransQ_pp[queue_ind]->m_priority);
            if (__anos_unlikely(tmp_pktd_ptr == ANOS_NULL))
            {
                LOCAL_PRINTF("ERR: CAT TransQ Deq from CAT_Tx_Wait_TransQ.P[%d] Error.\n\r",
                             f_catTransQ_pp[queue_ind]->m_priority);
                goto TAG_BDRingUnalloc;
            }

            // tmpPbufLen = anos_pktd_get_pbuf_len(tmp_pktd_ptr);
            tmpPbufLen = tmp_pktd_ptr->m_payload_end_ptr - tmp_pktd_ptr->m_pbuf_start_offset_ptr + 1;
            if (__anos_unlikely(tmpPbufLen > tmpTxRing_ptr->MaxTransferLen || tmpPbufLen > ANOS_PBUF_BUFFER_PER_SIZE))
            {
                LOCAL_PRINTF("ERR: CAT TransQ Set Excessive BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            // ANOS_DCacheFlushRange(tmp_pktd_ptr->m_pbuf_start_offset_ptr, tmpPbufLen);

            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: CAT TransQ Set BD Addr Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, tmpPbufLen, tmpTxRing_ptr->MaxTransferLen);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: CAT TransQ Set BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            bdCtrBits |= XAXIDMA_BD_CTRL_TXSOF_MASK;
            bdCtrBits |= XAXIDMA_BD_CTRL_TXEOF_MASK;

            XAxiDma_BdSetCtrl(tmpBDCur_ptr, bdCtrBits);
            XAxiDma_BdSetId(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr);

            //* 将此 PKTD 入等待发送完成队列并选取下一个BD

            //            if(tmp_pktd_ptr->m_hyPhyCtrl_ptr->m_hyPhyCtrlBytes[0] != 0x8b){
            //                LOCAL_PRINTF("ERR: phy ctrl hdr wrong !\n\r");
            //            }
            ANOS_DCacheFlushRange((uint8_t *)tmp_pktd_ptr->m_pbuf_start_ptr, tmpPbufLen);
            // num_pkt_temp++;

            r = ANOS_Pktd_CAT_Tx_Wait_DoneQ_Enq(tmp_pktd_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Enq CAT_Tx_Wait_DoneQ failed!\n\r");
                // ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                return ANOS_ERROR;
            }

            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(tmpTxRing_ptr, tmpBDCur_ptr);
        }

        //* 设置中断合并
        // 中断超时机制使DMA引擎在延迟时间段结束后生成中断
        // 1 Timeout Interval = 125´ (clock period of SG clock)
        // 我们让每个包都在底层允许中断,但设置中断合并,这样可以大大降低多包总长度
        // 累积过长的超过 MaxTransferLen 的问题,代价就是性能有所下降,若果真的
        // 需要追求极限性能,那么在出队时要记录长度,分批设置BD起始位和停止位 bdCtrBits
        // 然后再合并中断,这是一个改进思路留给后人优化
        r = XAxiDma_BdRingSetCoalesce(tmpTxRing_ptr, pktNeedToTransNum, 0);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: CAT TransQ DMA Set Coalesce Error\n\r");
            goto TAG_BDRingUnalloc;
        }

        //* 将BD传递给硬件
        r = XAxiDma_BdRingToHw(tmpTxRing_ptr, pktNeedToTransNum, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: CAT TransQ BD Ring To Hw Error.\n\r");
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingUnAlloc(tmpTxRing_ptr, pktNeedToTransNum, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief XBSP_SGDMA_Rx_BDRing_To_Hw
     * @param f_sgdma_rx_d_ptr (xbsp_sgdma_devd_t *const)
     *        有效参数:
     *        - \b g_sgdma_d_rx
     * @param f_rcvL_ptr (anos_list_t *const)
     *        有效参数:
     *        - \b g_anosRxWaitRcvList_ptr
     * @param f_rxMaxNum (uint16_t)
     *        有效参数:
     *        - \b 0 不限制
     *        - \b !=0 有限制
     * @return anos_err_t
     * @note
     * 每当轮询到来时,此函数从 等待接收数据链表(g_anosRxWaitRcvList) 中尽可能
     * Pop出 PKTD, 然后为这些 PKTD 申请 RxBD, 之后将这些 PKTD 加入 接收等
     * 待确认处理队列(g_anosRxWaitAckQ), 最后将申请到的 RxBD 交付给 RxDMA Hw
     *
     * [- 注意此函数并不Free BDs, BDs 的释放在接下来的接收中断中进行,每有一次
     * 接收中断就处理对应 BD 和其对应 PKTD , 即:将对应PKTD 加入 接收待处理队
     * 列(g_anosRxWaitProcQ)并释放相应BD -]
     * (2025/6/30 21:12 update) 目前不需要调用该函数
     */
    anos_err_t XBSP_SGDMA_Rx_BDRing_To_Hw(xbsp_sgdma_devd_t *const f_sgdma_rx_d_ptr,
                                          anos_list_t *const f_rcvL_ptr,
                                          uint16_t f_rxMaxNum) // (Out It) ItMask
    {
        anos_err_t r;

        uint32_t pktNeedToACKNum;
        XAxiDma_BdRing *rxBDRing_ptr;
        uint32_t freeBDNum;
        anos_pktd_t *tmp_pktd_ptr;
        uint16_t tmpPbufLen;
        uint32_t ix;

        XAxiDma_Bd *tmpBDFirst_ptr;
        XAxiDma_Bd *tmpBDCur_ptr;

        if (f_sgdma_rx_d_ptr == ANOS_NULL || f_rcvL_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: SGDMA_Rx_BDRing_To_Hw Invalid.\n\r");
            return ANOS_ERROR;
        }

        pktNeedToACKNum = anos_list_count(f_rcvL_ptr);
        if (pktNeedToACKNum == 0)
        {
            // 没有待确认 PKTD, 返回
            if (f_rxMaxNum != 0)
            {
                LOCAL_PRINTF("ERR: the pkt number in g_anosRxWaitRcvList_ptr dismatches with the  f_rxMaxNum in XBSP_SGDMA_Rx_BDRing_To_Hw !\n\r");
                return ANOS_ERROR;
            }
            return ANOS_EOK;
        }

        // 限定最大发送包数目
        if (f_rxMaxNum != 0)
        {
            if (pktNeedToACKNum > f_rxMaxNum)
            {
                pktNeedToACKNum = f_rxMaxNum;
            }
        }

        rxBDRing_ptr = XAxiDma_GetRxRing(f_sgdma_rx_d_ptr->m_dmaInst_ptr);

        freeBDNum = XAxiDma_BdRingGetFreeCnt(rxBDRing_ptr);
        if (__anos_unlikely(freeBDNum < pktNeedToACKNum))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ No Enough Free BDs\n\r");
            return ANOS_ERROR;
        }

        r = XAxiDma_BdRingAlloc(rxBDRing_ptr, pktNeedToACKNum, &tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ Failed BD Alloc\r\n");
            return ANOS_ERROR;
        }

        tmpBDCur_ptr = tmpBDFirst_ptr;
        for (ix = 0; ix < pktNeedToACKNum; ix++)
        {
            tmp_pktd_ptr = ANOS_Pktd_Rx_Wait_RcvL_Pop();
            if (__anos_unlikely(tmp_pktd_ptr == NULL))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Pop from Rx_Wait_RcvL Error.");
                return ANOS_ERROR;
            }

            // tmpPbufLen = anos_pktd_get_pbuf_len(tmp_pktd_ptr);
            tmpPbufLen = tmp_pktd_ptr->m_payload_end_ptr - tmp_pktd_ptr->m_pbuf_start_offset_ptr + 1;
            if (__anos_unlikely(tmpPbufLen > rxBDRing_ptr->MaxTransferLen || tmpPbufLen > ANOS_PBUF_BUFFER_PER_SIZE))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Set Excessive BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetBufAddr(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR:  Rx to AckQ Set BD Addr Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            r = XAxiDma_BdSetLength(tmpBDCur_ptr, tmpPbufLen, rxBDRing_ptr->MaxTransferLen);
            if (__anos_unlikely(r != XST_SUCCESS))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Set BD Length Error.\n\r");
                ANOS_Pktd_Free_ItMask(tmp_pktd_ptr);
                goto TAG_BDRingUnalloc;
            }

            XAxiDma_BdSetCtrl(tmpBDCur_ptr, 0);
            XAxiDma_BdSetId(tmpBDCur_ptr, tmp_pktd_ptr->m_pbuf_start_offset_ptr);

            //* 将 PKTD 放入接受等待确认队列(g_anosRxWaitAckQ)中,并选取下一个BD
            r = ANOS_Pktd_Rx_Wait_AckQ_Enq(tmp_pktd_ptr);
            if (__anos_unlikely(r != ANOS_EOK))
            {
                LOCAL_PRINTF("ERR: Rx to AckQ Rx_Wait_AckQ_Enq Error.\n\r");
                goto TAG_BDRingUnalloc;
            }
            tmpBDCur_ptr = (XAxiDma_Bd *)XAxiDma_BdRingNext(rxBDRing_ptr, tmpBDCur_ptr);
        }

        r = XAxiDma_BdRingToHw(rxBDRing_ptr, pktNeedToACKNum, tmpBDFirst_ptr);
        if (__anos_unlikely(r != XST_SUCCESS))
        {
            LOCAL_PRINTF("ERR: Rx to AckQ BdRingToHw Error\n\r");
            goto TAG_BDRingUnalloc;
        }

        return ANOS_EOK;

    TAG_BDRingUnalloc:
        XAxiDma_BdRingUnAlloc(rxBDRing_ptr, pktNeedToACKNum, tmpBDFirst_ptr);
        return ANOS_ERROR;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
