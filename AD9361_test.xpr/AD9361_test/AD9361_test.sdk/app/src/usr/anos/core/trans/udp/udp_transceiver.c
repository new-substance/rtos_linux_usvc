

/*---------------------------*\
            Include
\*---------------------------*/
#include "udp_transceiver.h"
#include "parser.h"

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

    // // udp协议控制块队列
    // // ipv4
    // anos_list_t fg_anos_Ipv4_UdpPcbList;
    // anos_list_t *fg_anos_Ipv4_UdpPcbList_ptr = &fg_anos_Ipv4_UdpPcbList;

    // // ipv6
    // anos_list_t fg_anos_Ipv6_UdpPcbList;
    // anos_list_t *fg_anos_Ipv6_UdpPcbList_ptr = &fg_anos_Ipv6_UdpPcbList;

    extern anos_list_t *fg_anos_Ipv4_UdpPcbList_ptr;
    extern anos_list_t *fg_anos_Ipv6_UdpPcbList_ptr;

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/
    /**
     * @brief 将绑定好并加入pcb管理链表中的pcb所对应的pbuf发送到网络层
     * @param pcb_ptr pcb指针
     * @param f_pbuf_ptr 要发送的pbuf指针
     * @param ip_version 选择ipv4发送还是ipv6发送
     * @return anos_err_t
     */
    anos_err_t Udp_Send(udp_pcb_t *pcb_ptr, anos_pktd_t *f_pbuf_ptr, uint32_t ip_version)
    {
        udp_hdr_t *udp_hdr_ptr;
        uint16_t chksum;
        uint16_t local_port;
        uint16_t remote_port;
        uint16_t len;

        if (__anos_unlikely(!pcb_ptr || !f_pbuf_ptr))
            return ANOS_ERROR;

        if (!UDP_IS_CONNECTED(pcb_ptr))
        {
            LOCAL_PRINTF("ERR:Udp_Send:udp_pcb is not connected\n\r");
            return ANOS_ERROR;
        }

        local_port = anos_htons(pcb_ptr->m_local_port);
        remote_port = anos_htons(pcb_ptr->m_remote_port);
        len = anos_htons(f_pbuf_ptr->m_apploadLen + UDP_HDR_LEN);
        // 在udp中,0 checksum表示不进行校验,默认数据无误
        chksum = anos_htons(0x0000);

        // 封装该pkt的udp头
        udp_hdr_ptr = f_pbuf_ptr->m_udpHdr_ptr;

        pktgen_trans_udp_set_src_port(f_pbuf_ptr, local_port);
        pktgen_trans_udp_set_dest_port(f_pbuf_ptr, remote_port);
        pktgen_trans_udp_set_plen(f_pbuf_ptr, len);
        pktgen_trans_udp_set_chksum(f_pbuf_ptr, chksum);

        // udp头封装完成,发送到网络层
        if (ip_version == ANOS_IPV4)
        {
            return Ipv4_Transmit(f_pbuf_ptr,
                                 pcb_ptr->m_ip_pcb.ttl,
                                 IPPROTO_UDP,
                                 pcb_ptr->m_ip_pcb.local_ip.ip4,
                                 pcb_ptr->m_ip_pcb.remote_ip.ip4);
        }
        else if (ip_version == ANOS_IPV6)
        {
            return Ipv6_Transmit(f_pbuf_ptr,
                                 &(pcb_ptr->m_ip_pcb.local_ip.ip6),
                                 &(pcb_ptr->m_ip_pcb.remote_ip.ip6),
                                 1,
                                 0,
                                 IPV6_NEXTH_UDP);
        }
        else
        {
            return ANOS_ERROR;
        }
    }

    /**
     * @brief 在ipv4中的ip层中调用,发往udp
     * @param f_pbuf_ptr 要接收的pbuf指针
     */
    // ipv4网络层调用
    void Udp_Receive_Ipv4(anos_pktd_t *f_pbuf_ptr)
    {
        udp_hdr_t *udp_hdr_ptr;
        uint16_t src_port;
        uint16_t dest_port;
        udp_pcb_t *pcb_ptr;
        ipv6_addr_t src_addr;
        udp_pcb_t *itPcb_ptr;
        udp_pcb_t *tmpCPcb_ptr;
        uint16_t udp_len;

        pcb_ptr = ANOS_NULL;
        if (__anos_unlikely(!f_pbuf_ptr))
        {
            return;
        }

        f_pbuf_ptr->m_udpHdr_ptr = f_pbuf_ptr->m_pbuf_start_offset_ptr + PKTGEN_TRANS_UDP_V4_HDR_OFFSET;
        udp_hdr_ptr = f_pbuf_ptr->m_udpHdr_ptr;
        udp_len = anos_ntohs(f_pbuf_ptr->m_udpHdr_ptr->len);
        f_pbuf_ptr->m_appload_start_ptr = (uint8_t *)(f_pbuf_ptr->m_udpHdr_ptr) + UDP_HDR_LEN;
        f_pbuf_ptr->m_apploadLen = udp_len - UDP_HDR_LEN;
        f_pbuf_ptr->m_appload_end_ptr = f_pbuf_ptr->m_appload_start_ptr + f_pbuf_ptr->m_apploadLen;
        // 检查该pbuf中的数据长度是否合法
        if (f_pbuf_ptr->m_apploadLen == 0)
        {
            // 该pbuf没有appload,直接丢弃
            LOCAL_PRINTF("WAR: Udp_Receive: appload's length is zero, discarded\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        /* convert src and dest ports to host byte order */
        dest_port = anos_ntohs(udp_hdr_ptr->dest_port);
        // src_addr = f_pbuf_ptr->ip_hdr_ptr->src_addr; // my_test

        anos_udp_pcb_list_foreach_entry_safe(fg_anos_Ipv4_UdpPcbList_ptr, itPcb_ptr, tmpCPcb_ptr)
        {
            if (itPcb_ptr->m_local_port == dest_port)
            {
                pcb_ptr = itPcb_ptr;
                break;
            }
        }

        if (pcb_ptr == ANOS_NULL)
        {
            // 没有找到匹配的本地端口
            LOCAL_PRINTF("ERR: Udp_Receive_Ipv4:not match local port.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);

            return;
        }

        // 至此该pkt正常接收,如果有相应的回调函数要处理此pkt,则调用处理,否则直接丢弃
        if (pcb_ptr->m_recv_fn_ptr != ANOS_NULL)
        {
            pcb_ptr->m_recv_fn_ptr(f_pbuf_ptr, pcb_ptr->m_fn_para_ptr);
        }
        else
        {
            // 测试用
            LOCAL_PRINTF("WAR: Udp_Receive_Ipv4:UDP_PTR's callback func is a nullptr");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
        }
    }

    /**
     * @brief 在ipv6中的ip层中调用,发往udp
     * @param f_pbuf_ptr 要接收的pbuf指针
     */
    // ipv6网络层调用
    void Udp_Receive_Ipv6(anos_pktd_t *f_pbuf_ptr)
    {
        udp_hdr_t *udp_hdr_ptr;
        uint16_t src_port;
        uint16_t dest_port;
        udp_pcb_t *pcb_ptr;
        ipv6_addr_t src_addr;
        udp_pcb_t *itPcb_ptr;
        udp_pcb_t *tmpCPcb_ptr;
        uint16_t udp_len;

        pcb_ptr = ANOS_NULL;
        if (__anos_unlikely(!f_pbuf_ptr))
        {
            return;
        }

        src_addr = ipv6_hdr_get_src_addr(f_pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr);
        f_pbuf_ptr->m_udpHdr_ptr = f_pbuf_ptr->m_pbuf_start_offset_ptr + PKTGEN_TRANS_UDP_V6_HDR_OFFSET;
        udp_hdr_ptr = f_pbuf_ptr->m_udpHdr_ptr;
        udp_len = anos_ntohs(f_pbuf_ptr->m_udpHdr_ptr->len);
        f_pbuf_ptr->m_appload_start_ptr = (uint8_t *)(f_pbuf_ptr->m_udpHdr_ptr) + UDP_HDR_LEN;
        f_pbuf_ptr->m_apploadLen = udp_len - UDP_HDR_LEN;
        f_pbuf_ptr->m_appload_end_ptr = f_pbuf_ptr->m_appload_start_ptr + f_pbuf_ptr->m_apploadLen;
        // 检查该pbuf中的数据长度是否合法
        if (f_pbuf_ptr->m_apploadLen == 0)
        {
            // 该pbuf没有appload,直接丢弃
            LOCAL_PRINTF("WAR: Udp_Receive: appload's length is zero, discarded\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        /* convert src and dest ports to host byte order */
        dest_port = anos_ntohs(udp_hdr_ptr->dest_port);
        // src_addr = f_pbuf_ptr->ip_hdr_ptr->src_addr; // my_test

        anos_udp_pcb_list_foreach_entry_safe(fg_anos_Ipv6_UdpPcbList_ptr, itPcb_ptr, tmpCPcb_ptr)
        {
            if (itPcb_ptr->m_local_port == dest_port)
            {
                pcb_ptr = itPcb_ptr;
                break;
            }
        }

        if (pcb_ptr == ANOS_NULL)
        {
            // 没有找到匹配的本地端口,测试用
            LOCAL_PRINTF("DBG:Udp_Receive_Ipv6:not match local port.\n\r");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            return;
        }

        // 至此该pkt正常接收,如果有相应的回调函数要处理此pkt,则调用处理,否则直接丢弃
        if (pcb_ptr->m_recv_fn_ptr != ANOS_NULL)
        {
            if (pcb_ptr->m_recv_fn_ptr == test_olsr_input_v6)
            {
                pcb_ptr->m_recv_fn_ptr(f_pbuf_ptr, &src_addr);
                // 处理完pkt后,本地要释放pkt,否则会造成pkt池泄漏
                ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            }
            else
            {
                pcb_ptr->m_recv_fn_ptr(f_pbuf_ptr, pcb_ptr->m_fn_para_ptr);
                // 处理完pkt后,本地要释放pkt,否则会造成pkt池泄漏
                ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
            }
        }
        else
        {
            // 测试用
            LOCAL_PRINTF("WAR: Udp_Receive_Ipv6:UDP_PTR's callback func is a nullptr");
            ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
        }
    }

#ifdef __cplusplus
}
#endif // Compatible C++
