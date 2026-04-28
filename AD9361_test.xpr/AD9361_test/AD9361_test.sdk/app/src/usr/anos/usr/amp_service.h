#ifndef AMP_SERVICE_H
#define AMP_SERVICE_H

#include "xil_types.h"

extern struct amp_ocm_map *ocm;

/**
 * ************************************************************************
 * @brief
 *      Set up amp runtime.
 *
 * @return XST_FAILURE on failure,  XST_SUCCESS on success.
 * ************************************************************************
 */
int amp_sys_init();

int mailbox_init(void);

int amp_send_eth(const void *eth_frame, int len, u16 flags);

void amp_service_dcache_flush_range(uint8_t *addr, u32 len);

void amp_service_dcache_invalidate_range(uint8_t *addr, u32 len);

#endif // _AMP_SERVICE_H_
