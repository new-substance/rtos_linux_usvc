// /*---------------------------*\
//             Include
// \*---------------------------*/
// #include "anoslist.h"
// #include "anosnet_transceiver_test.h"
// #include "anostask.h"

// #ifdef __cplusplus
// extern "C"
// {
// #endif // Compatible C++
// #ifdef DEBUG_LOCAL_LOG_OUTPUT
// #undef DEBUG_LOCAL_LOG_OUTPUT
// #endif
// #ifdef LOCAL_PRINTF
// #undef LOCAL_PRINTF
// #endif
// #define DEBUG_LOCAL_LOG_OUTPUT 1
// #if (DEBUG_LOCAL_LOG_OUTPUT == 1)
// #define LOCAL_PRINTF LOG_PRINTF
// #else
// #define LOCAL_PRINTF
// #endif

//     // IPV6
//     uint8_t gl_pbuf_v6_data_arr[ANOSNET_TRANSCEIVER_DATA_LEN + 1] = "12345678";
//     udp_pcb_t *pcb_v6_ptr;

//     anos_taskmd_t *testTaskPbuf_v6_Send_ptr;
//     anos_taskmd_t *testTaskPbuf_v6_Recv_ptr;

//     // IPV4
//     uint8_t gl_pbuf_v4_data_arr[ANOSNET_TRANSCEIVER_DATA_LEN + 1] = "12345678";
//     udp_pcb_t *pcb_v4_ptr;

//     anos_taskmd_t *testTaskPbuf_v4_Send_ptr;
//     anos_taskmd_t *testTaskPbuf_v4_Recv_ptr;
//     /*-------------------------------------------------------*\
//                           Static PV
//     \*-------------------------------------------------------*/
//     // IPV6
//     //  测试发送队列
//     static anos_list_t fg_anos_test_Send_v6_List;
//     static anos_list_t *fg_anos_test_Send_v6_List_ptr = &fg_anos_test_Send_v6_List;

//     // 测试接收队列
//     static anos_list_t fg_anos_test_Recv_v6_List;
//     static anos_list_t *fg_anos_test_Recv_v6_List_ptr = &fg_anos_test_Recv_v6_List;

//     // IPV4
//     //  测试发送队列
//     static anos_list_t fg_anos_test_Send_v4_List;
//     static anos_list_t *fg_anos_test_Send_v4_List_ptr = &fg_anos_test_Send_v4_List;

//     // 测试接收队列
//     static anos_list_t fg_anos_test_Recv_v4_List;
//     static anos_list_t *fg_anos_test_Recv_v4_List_ptr = &fg_anos_test_Recv_v4_List;
//     /*-------------------------------------------------------*\
//                     Static fun declaration
//     \*-------------------------------------------------------*/
//     // IPV6
//     static void anos_transceiver_v6_init(void);
//     static anos_task_assert_t anos_Send_v6_test_assert(void *f_ptr);
//     static anos_task_assert_t anos_Recv_v6_test_assert(void *f_ptr);

//     // IPV4
//     static void anos_transceiver_v4_init(void);
//     static anos_task_assert_t anos_Send_v4_test_assert(void *f_ptr);
//     static anos_task_assert_t anos_Recv_v4_test_assert(void *f_ptr);
//     /*-------------------------------------------------------*\
//                     Static function body
//     \*-------------------------------------------------------*/
//     // IPV6
//     static anos_task_assert_t anos_Send_v6_test_assert(void *f_ptr)
//     {
//         return e_tAssert_run;
//     }

//     static anos_task_assert_t anos_Recv_v6_test_assert(void *f_ptr)
//     {
//         return e_tAssert_run;
//     }

//     static void anos_transceiver_v6_init(void)
//     {
//         anos_pktd_t *tmp_pbuf_ptr;

//         anos_list_init(fg_anos_test_Send_v6_List_ptr);
//         anos_list_init(fg_anos_test_Recv_v6_List_ptr);

//         for (uint32_t i = 0; i < ANOSNET_TRANSCEIVER_NUM; i++)
//         {
//             tmp_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v6, 200);
//             if (tmp_pbuf_ptr == ANOS_NULL)
//             {
//                 LOCAL_PRINTF("ERR:anos_transceiver_v6_init:alloc pbuf fail [%d].\n\r", i);
//                 continue;
//             }

//             memcpy(tmp_pbuf_ptr->m_appload_start_ptr, gl_pbuf_v6_data_arr, sizeof(gl_pbuf_v6_data_arr));
//             tmp_pbuf_ptr->m_apploadLen = sizeof(gl_pbuf_v6_data_arr);
//             // tmp_pbuf_ptr->m_appload_end_ptr = ((tmp_pbuf_ptr->m_appload_start_ptr) + sizeof(gl_pbuf_v6_data_arr));
//             anosnet_transceiver_list_add_tail(fg_anos_test_Send_v6_List_ptr, &(tmp_pbuf_ptr->m_pktdNode));
//         }
//     }

//     // IPV4
//     static anos_task_assert_t anos_Send_v4_test_assert(void *f_ptr)
//     {
//         return e_tAssert_run;
//     }

//     static anos_task_assert_t anos_Recv_v4_test_assert(void *f_ptr)
//     {
//         return e_tAssert_run;
//     }

//     static void anos_transceiver_v4_init(void)
//     {
//         anos_pktd_t *tmp_pbuf_ptr;

//         anos_list_init(fg_anos_test_Send_v4_List_ptr);
//         anos_list_init(fg_anos_test_Recv_v4_List_ptr);

//         for (uint32_t i = 0; i < ANOSNET_TRANSCEIVER_NUM; i++)
//         {
//             tmp_pbuf_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_transport_v4, 200);
//             if (tmp_pbuf_ptr == ANOS_NULL)
//             {
//                 LOCAL_PRINTF("ERR:anos_transceiver_v4_init:alloc pbuf fail [%d].\n\r", i);
//                 continue;
//             }

//             memcpy(tmp_pbuf_ptr->m_appload_start_ptr, gl_pbuf_v4_data_arr, sizeof(gl_pbuf_v4_data_arr));
//             tmp_pbuf_ptr->m_apploadLen = sizeof(gl_pbuf_v4_data_arr);
//             // tmp_pbuf_ptr->m_appload_end_ptr = ((tmp_pbuf_ptr->m_appload_start_ptr) + sizeof(gl_pbuf_v4_data_arr));
//             anosnet_transceiver_list_add_tail(fg_anos_test_Send_v4_List_ptr, &(tmp_pbuf_ptr->m_pktdNode));
//         }
//     }
//     /*-------------------------------------------------------*\
//                     Extern function body
//     \*-------------------------------------------------------*/
//     // IPV6
//     void Udp_Recv_v6_Func_List_Print(anos_pktd_t *f_pbuf_ptr, void *args)
//     {
//         _creat_irqstatus();
//         _save_irqstatus();
//         LOCAL_PRINTF("Recv a Pbuf============================!\n\r");
//         LOCAL_PRINTF("Pbuf data is:%s\n\r", f_pbuf_ptr->m_appload_start_ptr);
//         LOCAL_PRINTF("Pbuf uid[%d]\n\r", f_pbuf_ptr->m_uid);

//         anosnet_transceiver_list_add_tail(fg_anos_test_Send_v6_List_ptr, &(f_pbuf_ptr->m_pktdNode));
//         _restore_irqstatus();
//     }

//     void ANOS_UDP_v6_BINDED_TEST()
//     {
//         ipv6_addr_t src_addr;
//         ipv6_addr_t dest_addr;
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         Ipv6_Addr_Aton(ETH_NETDEV_LOCAL_IPV6, &src_addr);
//         Ipv6_Addr_Aton(ETH_NETDEV_REMOTE_IPV6, &dest_addr);

//         pcb_v6_ptr = Udp_Bind_Ipv6(&src_addr, 6666, Udp_Recv_v6_Func_List_Print, ANOS_NULL);
//         Udp_Connect_Ipv6(pcb_v6_ptr, &dest_addr, 6666);
//     }

//     // 放入主线程调度中去执行
//     void ANOS_SEND_v6_TEST()
//     {
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         // 发送链表不为空
//         if (anosnet_transceiver_list_is_empty(fg_anos_test_Send_v6_List_ptr))
//         {
//             LOCAL_PRINTF("WAR:ANOS_SEND_v6_TEST:Send List is empty.\n\r");
//             return;
//         }

//         anos_transceiver_list_foreach_entry_safe(fg_anos_test_Send_v6_List_ptr, itPktd_ptr, tmpCPktd_ptr)
//         {
//             // 先从发送链表中删除,然后发送
//             anosnet_transceiver_list_del(fg_anos_test_Send_v6_List_ptr, &(itPktd_ptr->m_pktdNode));
//             Udp_Send(pcb_v6_ptr, itPktd_ptr, 6);
//         }
//     }

//     // 放到网络层出口
//     void ANOS_Transceiver_v6_Output(anos_pktd_t *f_pbuf_ptr)
//     {
//         anosnet_transceiver_list_add_tail(fg_anos_test_Recv_v6_List_ptr, &(f_pbuf_ptr->m_pktdNode));
//         ANOS_RECV_v6_TEST();
//     }

//     // 放到主线程调度中去执行
//     void ANOS_RECV_v6_TEST()
//     {
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         // 发送链表不为空
//         if (anosnet_transceiver_list_is_empty(fg_anos_test_Recv_v6_List_ptr))
//         {
//             LOCAL_PRINTF("WAR:ANOS_RECV_v6_TEST: Recv List is empty.\n\r");
//             return;
//         }
//         // 接收链表不为空
//         anos_transceiver_list_foreach_entry_safe(fg_anos_test_Recv_v6_List_ptr, itPktd_ptr, tmpCPktd_ptr)
//         {
//             anosnet_transceiver_list_del(fg_anos_test_Recv_v6_List_ptr, &(itPktd_ptr->m_pktdNode));
//             // NetWork_Receive(itPktd_ptr, e_type_ipv6);
//         }
//         // 则先从接受队列出队,然后给NetWork_Receive();
//     }

//     // void ANOS_Transceiver_Input()
//     // {
//     //     anos_pktd_t *tmpCPktd_ptr;
//     //     anos_pktd_t *itPktd_ptr;
//     //     // 接收链表不为空
//     //     anos_transceiver_list_foreach_entry_safe(fg_anos_test_Recv_v6_List_ptr, itPktd_ptr, tmpCPktd_ptr)
//     //     {
//     //         anosnet_transceiver_list_del(fg_anos_test_Send_v6_List_ptr, &(itPktd_ptr->m_pktdNode));
//     //         NetWork_Receive(itPktd_ptr, e_type_ipv6);
//     //     }
//     // }

//     void ANOS_TRANSCEIVER_v6_Init_TEST(void)
//     {
//         anos_transceiver_v6_init();
//         ANOS_UDP_v6_BINDED_TEST();

//         testTaskPbuf_v6_Send_ptr = ANOS_Task_Reg_ItMask("TestSend",
//                                                         e_tType_resident,
//                                                         e_tPriority_0,
//                                                         ANOS_SEND_v6_TEST,
//                                                         ANOS_NULL,
//                                                         anos_Send_v6_test_assert,
//                                                         ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL);
//         // testTaskPbuf_v6_Recv_ptr = ANOS_Task_Reg_ItMask("TestRecv",
//         //                                              e_tType_resident,
//         //                                              e_tPriority_0,
//         //                                              ANOS_RECV_v6_TEST,
//         //                                              ANOS_NULL,
//         //                                              anos_Recv_v6_test_assert,
//         //                                              ANOS_NULL);

//         ANOS_Task_Add_ItMask(testTaskPbuf_v6_Send_ptr);
//         // ANOS_Task_Add_ItMask(testTaskPbuf_v6_Recv_ptr);
//     }

//     // IPV4
//     void Udp_Recv_v4_Func_List_Print(anos_pktd_t *f_pbuf_ptr, void *args)
//     {
//         _creat_irqstatus();
//         _save_irqstatus();
//         LOCAL_PRINTF("Recv a Pbuf============================!\n\r");
//         LOCAL_PRINTF("Pbuf data is:%s\n\r", f_pbuf_ptr->m_appload_start_ptr);
//         LOCAL_PRINTF("Pbuf uid[%d]\n\r", f_pbuf_ptr->m_uid);

//         anosnet_transceiver_list_add_tail(fg_anos_test_Send_v4_List_ptr, &(f_pbuf_ptr->m_pktdNode));
//         _restore_irqstatus();
//     }

//     void ANOS_UDP_v4_BINDED_TEST()
//     {
//         ip_addr_t src_addr;
//         ip_addr_t dest_addr;
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         Ipv4_Aton(ETH_NETDEV_LOCAL_IPV4, &src_addr);
//         Ipv4_Aton(ETH_NETDEV_REMOTE_IPV4, &dest_addr);

//         pcb_v4_ptr = Udp_Bind_Ipv4(src_addr, 8888, Udp_Recv_v4_Func_List_Print, ANOS_NULL);
//         Udp_Connect_Ipv4(pcb_v4_ptr, dest_addr, 8888);
//     }

//     // 放入主线程调度中去执行
//     void ANOS_SEND_v4_TEST()
//     {
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         // 发送链表不为空
//         if (anosnet_transceiver_list_is_empty(fg_anos_test_Send_v4_List_ptr))
//         {
//             LOCAL_PRINTF("WAR:ANOS_SEND_v4_TEST:Send List is empty.\n\r");
//             return;
//         }

//         anos_transceiver_list_foreach_entry_safe(fg_anos_test_Send_v4_List_ptr, itPktd_ptr, tmpCPktd_ptr)
//         {
//             // 先从发送链表中删除,然后发送
//             anosnet_transceiver_list_del(fg_anos_test_Send_v4_List_ptr, &(itPktd_ptr->m_pktdNode));
//             Udp_Send(pcb_v4_ptr, itPktd_ptr, 4);
//         }
//     }

//     // 放到网络层出口
//     void ANOS_Transceiver_v4_Output(anos_pktd_t *f_pbuf_ptr)
//     {
//         anosnet_transceiver_list_add_tail(fg_anos_test_Recv_v4_List_ptr, &(f_pbuf_ptr->m_pktdNode));
//         ANOS_RECV_v4_TEST();
//     }

//     // 放到主线程调度中去执行
//     void ANOS_RECV_v4_TEST()
//     {
//         anos_pktd_t *tmpCPktd_ptr;
//         anos_pktd_t *itPktd_ptr;

//         // 发送链表不为空
//         if (anosnet_transceiver_list_is_empty(fg_anos_test_Recv_v4_List_ptr))
//         {
//             LOCAL_PRINTF("WAR:ANOS_RECV_v4_TEST: Recv List is empty.\n\r");
//             return;
//         }
//         // 接收链表不为空
//         anos_transceiver_list_foreach_entry_safe(fg_anos_test_Recv_v4_List_ptr, itPktd_ptr, tmpCPktd_ptr)
//         {
//             anosnet_transceiver_list_del(fg_anos_test_Recv_v4_List_ptr, &(itPktd_ptr->m_pktdNode));
//             // NetWork_Receive(itPktd_ptr, e_type_ipv4);
//         }
//         // 则先从接受队列出队,然后给NetWork_Receive();
//     }

//     void ANOS_TRANSCEIVER_v4_Init_TEST(void)
//     {
//         anos_transceiver_v4_init();
//         ANOS_UDP_v4_BINDED_TEST();

//         testTaskPbuf_v4_Send_ptr = ANOS_Task_Reg_ItMask("TestSend",
//                                                         e_tType_resident,
//                                                         e_tPriority_0,
//                                                         ANOS_SEND_v4_TEST,
//                                                         ANOS_NULL,
//                                                         anos_Send_v4_test_assert,
//                                                         ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL,
// 														   ANOS_NULL);
//         // testTaskPbuf_v4_Recv_ptr = ANOS_Task_Reg_ItMask("TestRecv",
//         //                                              e_tType_resident,
//         //                                              e_tPriority_0,
//         //                                              ANOS_RECV_v4_TEST,
//         //                                              ANOS_NULL,
//         //                                              anos_Recv_v4_test_assert,
//         //                                              ANOS_NULL);

//         ANOS_Task_Add_ItMask(testTaskPbuf_v4_Send_ptr);
//         // ANOS_Task_Add_ItMask(testTaskPbuf_v4_Recv_ptr);
//     }

// #ifdef __cplusplus
// }
// #endif // Compatible C++
