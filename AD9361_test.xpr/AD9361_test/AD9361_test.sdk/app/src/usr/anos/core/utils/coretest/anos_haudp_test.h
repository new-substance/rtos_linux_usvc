#ifndef __ANOS_HAUDP_TEST_H_PROTECT
#define __ANOS_HAUDP_TEST_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anospktd.h"
#include "udp_transceiver.h"
#include "anostime_ex.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

/*-------------------------------------------------------*\
                        Define
\*-------------------------------------------------------*/
#define ETH_NETDEV_LOCAL_IPV6 "2001:20::1"  // 有线网口 本地IPv6地址,终端地址
#define ETH_NETDEV_REMOTE_IPV6 "2001:20::2" // 有线网口 目的IPv6地址

#define HA_NETDEV_LOCAL_IPV6_1 "2001:4567:1111::3000:0001"
#define HA_NETDEV_DEST_IPV6_2 "2001:4567:1111::3000:0002"

#define ANOSNET_TRANSCEIVER_NUM (10U)
#define ANOSNET_TRANSCEIVER_DATA_LEN (8U)

#define anos_transceiver_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe(l_head_ptr, anos_pktd_t, m_pktdNode, c_iterator_ptr, tmpC_ptr)
#define anosnet_transceiver_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail(f_l_head_ptr, f_newNode_ptr)
#define anosnet_transceiver_list_pop_head(f_l_head_ptr) anos_list_pop_head(f_l_head_ptr)
#define anosnet_transceiver_list_pop_tail(f_l_head_ptr) anos_list_pop_tail(f_l_head_ptr)
#define anosnet_transceiver_list_del_all(f_l_head_ptr) anos_list_clear(f_l_head_ptr)
#define anosnet_transceiver_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del(f_l_head_ptr, f_delNode_ptr)
#define anosnet_transceiver_list_is_empty(f_l_head_ptr) anos_list_is_empty(f_l_head_ptr)
#define anosnet_transceiver_list_count(f_l_head_ptr) anos_list_count(f_l_head_ptr)

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t HA_UDP_Timer_Init();
    extern void Udp_Recv_v6_Func_List_Print(anos_pktd_t *f_pbuf_ptr, void *args);
    extern void ANOS_UDP_v6_BINDED_TEST();
    extern void ANOS_SEND_v6_TEST();
    extern void ANOS_Transceiver_v6_Output(anos_pktd_t *f_pbuf_ptr);
    extern void ANOS_RECV_v6_TEST();
    extern void ANOS_TRANSCEIVER_v6_Init_TEST(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_HAUDP_TEST_H_PROTECT

/*-------------------------------------------------------*\
                    Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/
