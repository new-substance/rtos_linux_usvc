#ifndef __Linux_to_Rtos_svc_H_PROTECT
#define __Linux_to_Rtos_svc_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anosusvcdef.h"
#include "anosusvc.h"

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

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t Linux_to_Rtos_svc_Svc_Init(void);
    extern anos_err_t Linux_to_Rtos_svc_Svc_Deinit(void);
    extern anos_usvcd_t *Linux_to_Rtos_svc_Svc_Get_Usvcd(void);

    extern void Linux_to_Rtos_svc_Notify_AmpRx(void);
    extern anos_bool_t Linux_to_Rtos_svc_Is_AmpRx_Pending(void);
    extern void Linux_to_Rtos_svc_Clear_AmpRx_Pending(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __Linux_to_Rtos_svc_H_PROTECT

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