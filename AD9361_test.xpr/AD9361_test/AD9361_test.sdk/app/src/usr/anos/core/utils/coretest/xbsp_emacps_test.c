
#include "anosdef.h"
#include "anospktd.h"
#include "string.h"
#include "xbsp_emacps_test.h"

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

#ifndef ETH_SEND_DATA_ALL_ZERO
#define ETH_SEND_DATA_ALL_ZERO
#endif

    // #ifndef ETH_SEND_DATA_ALL_ONE
    // #define ETH_SEND_DATA_ALL_ONE
    // #endif

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/
    static const uint8_t PC_MAC_addr[XEMACPS_MAC_ADDR_SIZE] = TEST_PC_MAC_ADDR;
    static const uint8_t BROADCAST_MAC_addr[XEMACPS_MAC_ADDR_SIZE] = TEST_ETH_BROADCAST_ADDR;
    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/
    // static anos_err_t ANOS_Eth_Set_Preamble(uint8_t* f_head_ptr);
    static anos_err_t ANOS_Eth_Set_Hdr_MAC_test(uint8_t *f_head_ptr, uint8_t *dest_addr_ptr, uint8_t *src_addr_ptr);
    static anos_err_t ANOS_Eth_Set_Hdr_Type_test(uint8_t *f_head_ptr, uint16_t f_type);
    static anos_err_t ANOS_Eth_Set_Data_test(uint8_t *f_head_ptr, uint8_t *f_data_ptr, uint32_t f_len);
    static anos_err_t ANOS_Eth_Set_ARP_test(uint8_t *f_head_ptr);
    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/
    // anos_err_t ANOS_Eth_Set_Preamble(uint8_t* f_head_ptr){
    //     uint32_t i;
    //     for(i=0;i<6;i++){
    //         f_head_ptr[i] = 0xAA;
    //     }
    //     f_head_ptr[i] = 0xAB;
    //     i++;
    //     // set SFD
    //     f_head_ptr[i] = 0b10101011;
    // }

    anos_err_t ANOS_Eth_Set_Hdr_MAC_test(uint8_t *f_head_ptr, uint8_t *dest_addr_ptr, uint8_t *src_addr_ptr)
    {
        uint32_t i;
        if (dest_addr_ptr == ANOS_NULL || src_addr_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: MAC addr is empty!\n\r");
            return ANOS_ERROR;
        }
        // set dest mac
        for (i = 0; i < 6; i++)
        {
            f_head_ptr[i + TEST_ETH_DEST_MAC_OFFSET] = dest_addr_ptr[i];
        }
        // set src mac
        for (i = 0; i < 6; i++)
        {
            f_head_ptr[i + TEST_ETH_SRC_MAC_OFFSET] = src_addr_ptr[i];
        }
        return ANOS_EOK;
    }

    anos_err_t ANOS_Eth_Set_Hdr_Type_test(uint8_t *f_head_ptr, uint16_t f_type)
    {

        f_head_ptr[TEST_ETH_MAC_TYPE_OFFSET + 0] = (uint8_t)f_type;
        f_head_ptr[TEST_ETH_MAC_TYPE_OFFSET + 1] = (uint8_t)(f_type >> 8);

        return ANOS_EOK;
    }

    anos_err_t ANOS_Eth_Set_Data_test(uint8_t *f_head_ptr, uint8_t *f_data_ptr, uint32_t f_len)
    {
#ifdef ETH_SEND_DATA_ALL_ZERO
        memset(f_head_ptr + TEST_ETH_MAC_DATA_OFFSET, 0, f_len);
#else
#ifdef ETH_SEND_DATA_ALL_ONE
    memset(f_head_ptr + TEST_ETH_MAC_DATA_OFFSET, 0xff, f_len);
#else
    memcpy(f_head_ptr + TEST_ETH_MAC_DATA_OFFSET, f_data_ptr, f_len);
#endif
#endif

        return ANOS_EOK;
    }

    anos_err_t ANOS_Eth_Set_ARP_test(uint8_t *f_head_ptr)
    {
        uint32_t i;
        f_head_ptr[0 + TEST_ETH_MAC_DATA_OFFSET] = 0x00;
        f_head_ptr[1 + TEST_ETH_MAC_DATA_OFFSET] = 0x01;
        f_head_ptr[2 + TEST_ETH_MAC_DATA_OFFSET] = 0x08;
        f_head_ptr[3 + TEST_ETH_MAC_DATA_OFFSET] = 0x00;
        f_head_ptr[4 + TEST_ETH_MAC_DATA_OFFSET] = 0x06;
        f_head_ptr[5 + TEST_ETH_MAC_DATA_OFFSET] = 0x04;
        f_head_ptr[6 + TEST_ETH_MAC_DATA_OFFSET] = 0x00;
        f_head_ptr[7 + TEST_ETH_MAC_DATA_OFFSET] = 0x01;
        for (i = 0; i < 6; i++)
        {
            f_head_ptr[i + 8 + TEST_ETH_MAC_DATA_OFFSET] = g_eth0_macAddr[i];
        }
        f_head_ptr[14 + TEST_ETH_MAC_DATA_OFFSET] = 192;
        f_head_ptr[15 + TEST_ETH_MAC_DATA_OFFSET] = 168;
        f_head_ptr[16 + TEST_ETH_MAC_DATA_OFFSET] = 1;
        f_head_ptr[17 + TEST_ETH_MAC_DATA_OFFSET] = 100;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    anos_err_t ANOS_EMAC_test()
    {

        anos_err_t r;
        anos_pktd_t *eth_pkt_test;
        anos_pktd_t *eth_pkt_rx;
        uint8_t Data_send[ANOS_ETH_PKT_LENGTH] = {0};
        uint32_t i;
        uint32_t rx_wait_proc_num;

        rx_wait_proc_num = anos_queue_get_used(g_eth0_rxWaitProcQ_ptr);
        for (; rx_wait_proc_num > 0; rx_wait_proc_num--)
        {
            eth_pkt_rx = ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq(g_eth0_rxWaitProcQ_ptr);
            if (eth_pkt_rx == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR: Eth_Rx_Wait_ProcQ is empty!\n\r");
                return ANOS_ERROR;
            }

            r = ANOS_Pktd_Free_ItMask(eth_pkt_rx);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Free Eth pkt failed in EMAC test!\n\r");
                return ANOS_ERROR;
            }
        }
#ifndef ETH_SEND_DATA_ALL_ZERO
#ifndef ETH_SEND_DATA_ALL_ONE
        for (i = 0; i < ANOS_ETH_PKT_LENGTH; i++)
        {
            Data_send[i] = i;
        }
#endif
#endif
        for (i = 0; i < TEST_ANOS_ETH_PKT_SEND_NUM; i++)
        {
            eth_pkt_test = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, ANOS_ETH_PKT_LENGTH);

            // r = ANOS_Eth_Set_Hdr_MAC_test(eth_pkt_test->m_pbuf_start_offset_ptr, BROADCAST_MAC_addr, g_eth0_macAddr);
            // if (r != ANOS_EOK)
            // {
            // 	LOCAL_PRINTF("ERR: Set Eth MAC addr failed!\n\r");
            // 	return ANOS_ERROR;
            // }
            // r = ANOS_Eth_Set_Hdr_Type_test(eth_pkt_test->m_pbuf_start_offset_ptr, TEST_ETH_MAC_TYPE);
            // if (r != ANOS_EOK)
            // {
            // 	LOCAL_PRINTF("ERR: Set Eth MAC type failed!\n\r");
            // 	return ANOS_ERROR;
            // }
            // r = ANOS_Eth_Set_Data_test(eth_pkt_test->m_pbuf_start_offset_ptr, Data_send, ANOS_ETH_PKT_LENGTH);
            // if (r != ANOS_EOK)
            // {
            // 	LOCAL_PRINTF("ERR: Set Eth MAC data failed!\n\r");
            // 	return ANOS_ERROR;
            // }
            // r = ANOS_Eth_Set_ARP_test(eth_pkt_test->m_pbuf_start_offset_ptr);
            anos_pktd_process_trace(eth_pkt_test, ANOS_PKTD_LOCATION_IS_EMAC_TO_TRANS_MASK);

            // r = ANOS_Pktd_Eth_Tx_Wait_TransQ_Enq(eth_pkt_test, g_eth0_txWaitTransQ_ptr);
            // if (r != ANOS_EOK)
            // {
            // 	LOCAL_PRINTF("ERR: Eth pkt enqueue Eth_Tx_Wait_TransQ failed!\n\r");
            // 	ANOS_Pktd_Free_ItMask(eth_pkt_test);
            // 	return ANOS_ERROR;
            // }

            r = XBSP_EMACPS_0_Send(eth_pkt_test, BROADCAST_MAC_addr, TEST_ETH_MAC_TYPE);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: Eth pkt send test failed!\n\r");
                ANOS_Pktd_Free_ItMask(eth_pkt_test);
                return ANOS_ERROR;
            }
        }

        //		r = XBSP_EMACPS_Tx_BDRing_To_Hw(&g_eth0_emac_devd, g_eth0_txWaitTransQ_ptr, g_eth0_txWaitDoneQ_ptr);
        //		if (r != ANOS_EOK)
        //		{
        //			LOCAL_PRINTF("ERR: Eth Tx to HW failed!\n\r");
        //			ANOS_Pktd_Free_ItMask(eth_pkt_test);
        //			return ANOS_ERROR;
        //		}
        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
