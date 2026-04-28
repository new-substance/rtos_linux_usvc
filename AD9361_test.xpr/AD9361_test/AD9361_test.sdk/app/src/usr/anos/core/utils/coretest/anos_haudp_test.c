/*---------------------------*\
            Include
\*---------------------------*/
#include "anoslist.h"
#include "anostask.h"
#include "anostwtim.h"
#include "anos_haudp_test.h"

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

    uint64_t fg_udp_cnt = 0;
    uint64_t fg_first_time = 0;
    uint64_t fg_last_time = 0;

    anos_twtim_t *fg_ha_udp_test_ptr = ANOS_NULL;
    // IPV6
    uint8_t gl_pbuf_v6_data_arr[ANOSNET_TRANSCEIVER_DATA_LEN + 1] = "12345678";
    udp_pcb_t *pcb_v6_ptr;

    anos_taskmd_t *testTaskPbuf_v6_Send_ptr;
    anos_taskmd_t *testTaskPbuf_v6_Recv_ptr;

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/
    // IPV6
    //  测试发送队列
    static anos_list_t fg_anos_test_Send_v6_List;
    static anos_list_t *fg_anos_test_Send_v6_List_ptr = &fg_anos_test_Send_v6_List;

    // 测试接收队列
    static anos_list_t fg_anos_test_Recv_v6_List;
    static anos_list_t *fg_anos_test_Recv_v6_List_ptr = &fg_anos_test_Recv_v6_List;

    // IPV4
    //  测试发送队列
    static anos_list_t fg_anos_test_Send_v4_List;
    static anos_list_t *fg_anos_test_Send_v4_List_ptr = &fg_anos_test_Send_v4_List;

    // 测试接收队列
    static anos_list_t fg_anos_test_Recv_v4_List;
    static anos_list_t *fg_anos_test_Recv_v4_List_ptr = &fg_anos_test_Recv_v4_List;
    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/
    // IPV6
    static void anos_transceiver_v6_init(void);
    static anos_task_assert_t anos_Send_v6_test_assert(void *f_ptr);
    static anos_task_assert_t anos_Recv_v6_test_assert(void *f_ptr);

    // IPV4
    static void anos_transceiver_v4_init(void);
    static anos_task_assert_t anos_Send_v4_test_assert(void *f_ptr);
    static anos_task_assert_t anos_Recv_v4_test_assert(void *f_ptr);
    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/
    /*-------------------------------------------------------*\
                     Static fun declaration
    \*-------------------------------------------------------*/

    static void ha_udp_test_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);

    static void anos_transceiver_v6_init(void)
    {
        anos_pktd_t *tmp_pbuf_ptr;

        for (uint64_t i = 0; i < ANOSNET_TRANSCEIVER_NUM; i++)
        {
            tmp_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, 1300);
            if (tmp_pbuf_ptr == ANOS_NULL)
            {
                LOCAL_PRINTF("ERR:anos_transceiver_v6_init:alloc pbuf fail [%d].\n\r", i);
                continue;
            }

            memcpy(tmp_pbuf_ptr->m_appload_start_ptr, gl_pbuf_v6_data_arr, sizeof(gl_pbuf_v6_data_arr));
            tmp_pbuf_ptr->m_apploadLen = sizeof(gl_pbuf_v6_data_arr);
            // tmp_pbuf_ptr->m_appload_end_ptr = ((tmp_pbuf_ptr->m_appload_start_ptr) + sizeof(gl_pbuf_v6_data_arr));
            anosnet_transceiver_list_add_tail(fg_anos_test_Send_v6_List_ptr, &(tmp_pbuf_ptr->m_pktdNode));
        }
    }

    void Udp_Recv_v6_Func_List_Print(anos_pktd_t *f_pbuf_ptr, void *args)
    {
        //        _critical_sec_start();

        fg_udp_cnt++;
        if (fg_udp_cnt == 1)
        {
            fg_first_time = anos_get_gtime_us();
        }
        if (fg_udp_cnt == 10000)
        {
            fg_last_time = anos_get_gtime_us();
            fg_udp_cnt = 0;
            LOCAL_PRINTF("trans time:%u \n\r", fg_last_time - fg_first_time);
        }

        // LOCAL_PRINTF("Recv a Pbuf============================!\n\r");
        // LOCAL_PRINTF("Pbuf data is:%s\n\r", f_pbuf_ptr->m_appload_start_ptr);
        // LOCAL_PRINTF("Pbuf uid[%d]\n\r", f_pbuf_ptr->m_uid);

        // anosnet_transceiver_list_add_tail(fg_anos_test_Send_v6_List_ptr, &(f_pbuf_ptr->m_pktdNode));
        //        _critical_sec_end();
    }

    void ANOS_UDP_v6_BINDED_TEST()
    {
        ipv6_addr_t src_addr;
        ipv6_addr_t dest_addr;
        anos_pktd_t *tmpCPktd_ptr;
        anos_pktd_t *itPktd_ptr;

        Ipv6_Addr_Aton(HA_NETDEV_LOCAL_IPV6_1, &src_addr);
        Ipv6_Addr_Aton(HA_NETDEV_DEST_IPV6_2, &dest_addr);

        pcb_v6_ptr = Udp_Bind_Ipv6(&src_addr, 5000, Udp_Recv_v6_Func_List_Print, ANOS_NULL);
        Udp_Connect_Ipv6(pcb_v6_ptr, &dest_addr, 5000);
    }

    void ANOS_SEND_v6_TEST()
    {
        anos_pktd_t *tmpCPktd_ptr;
        anos_pktd_t *itPktd_ptr;

        // 发送链表不为空
        if (anosnet_transceiver_list_is_empty(fg_anos_test_Send_v6_List_ptr))
        {
            LOCAL_PRINTF("WAR:ANOS_SEND_v6_TEST:Send List is empty.\n\r");
            return;
        }

        // LOCAL_PRINTF("DBG:ANOS_SEND_v6_TEST:Send %d packets.\n\r", ANOSNET_TRANSCEIVER_NUM);

        anos_transceiver_list_foreach_entry_safe(fg_anos_test_Send_v6_List_ptr, itPktd_ptr, tmpCPktd_ptr)
        {
            // 先从发送链表中删除,然后发送
            anosnet_transceiver_list_del(fg_anos_test_Send_v6_List_ptr, &(itPktd_ptr->m_pktdNode));
            Udp_Send(pcb_v6_ptr, itPktd_ptr, 6);
        }
    }

    // // 放到网络层出口
    // void ANOS_Transceiver_v6_Output(anos_pktd_t *f_pbuf_ptr)
    // {
    //     anosnet_transceiver_list_add_tail(fg_anos_test_Recv_v6_List_ptr, &(f_pbuf_ptr->m_pktdNode));
    //     ANOS_RECV_v6_TEST();
    // }

    static void ha_udp_test_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
    {
        // LOCAL_PRINTF("DBG: ha_udp_test_callback!\n\r");
        anos_transceiver_v6_init();
        ANOS_SEND_v6_TEST();
        return;
    }

    anos_err_t HA_UDP_Timer_Init()
    {
        anos_err_t r = ANOS_EOK;

        anos_list_init(fg_anos_test_Send_v6_List_ptr);
        anos_list_init(fg_anos_test_Recv_v6_List_ptr);

        ANOS_UDP_v6_BINDED_TEST();

        fg_ha_udp_test_ptr = anos_twtim_alloc();
        if (fg_ha_udp_test_ptr == ANOS_NULL)
        {
            return ANOS_ERROR;
        }
        r |= anos_twtim_reg(fg_ha_udp_test_ptr,
                            anos_time_twtim_set_abs_ms(100),
                            e_twtimCountMode_up,
                            e_twtim_ctype_float,
                            ANOS_NULL,
                            ha_udp_test_callback,
                            ANOS_NULL);
        r |= anos_twtim_add(fg_ha_udp_test_ptr);
        r |= anos_twtim_it_enable(fg_ha_udp_test_ptr);
        r |= anos_twtim_autoreload_enable(fg_ha_udp_test_ptr);
        r |= anos_twtim_start(fg_ha_udp_test_ptr);
        if (r != ANOS_EOK)
        {
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
