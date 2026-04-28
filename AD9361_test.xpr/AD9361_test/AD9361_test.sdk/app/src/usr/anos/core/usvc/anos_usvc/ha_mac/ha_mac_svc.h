#ifndef __HA_MAC_SVC_H_PROTECT
#define __HA_MAC_SVC_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anosusvc.h"
#include "anossta.h"
#include "anosibss.h"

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
/**/ #define HA_MAC_SVC_OUT_SVC_SRC_ENABLE (0)


    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t HA_Mac_Svc_Init(void);
    extern anos_err_t HA_Mac_Svc_Deinit(void);
    extern anos_usvcd_t *HA_Mac_Svc_Get_Usvcd(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_MAC_SVC_H_PROTECT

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