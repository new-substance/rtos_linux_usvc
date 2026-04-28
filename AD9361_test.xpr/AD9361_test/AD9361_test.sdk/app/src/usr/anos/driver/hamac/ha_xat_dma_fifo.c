/*---------------------------*\
            Include
\*---------------------------*/
#include "ha_xat_dma_fifo.h"

#ifdef __cplusplus
    extern "C"{
#endif					//Compatible C++
#ifdef DEBUG_LOCAL_LOG_OUTPUT
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#ifdef LOCAL_PRINTF
#undef LOCAL_PRINTF
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if(DEBUG_LOCAL_LOG_OUTPUT == 1)
    #define LOCAL_PRINTF LOG_PRINTF
#else
    #define LOCAL_PRINTF
#endif
/*-------------------------------------------------------*\
                      Static PV
\*-------------------------------------------------------*/

/*-------------------------------------------------------*\
                Static fun declaration
\*-------------------------------------------------------*/

/*-------------------------------------------------------*\
                Static function body
\*-------------------------------------------------------*/

/*-------------------------------------------------------*\
                Extern function body
\*-------------------------------------------------------*/

#ifdef __cplusplus
    }
#endif					//Compatible C++