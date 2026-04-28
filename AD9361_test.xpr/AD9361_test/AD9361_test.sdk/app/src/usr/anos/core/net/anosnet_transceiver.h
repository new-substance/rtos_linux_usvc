#ifndef __NETWORK_H_PROTECT
#define __NETWORK_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "ipv6_transceiver.h"
#include "anostw.h"
#include "anosnetdev.h"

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

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/
    typedef enum
    {
        e_type_ipv4 = 1,
        e_type_ipv6,
        e_type_other
    } anos_ip_type_t;
    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/
    extern void NetWork_Receive(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *ptr);
    extern void NetWork_Recv_init(void);
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __NETWORK_H_PROTECT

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