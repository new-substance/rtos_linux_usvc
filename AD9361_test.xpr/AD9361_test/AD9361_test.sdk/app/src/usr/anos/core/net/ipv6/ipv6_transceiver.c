/*---------------------------*\
            Include
\*---------------------------*/
#include "ipv6_transceiver.h"
#include "udp.h"
#include "arp.h"
#include "anosnetdev.h"
#include "anospktgen.h"
#include "anosnet_transceiver_test.h"
#include "xbsp_emacps.h"
#include "anosnetdev.h"
#include <string.h>
#include "scheduler.h"
#include "parser.h"
#include "interfacenet.h"
#include "routing_table.h"
#include "e0_nic_svc.h"
#include "nstack_svc.h"
#include "anos_hmacdef.h"
#include "anosnet_staticRouting.h"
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
    uint16_t notFind_cnt = 0;
    // extern   nos_dl_list_t    gl_linked_sta_list;
    anos_bool_t ieee80211_route_state = ANOS_FALSE;

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static anos_err_t ipv6_transmit_core(anos_pktd_t *f_pbuf_ptr,
                                         const ipv6_addr_t *src_ptr,
                                         const ipv6_addr_t *dest_ptr,
                                         uint8_t hl,
                                         uint8_t tc,
                                         uint8_t nexth);

    static void ipv6_local_deliver(anos_pktd_t *f_pbuf_ptr);
    static void ipv6_receive_core(anos_pktd_t *f_pbuf_ptr);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief ipv6包发送
     * @param f_pbuf_ptr 要发送的pbuf描述符指针
     * @param src_ptr 源ip地址指针
     * @param dest_ptr 目的ip地址指针
     * @param hl ipv6头的hop limit
     * @param tc ipv6头的traffic flow
     * @param nexth ipv6头的next hdr
     * @return anos_err_t
     */
    static anos_err_t ipv6_transmit_core(anos_pktd_t *f_pbuf_ptr,
                                         const ipv6_addr_t *src_ptr,
                                         const ipv6_addr_t *dest_ptr,
                                         uint8_t hl,
                                         uint8_t tc,
                                         uint8_t nexth)
    {
        ipv6_hdr_t *ipv6_hdr_ptr;
        uint32_t irq_status;
        anos_netdevd_t *tmp_netdev_ptr;
        anos_netdevd_t *tx_netdev_ptr = ANOS_NULL;
        int16_t i;
        uint8_t *tmpPbufStart_ptr = f_pbuf_ptr->m_pbuf_start_offset_ptr;
        anos_pktd_t *arp_pbuf_ptr;
        static uint8_t dest_ipv6_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xE0, 0x70, 0xBF, 0x77, 0x45};
        static uint8_t dest_ipv6_mac_wireless_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xaa, 0xaa, 0xaa, 0xaa, 0xbb, 0xcc};
        static uint8_t dest_ip_mac_broadcast_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
        static uint8_t ipv6_olsr_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x33, 0x33, 0x00, 0x00, 0x00, 0x6d};
        uint8_t dest_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
        uint8_t broadcast_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
        anos_netdevd_t *tmpCNetDevd_ptr;
        anos_netdevd_t *itNetDevd_ptr;

        if (__anos_unlikely(f_pbuf_ptr == ANOS_NULL))
        {
            LOCAL_PRINTF("ERR:ipv6_transmit_core:pbuf_ptr is null.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }

        uint16_t tmpPayloadLen = anos_ntohs(f_pbuf_ptr->m_apploadLen + UDP_HDR_LEN);
        ipv6_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr;

        pktgen_net_ipv6_set_vtcfl(f_pbuf_ptr, 6, tc, 0);
        pktgen_net_ipv6_set_payload_len(f_pbuf_ptr, tmpPayloadLen);
        pktgen_net_ipv6_set_next_hdr(f_pbuf_ptr, nexth);
        pktgen_net_ipv6_set_hop_limit(f_pbuf_ptr, hl);
        pktgen_net_ipv6_set_dest_addr(f_pbuf_ptr, dest_ptr);
        pktgen_net_ipv6_set_src_addr(f_pbuf_ptr, src_ptr);

        _critical_sec_start();
        // 确定发送网卡,在一开始的udp_connect中就已经确定是从哪个网卡发送了,因为src_addr就是从那个网卡拿来的
        anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
        {
            if (memcmp(&(itNetDevd_ptr->m_in6Config.m_in6_addr), src_ptr, 16) == 0)
            {
                f_pbuf_ptr->m_o_netdev_ptr = itNetDevd_ptr;
            }
        }
        _critical_sec_end();

        if (f_pbuf_ptr->m_o_netdev_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:ipv6_transmit_core:no proper netdev has been found to tx\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }
        tx_netdev_ptr = (anos_netdevd_t *)f_pbuf_ptr->m_o_netdev_ptr;

        anos_usvcd_t *e0NicSvc_ptr = E0_NIC_Svc_Get_Usvcd();
        if (e0NicSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:e0NicSvc_ptr is nullptr\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }

        anos_usvcd_t *tmpNStackSvc_ptr = NStack_Svc_Get_Usvcd();
        if (tmpNStackSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:tmpNStackSvc_ptr is nullptr\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }
        anos_list_t *tmpNStackE0TxList_ptr = &tmpNStackSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_E0_INDEX];
        if (tmpNStackE0TxList_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:tmpNStackE0TxList_ptr is nullptr\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }

        anos_list_t *tmpNStackHaTxList_ptr = &tmpNStackSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_HA_INDEX];
        if (tmpNStackHaTxList_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR:tmpNStackHaTxList_ptr is nullptr\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return ANOS_ERROR;
        }

        ipv6_addr_t next_hop_inroute; // 增加发送路由查询
        struct rt_entry *route;
        union olsr_ip_addr dest_ip;
        // 目的ip不是多播地址,即单播地址,先查arp表,然后根据选定的tx网卡,选择往以太网还是无线网发送
        if (!ipv6_addr_is_multicast(dest_ptr)) // dest_ip is not broadcast
        {
            // // 测试回环收发时使用
            // ANOS_Transceiver_v6_Output(f_pbuf_ptr);
            // return ANOS_EOK;
            // // 测试
            memcpy(&dest_ip.v6.u, &dest_ptr, sizeof(ipv6_addr_t));
            route = (struct rt_entry *)anosnet_lookup_staticRouting_table(&dest_ip);
            if (route != ANOS_NULL)
            {
                memcpy(&next_hop_inroute, (ipv6_addr_t *)route, sizeof(ipv6_addr_t));
            }
            else
            {
                route = olsr_lookup_routing_table(&dest_ip);
                if (route == ANOS_NULL)
                {
                    notFind_cnt++;
                    if (notFind_cnt > 10000)
                    {
                        LOCAL_PRINTF("ERR:ipv6_receive_core:80211 to 80211 forward can't find next hop.notFind_cnt = %d.\n\r", notFind_cnt);
                        notFind_cnt = 0;
                    }
                    return;
                }
                memcpy(&next_hop_inroute, &route->rt_nexthop.gateway, sizeof(ipv6_addr_t));
            }

            i = Ipv6_Arp_Entry_Search(&next_hop_inroute); // 增加发送路由查询
            if (i >= 0)
            {
                // memcpy(dest_mac_addr, g_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);

                switch (tx_netdev_ptr->m_type)
                {
                case e_type_ieee802:
                {
                    f_pbuf_ptr->m_payload_end_ptr += 4; // test!! ieee802.11数据帧需要4字节的FCS
                    pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                                                      0x08,
                                                      0,
                                                      ANOS_80211G_64QAM34_MCS,
                                                      gl_ipv6_arp_entry[i].mac_addr,
                                                      gl_ipv6_arp_entry[i].mac_addr);
                    pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 3, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);

                    // memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                    // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, e_qos_cat_ctrl2);
                    _critical_sec_start();
                    anos_pkt_list_add_tail(tmpNStackHaTxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                    _critical_sec_end();

                    break;
                }
                case e_type_ether:
                {
                    //  return ethernet_output(f_pbuf_ptr, dest_mac_addr, ETHTYPE_IP); // ETHTYPE_IP
                    memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                    pktgen_mac_8023_set_type(f_pbuf_ptr, anos_htons(ETHTYPE_IPV6));
                    // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, ANOS_QOS_LEVEL_ETH);
                    _critical_sec_start();
                    anos_pkt_list_add_tail(tmpNStackE0TxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                    _critical_sec_end();
                    break;
                }
                default:
                    break;
                }
                return ANOS_EOK;
            }
            else
            {
                ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                LOCAL_PRINTF("ERR:ipv6_transmit_core:IPv6 Send Failure,can't find dest mac address\n\r");
                return ANOS_ERROR;
            }
        }

        // 目的ip是多播地址
        //  如果是olsr pkt则组播ip地址映射为组播mac地址
        if (ipv6_addr_is_olsr_multicast(dest_ptr))
        {
            // // olsr发送测试
            // memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, ipv6_olsr_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
            // XBSP_EMACPS_0_Send(f_pbuf_ptr, f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, ETHTYPE_IPV6);
            // return ANOS_EOK;
            // // 测试

            switch (tx_netdev_ptr->m_type)
            {
            case e_type_ieee802:
            {
                f_pbuf_ptr->m_payload_end_ptr += 4; // test!! ieee802.11数据帧需要4字节的FCS
                pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                                                  0x08,
                                                  0,
                                                  ANOS_80211G_64QAM34_MCS,
                                                  ipv6_olsr_mac_addr,
                                                  gl_ipv6_arp_entry[i].mac_addr);
                pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 3, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);
                memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, ipv6_olsr_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, e_qos_cat_ctrl2);
                _critical_sec_start();
                anos_pkt_list_add_tail(tmpNStackHaTxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                _critical_sec_end();
                break;
            }
            case e_type_ether:
            {
                //  return ethernet_output(f_pbuf_ptr, dest_mac_addr, ETHTYPE_IP); // ETHTYPE_IP
                memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, ipv6_olsr_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                pktgen_mac_8023_set_type(f_pbuf_ptr, anos_htons(ETHTYPE_IPV6));
                // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, ANOS_QOS_LEVEL_ETH);
                _critical_sec_start();
                anos_pkt_list_add_tail(tmpNStackE0TxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                _critical_sec_end();
                break;
            }
            default:
            {
                break;
            }
            }
        }
        else // 是多播地址且不是olsr,则将目的mac映射为广播mac地址
        {
            switch (tx_netdev_ptr->m_type)
            {
            case e_type_ieee802:
            {
                f_pbuf_ptr->m_payload_end_ptr += 4; // test!! ieee802.11数据帧需要4字节的FCS
                pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                                                  0x08,
                                                  0,
                                                  ANOS_80211G_64QAM34_MCS,
                                                  gl_ipv6_arp_entry[i].mac_addr,
                                                  gl_ipv6_arp_entry[i].mac_addr);
                pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 3, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);
                memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, dest_ip_mac_broadcast_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, e_qos_cat_ctrl2);
                _critical_sec_start();
                anos_pkt_list_add_tail(tmpNStackHaTxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                _critical_sec_end();
                break;
            }
            case e_type_ether:
            {
                //  return ethernet_output(f_pbuf_ptr, dest_mac_addr, ETHTYPE_IP); // ETHTYPE_IP
                memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, dest_ip_mac_broadcast_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                pktgen_mac_8023_set_type(f_pbuf_ptr, ETHTYPE_IPV6);
                // tx_netdev_ptr->m_doTx_ptr(tx_netdev_ptr, f_pbuf_ptr, ANOS_QOS_LEVEL_ETH);
                _critical_sec_start();
                anos_pkt_list_add_tail(tmpNStackE0TxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                _critical_sec_end();
                break;
            }
            default:
            {
                break;
            }
            }
        }

        return ANOS_EOK;
    }

    /**
     * @brief ipv6向高层协议传递
     * @param f_pbuf_ptr 特定的pkt指针
     * @note 将pkt往上层协议传递
     */
    static void ipv6_local_deliver(anos_pktd_t *f_pbuf_ptr)
    {
        ipv6_hdr_t *ipv6_hdr_ptr;
        uint8_t nexth;

        ipv6_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr;
        nexth = ipv6_hdr_get_next_hdr(ipv6_hdr_ptr);

        switch (nexth)
        {
        case IPV6_NEXTH_TCP:
        {
            LOCAL_PRINTF("ERR:ipv6_local_deliver:local tcp pkt\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            // return tcp_receive(pbuf_ptr);
        }
        break;

        case IPV6_NEXTH_NONE:
        {
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
        }
        break;

        case IPV6_NEXTH_UDP:
        {
            Udp_Receive_Ipv6(f_pbuf_ptr);
        }
        break;

        default:
        {
            LOCAL_PRINTF("ERR:ipv6_local_deliver:ipv6_hdr's nexth is wrong\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
        }
        break;
        }
    }

    /**
     * @brief ip层中对于ipv6 pkt的核心处理
     * @param f_pbuf_ptr 传递的pkt指针
     * @note 在该函数中对于下层协议传进来的pkt进行去处处理:可能的去处:1:不向上继续传递,转发出去 2:是本节点的pkt,往高层协议传递 3:错误pkt,直接进行错误处理
     */
    static uint8_t node3_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x02, 0x42, 0xc0, 0xa8, 0x64, 0x03};
    static void ipv6_receive_core(anos_pktd_t *f_pbuf_ptr)
    {
        const ipv6_hdr_t *ipv6_hdr_ptr;
        // anos_netdevd_t *netdev_ptr;
        uint16_t len;
        uint8_t nexth;
        int16_t i;
        ipv6_addr_t src_addr, dest_addr, next_hop_hna_addr;
        ipv6_addr_t *dest_addr_ptr;
        ipv6_addr_t eth0_ip, eth1_ip, ieee_80211_ip, next_hop_inroute;
        uint8_t dest_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
        uint8_t broadcast_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
        struct rt_entry *route;
        union olsr_ip_addr olsr_ip, dest_ip, ieee_tmpmask; // next_hop_inroute;
        union olsr_ip_addr ieee_route_addr;
        anos_pktd_t *arp_pbuf_ptr;
        // nos_sta_info_t *sta_ptr;
        anos_netdevd_t *tmpCNetDevd_ptr;
        anos_netdevd_t *itNetDevd_ptr;

        ipv6_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr;

        if (memcmp(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_src_addr, node3_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0)
        {
            LOCAL_PRINTF("DBG:DROP\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        if (ipv6_hdr_get_version(ipv6_hdr_ptr) != 6)
        {
            LOCAL_PRINTF("ERR:ipv6 hdr version wrong.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        len = (ipv6_hdr_get_hdr_plen(ipv6_hdr_ptr));
        // 目前默认网络层上层就是udp头,所以暂时设置为如果连udp头长度都不够,直接释放该包,如果未来在网络层之上有新的功能,这地方要改动
        if (len < UDP_HDR_LEN)
        {
            LOCAL_PRINTF("ERR:udp hdr len too short.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        if (ipv6_addr_is_v4_to_v6(&(ipv6_hdr_get_src_addr(ipv6_hdr_ptr))) ||
            ipv6_addr_is_v4_to_v6(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))) ||
            ipv6_addr_is_multicast(&(ipv6_hdr_get_src_addr(ipv6_hdr_ptr))))
        {
            LOCAL_PRINTF("ERR:ipv6 src addr is v4 to v6 or dest addr is v4 to v6 or src addr is muti .\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        // 如果源地址是全0并且目的地址不是请求节点多播地址,则TAG_NPKTD_Drop
        if (ipv6_addr_isany_val(&(ipv6_hdr_get_src_addr(ipv6_hdr_ptr))) &&
            !ipv6_addr_is_solicited_node(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))))
        {
            LOCAL_PRINTF("ERR:ipv6 src addr is zero and dest addr is not muti.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
        {
            if (itNetDevd_ptr->m_type == e_type_ether)
            {
                if (strcmp(ETHERNET_0_NET_DEV_NAME, itNetDevd_ptr->m_devName) == 0)
                {
                    ipv6_addr_copy(eth0_ip, itNetDevd_ptr->m_in6Config.m_in6_addr);
                }
                else if (strcmp(ETHERNET_1_NET_DEV_NAME, itNetDevd_ptr->m_devName) == 0)
                {
                    ipv6_addr_copy(eth1_ip, itNetDevd_ptr->m_in6Config.m_in6_addr);
                }
                else
                {
                    LOCAL_PRINTF("ERR:ipv6_receive_core:netdevd's name is wrong,\n\r");
                }
            }
            else if (itNetDevd_ptr->m_type == e_type_ieee802)
            {
                ipv6_addr_copy(ieee_80211_ip, itNetDevd_ptr->m_in6Config.m_in6_addr);
            }
            else
            {
                LOCAL_PRINTF("ERR:ipv6_receive_core:netdevd's type is wrong\n\r");
            }
        }

        dest_addr = ipv6_hdr_get_dest_addr(ipv6_hdr_ptr);
        dest_addr_ptr = &dest_addr;

        // 判断pbuf的目的地址是否是本节点
        if (ipv6_addr_is_equal(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr)), &(((anos_netdevd_t *)(f_pbuf_ptr->m_i_netdev_ptr))->m_in6Config.m_in6_addr)))
        {
            ipv6_local_deliver(f_pbuf_ptr); // 接收的pbuf的目的地址为本节点,向上交付
            return;
        }
        else
        {
            if (ipv6_addr_is_multicast(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))))
            {
                src_addr = ipv6_hdr_get_src_addr(ipv6_hdr_ptr);

                // 判断pbuf的目的地址是否是接口本地或者链路本地组播地址亦或是olsr组播地址,如果是则本地记录该ipv6版本arp条目,并向上交付
                if (ipv6_addr_isallnodes_iflocal(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))) ||
                    ipv6_addr_isallnodes_linklocal(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))) ||
                    ipv6_addr_is_olsr_multicast(&(ipv6_hdr_get_dest_addr(ipv6_hdr_ptr))))
                {
                    // arp_eth_mac_entry_receive(f_pbuf_ptr);
                    ipv6_local_deliver(f_pbuf_ptr);
                    return;
                }
                else
                {
                    ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                    return;
                }
            }
            else
            {
                anos_usvcd_t *e0NicSvc_ptr = E0_NIC_Svc_Get_Usvcd();
                if (e0NicSvc_ptr == ANOS_NULL)
                {
                    LOCAL_PRINTF("ERR:e0NicSvc_ptr is nullptr\n\r");
                    return ANOS_ERROR;
                }

                anos_usvcd_t *tmpNStackSvc_ptr = NStack_Svc_Get_Usvcd();
                if (tmpNStackSvc_ptr == ANOS_NULL)
                {
                    LOCAL_PRINTF("ERR:tmpNStackSvc_ptr is nullptr\n\r");
                    return ANOS_ERROR;
                }
                anos_list_t *tmpNStackE0TxList_ptr = &tmpNStackSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_E0_INDEX];
                if (tmpNStackE0TxList_ptr == ANOS_NULL)
                {
                    LOCAL_PRINTF("ERR:tmpNStackE0TxList_ptr is nullptr\n\r");
                    return ANOS_ERROR;
                }

                anos_list_t *tmpNStackHaTxList_ptr = &tmpNStackSvc_ptr->mu_uSvcPrv.m_nstack.m_netdevTxListArr[NSTACK_TX_LIST_HA_INDEX];
                if (tmpNStackHaTxList_ptr == ANOS_NULL)
                {
                    LOCAL_PRINTF("ERR:tmpNStackHaTxList_ptr is nullptr\n\r");
                    return ANOS_ERROR;
                }
                // 转发逻辑
                switch (((anos_netdevd_t *)(f_pbuf_ptr->m_i_netdev_ptr))->m_type)
                {
                case e_type_ieee802: // 从无线网卡收到的转发包,判断是要发到下面的有线还是往外发送到别的无线
                {
                    // 要发到以太网0中
                    if (ipv6_prefix_is_equal(&dest_addr, &eth0_ip, 64))
                    {
                        i = Ipv6_Arp_Entry_Search(&dest_addr);
                        if (i >= 0)
                        {
                            // memcpy(dest_mac_addr, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                            // g_eth0_nic_ptr->m_doTx_ptr(g_eth0_nic_ptr, f_pbuf_ptr, ANOS_QOS_LEVEL_ETH);
                            // 无线头转以太网头
                            // memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                            // 配置以太网包的目的mac地址和类型字段
                            f_pbuf_ptr->m_payload_end_ptr = f_pbuf_ptr->m_payload_start_ptr + IPV6_HDR_LEN + len - 1;
                            f_pbuf_ptr->m_appload_start_ptr = (uint8_t *)(f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr) + IPV6_HDR_LEN;
                            f_pbuf_ptr->m_appload_end_ptr = f_pbuf_ptr->m_appload_start_ptr + len - 1;

                            memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                            pktgen_mac_8023_set_type(f_pbuf_ptr, anos_htons(ETHTYPE_IPV6));
                            anos_pktd_process_trace(f_pbuf_ptr, ANOS_PKTD_PROCESS_HA2ETH_MASK);

                            _critical_sec_start();
                            anos_pkt_list_add_tail(tmpNStackE0TxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                            _critical_sec_end();
                            return;
                        }
                        else
                        {
                            LOCAL_PRINTF("ERR:ipv6_receive_core:The mac address corresponding to the destination eth ip address cannot be found\n\r");
                            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                            return;
                        }
                    }
                    // 要发到以太网1中,目前e1的网卡服务还未写,这里的发送还未改
                    else if (ipv6_prefix_is_equal(&dest_addr, &eth1_ip, 64))
                    {
                        i = Ipv6_Arp_Entry_Search(&dest_addr);
                        if (i >= 0)
                        {
                            memcpy(dest_mac_addr, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                            g_eth1_nic_ptr->m_doTx_ptr(g_eth1_nic_ptr, f_pbuf_ptr, ANOS_QOS_LEVEL_ETH);
                            return;
                        }
                        else
                        {
                            LOCAL_PRINTF("ERR:ipv6_receive_core:The mac address corresponding to the destination eth ip address cannot be found\n\r");
                            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                            return;
                        }
                    }
                    else // 要发到外面的无线设备
                    {
                        memcpy(&dest_ip.v6.u, &dest_addr, sizeof(ipv6_addr_t));
                        route = (struct rt_entry *)anosnet_lookup_staticRouting_table(&dest_ip);
                        if (route != ANOS_NULL)
                        {
                            memcpy(&next_hop_inroute, (ipv6_addr_t *)route, sizeof(ipv6_addr_t));
                        }
                        else
                        {
                            route = olsr_lookup_routing_table(&dest_ip);
                            if (route == ANOS_NULL)
                            {
                                notFind_cnt++;
                                if (notFind_cnt > 10000)
                                {
                                    LOCAL_PRINTF("ERR:ipv6_receive_core:80211 to 80211 forward can't find next hop.notFind_cnt = %d.\n\r", notFind_cnt);
                                    notFind_cnt = 0;
                                }
                            }
                            memcpy(&next_hop_inroute, &route->rt_nexthop.gateway, sizeof(ipv6_addr_t));
                        }
                        if (route != ANOS_NULL)
                        {
                            i = Ipv6_Arp_Entry_Search(&next_hop_inroute);
                            if (i >= 0) // g_arp_entry[i].state == ARP_STATE_STABLE
                            {
                                // memcpy(dest_mac_addr, g_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                                // g_hybrid_nic_ptr->m_doTx_ptr(g_hybrid_nic_ptr, f_pbuf_ptr, e_qos_cat_ctrl2);
                                pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                                                                  0x08,
                                                                  0,
                                                                  ANOS_80211G_64QAM34_MCS,
                                                                  gl_ipv6_arp_entry[i].mac_addr,
                                                                  gl_ipv6_arp_entry[i].mac_addr);
                                pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 3, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);
                                memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr->m_addr_1, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                                anos_pktd_process_trace(f_pbuf_ptr, ANOS_PKTD_PROCESS_FLOAT_MASK);

                                _critical_sec_start();
                                anos_pkt_list_add_tail(tmpNStackHaTxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                                _critical_sec_end();
                                return;
                            }
                            else
                            {
                                ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                                LOCAL_PRINTF("ERR:ipv6_receive_core:The mac address corresponding to the destination 80211 ip address cannot be found\n\r");
                                return;
                            }
                        }
                    }

                    //!!!这部分是hna的,关于hna包生成在别的地方写,并且相应的hna处理应该在olsr代码部分作处理,ip层应该不需要进行任何操作,问问ll
                    // struct olsr_ip_prefix prefix;
                    // ipv6_addr_t ip6_hna_addr, tmp_netmask;
                    // struct ip_prefix_list *entry;

                    // olsr_prefix_to_netmask(&tmp_netmask, IPV6_PREFIX_LEN);
                    // for (int i = 0; i < 4; i++)
                    // {
                    //     ip6_hna_addr.addr[i] = dest_addr.addr[i] & tmp_netmask.addr[i];
                    // }
                    // memcpy(&prefix.prefix.v6.u, &ip6_hna_addr, sizeof(struct in6_addr));
                    // entry = ip_prefix_list_find(olsr_cnf->hna_entries, &prefix.prefix, IPV6_PREFIX_LEN);
                    // if (entry == NULL)
                    // {
                    //     break;
                    // }
                    // memcpy(&next_hop_hna_addr, &entry->net.prefix.v6.u, sizeof(ipv6_addr_t));
                    // i = arp_entry_search_ipaddr(next_hop_hna_addr);
                    // if (i >= 0) //
                    // {
                    //     memcpy(dest_mac_addr, g_arp_entry[i].mac_addr, NOS_MAC_HW_ADDR_LEN);
                    //     return mix_access_bss_xmit_data(f_pbuf_ptr, dest_mac_addr);
                    // }
                    // else
                    // {
                    //     ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                    //     LOCAL_PRINTF("IPv6 Retransmit Failure,can't find dest mac address");
                    //     return;
                    // }

                    // break;
                }
                case e_type_ether: // 从有线网卡收到的包,需要转发到外面的无线设备
                {
                    // if (ieee80211_route_state == ANOS_TRUE)
                    // {
                    // 	_critical_sec_start();
                    // 	// //???为什么要for 发送
                    // 	// sta_info_for_each(sta_ptr, &gl_linked_sta_list)
                    // 	// {
                    // 	//     // return mix_access_bss_xmit_data(f_pbuf_ptr, sta_ptr->mac_addr);
                    // 	// }
                    // 	_critical_sec_end();
                    // 	return;
                    // 	break;
                    // }

                    memcpy(&dest_ip.v6.u, &dest_addr, sizeof(ipv6_addr_t));
                    route = (struct rt_entry *)anosnet_lookup_staticRouting_table(&dest_ip);
                    if (route != ANOS_NULL)
                    {
                        memcpy(&next_hop_inroute, (ipv6_addr_t *)route, sizeof(ipv6_addr_t));
                    }
                    else
                    {
                        route = olsr_lookup_routing_table(&dest_ip);
                        if (route == ANOS_NULL)
                        {
                            notFind_cnt++;
                            if (notFind_cnt > 10000)
                            {
                                LOCAL_PRINTF("ERR:ipv6_receive_core:80211 to 80211 forward can't find next hop.notFind_cnt = %d.\n\r", notFind_cnt);
                                notFind_cnt = 0;
                            }
                            break;
                        }
                        memcpy(&next_hop_inroute, &route->rt_nexthop.gateway, sizeof(ipv6_addr_t));
                    }
                    i = Ipv6_Arp_Entry_Search(&next_hop_inroute);
                    if (i >= 0)
                    {

                        f_pbuf_ptr->m_payload_end_ptr = f_pbuf_ptr->m_payload_start_ptr + IPV6_HDR_LEN + len - 1 + 4;
                        f_pbuf_ptr->m_appload_start_ptr = (uint8_t *)(f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr) + IPV6_HDR_LEN;
                        f_pbuf_ptr->m_appload_end_ptr = f_pbuf_ptr->m_appload_start_ptr + len - 1;

                        // pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                        // 								  0x08,
                        // 								  0,
                        // 								  ANOS_80211G_64QAM34_MCS,
                        // 								  gl_ipv6_arp_entry[i].mac_addr,
                        // 								  gl_ipv6_arp_entry[i].mac_addr);
                        // pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 1, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);

                        pktgen_mac_80211_set_data_pkt_hdr(f_pbuf_ptr,
                                                          0x0C,
                                                          0,
                                                          ANOS_80211G_64QAM34_MCS,
                                                          gl_ipv6_arp_entry[i].mac_addr,
                                                          gl_ipv6_arp_entry[i].mac_addr);
                        pktgen_phy_hdr_gen(f_pbuf_ptr, ANOS_80211G_64QAM34_MCS, 6, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0);

                        // memcpy(f_pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr, gl_ipv6_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
                        // g_hybrid_nic_ptr->m_doTx_ptr(g_hybrid_nic_ptr, f_pbuf_ptr, e_qos_cat_ctrl2);
                        anos_pktd_process_trace(f_pbuf_ptr, ANOS_PKTD_PROCESS_ETH2HA_MASK);
                        // 有线转无线时需要将结束指针重新设置

                        _critical_sec_start();
                        anos_pkt_list_add_tail(tmpNStackHaTxList_ptr, &(f_pbuf_ptr->m_pktdNode));
                        _critical_sec_end();
                        return;
                    }
                    else
                    {
                        ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
                        LOCAL_PRINTF("ERR:ipv6_receive_core:IPv6 Retransmit Failure,can't find dest mac address\n\r");
                        return;
                    }
                    break;
                }
                default:
                {
                    break;
                }
                }
            }
            goto TAG_NPKTD_Drop;
        }
        return;

    TAG_NPKTD_Drop:
        // f_pbuf_ptr->m_i_netdev_ptr->m_netDevStatus.m_rxErrors++;
        LOCAL_PRINTF("ERR:ipv6_receive_core:pbuf wrong!\n\r");
        ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 用户调用,ipv6包发送函数
     * @param f_pbuf_ptr 要发送的pbuf描述符指针
     * @param src_ptr 源ip地址指针
     * @param dest_ptr 目的ip地址指针
     * @param hl ipv6头的hop limit
     * @param tc ipv6头的traffic flow
     * @param nexth ipv6头的next hdr
     * @return anos_err_t
     */
    anos_err_t Ipv6_Transmit(anos_pktd_t *f_pbuf_ptr,
                             const ipv6_addr_t *src_ptr,
                             const ipv6_addr_t *dest_ptr,
                             uint8_t hl,
                             uint8_t tc,
                             uint8_t nexth)
    {
        return ipv6_transmit_core(f_pbuf_ptr,
                                  src_ptr,
                                  dest_ptr,
                                  hl,
                                  tc,
                                  nexth);
    }

    /**
     * @brief ip层中对于ipv6 pkt的核心处理
     * @param f_pbuf_ptr 传递的pkt指针
     * @note 在该函数中对于下层协议传进来的pkt进行去处处理:可能的去处:1:不向上继续传递,转发出去 2:是本节点的pkt,往高层协议传递 3:错误pkt,直接进行错误处理
     */
    void Ipv6_Receive(anos_pktd_t *f_pbuf_ptr)
    {
        ipv6_receive_core(f_pbuf_ptr);
    }

#ifdef __cplusplus
}
#endif // Compatible C++
