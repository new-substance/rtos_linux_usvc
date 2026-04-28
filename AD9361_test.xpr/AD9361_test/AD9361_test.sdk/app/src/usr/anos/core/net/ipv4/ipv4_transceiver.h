#ifndef __NETWORK_IPV4_H_PROTECT
#define __NETWORK_IPV4_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "ipv4.h"
#include "anospktd.h"
#include "anosnetdev.h"
#include "udp_transceiver.h"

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
#define ETH_TO_80211_IP_NET "0.0.255.0"
#define ETH_TO_80211_IP "192.168.0.1"
    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/
    extern anos_err_t Ipv4_Transmit(anos_pktd_t *f_pbuf_ptr,
                                    uint8_t ttl,
                                    uint8_t protocol,
                                    ip_addr_t src_ip,
                                    ip_addr_t dest_ip);
    extern anos_err_t Ipv4_Receive(anos_pktd_t *f_pbuf_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __NETWORK_IPV4_H_PROTECT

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