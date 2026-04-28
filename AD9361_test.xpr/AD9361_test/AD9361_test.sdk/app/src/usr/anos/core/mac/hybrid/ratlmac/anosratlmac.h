
#ifndef __ANOSRATLMAC_H_PROTECT
#define __ANOSRATLMAC_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/

#include "anosdef.h"
#include "anoslist.h"
#include "anospktd.h"
#include "anospktgen.h"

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

	extern anos_err_t ANOS_RAT_LMAC_Trans(anos_pktd_t *f_enqElem_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSRAT_RETRANS_H_PROTECT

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