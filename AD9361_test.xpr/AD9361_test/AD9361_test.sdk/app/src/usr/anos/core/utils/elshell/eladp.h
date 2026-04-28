#ifndef __ELADP_H_PROTECT
#define __ELADP_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "eldef.h"
#include "anossmm.h"
#include "xparameters.h"
#include "xuartps_hw.h"
#include "elprintf_test.h"
#include "xbsp_psuart.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

#define eladp_elcalloc(f_num, f_size) anos_calloc((f_num), (f_size))
#define eladp_elfree(f_ptr) anos_free((f_ptr))

#if (ELSHELL_TEST_ENABLE == 1)
#define eladp_elputc(f_char) elputc_test((f_char))
#else
#define eladp_elputc(f_char) XUartPs_SendByte(XBSP_PSUART1_BASEADDR, (f_char))
#endif

#define eladp_elgetc() XUartPs_RecvByte(STDIN_BASEADDRESS)
#define eladp_elcrtsec_start(f_secName) _critical_sec_start(f_secName)
#define eladp_elcrtsec_end(f_secName) _critical_sec_end(f_secName)
#define __eladp_packed __anos_packed
#define __eladp_align(bytes) __anos_align(bytes)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ELADP_H_PROTECT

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
