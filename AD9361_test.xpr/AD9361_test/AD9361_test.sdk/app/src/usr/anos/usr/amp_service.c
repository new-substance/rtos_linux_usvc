#include "xil_io.h"
#include "xil_cache_l.h"
#include "xl2cc.h"
#include "xil_cache.h"
#include "xil_mmu.h"
#include "xscugic.h"
#include "xil_exception.h"
#include "xparameters.h"
#include "xscutimer.h"
#include "xscugic.h"
#include "cmm_ocm.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "amp_service.h"
#include "cmm_ocm.h"
#include "mb_constants.h"
#include "amp_printf.h"

#include "xbsp_scugic.h"
#include "anoscore.h"

#include "Linux_to_Rtos_svc.h"
#include "mailbox.h"

/* IRQ IDs*/
#define CORE1_MAILBOLX_INT_ID MB_IRQ_CORE1

struct amp_ocm_map *ocm;

static void mailbox_isr(void *callback_ref)
{
    u32 tag, val_l, val_h;

    while (!(Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_STATUS) & 0x1))
    {
        /* 先读数据，最后读 TAG（触发 FIFO pop） */
        val_l = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_VAL_L);
        val_h = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_VAL_H);
        dsb();
        tag = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_TAG);

        switch (tag)
        {
        case MB_EVENT_TX_READY:
            /* Linux -> baremetal: C1_net_ring 有数据 */
            Linux_to_Rtos_svc_Notify_AmpRx();
            break;

        default:
            amp_printf("Baremetal received from Core 0: TAG=0x%x, VAL=0x%x, VAH=0x%x\n",
                       tag, val_l, val_h);
            break;
        }
    }
}

int mailbox_init(void)
{
    int status;

    status = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, CORE1_MAILBOLX_INT_ID,
                                           (Xil_ExceptionHandler)mailbox_isr,
                                           NULL);
    if (status != XST_SUCCESS)
    {
        return status;
    }

    XScuGic_Enable(&g_scugic, CORE1_MAILBOLX_INT_ID);
    return XST_SUCCESS;
}

////////////////////////////////
// 系统初始化                  //
////////////////////////////////
int amp_sys_init()
{
    int status;

    ocm = (struct amp_ocm_map *)OCM_BASE_ADDR;
    Xil_SetTlbAttributes((UINTPTR)ocm, NORM_WB_CACHE);

    /* 这里要和linux驱动中memremap的类型一致 */
    for (u32 addr = 0x20000000; addr < 0x30000000; addr += 0x100000)
    {
        Xil_SetTlbAttributes(addr, NORM_WB_CACHE);
    }

    for (;;)
    {
        if (ocm->ctrl.magic == AMP_MAGIC_NUMBER)
            break;
        for (volatile int i = 0; i < 1000000; i++)
            ;
    }

    if (ocm->ctrl.version != AMP_PROTOCOL_VERSION)
    {
        amp_printf("Protocal version mismatch\n");
        return XST_FAILURE;
    }
    return XST_SUCCESS;
}

void amp_service_dcache_flush_range(uint8_t *addr, u32 len)
{
    if ((addr == NULL) || (len == 0U))
    {
        return;
    }

    u32 LocalAddr = addr;
    u32 end;
    u32 currmask;

    /* L2 Clean by Physical Address register */
    volatile u32 *L2CC_CLEAN_PA = (volatile u32 *)(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_CLEAN_PA_OFFSET);

    if (len == 0U)
    {
        return;
    }

    /* Disable interrupts to ensure atomicity for small transfers */
    currmask = mfcpsr();
#ifndef IRQ_FIQ_MASK
#define IRQ_FIQ_MASK 0xC0U
#endif
    mtcpsr(currmask | IRQ_FIQ_MASK);

    end = LocalAddr + len;
    LocalAddr &= ~(CACHELINE_SIZE - 1U);

    /* Clean each cache line from L1 and L2 */
    while (LocalAddr < end)
    {
        /* Clean L1 D-cache line (L1 → L2) */
#if defined(__GNUC__) || defined(__ICCARM__)
        /* Use DCCMVAC instead of DCCIMVAC (clean only, no invalidate) */
        __asm__ __volatile__("mcr p15, 0, %0, c7, c10, 1" ::"r"(LocalAddr) : "memory");
#else
        {
            volatile register u32 Reg __asm(XREG_CP15_CLEAN_DC_LINE_MVA_POC);
            Reg = LocalAddr;
        }
#endif

        /* Clean L2 cache line (L2 → DDR) */
        *L2CC_CLEAN_PA = LocalAddr;

        LocalAddr += CACHELINE_SIZE;
    }

    /* Cache sync - wait for all L2 operations to complete */
    Xil_Out32(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_SYNC_OFFSET, 0x0U);

    /* Poll until sync completes (bit 0 is cleared by hardware) */
    while (Xil_In32(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_SYNC_OFFSET) & 0x1U)
        ;

    dsb();

    mtcpsr(currmask);
}

void amp_service_dcache_invalidate_range(uint8_t *addr, u32 len)
{
    if ((addr == NULL) || (len == 0U))
    {
        return;
    }

    {
        const u32 cacheline = 32U;
        u32 tempadr = (u32)(UINTPTR)addr;
        u32 tempend;
        u32 currmask;

        volatile u32 *l2_inval_pa = (volatile u32 *)(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_INVLD_PA_OFFSET);
        volatile u32 *l2_clean_inval_pa = (volatile u32 *)(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_INV_CLN_PA_OFFSET);

#ifndef IRQ_FIQ_MASK
#define IRQ_FIQ_MASK 0xC0U
#endif
        currmask = mfcpsr();
        mtcpsr(currmask | IRQ_FIQ_MASK);

        tempend = tempadr + len;

        if ((tempadr & (cacheline - 1U)) != 0U)
        {
            tempadr &= (~(cacheline - 1U));

            /* Flush first unaligned line before invalidation to avoid data loss. */
            Xil_L1DCacheFlushLine(tempadr);
            *l2_clean_inval_pa = tempadr;
            Xil_Out32(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_SYNC_OFFSET, 0x0U);

            tempadr += cacheline;
        }

        if ((tempend & (cacheline - 1U)) != 0U)
        {
            tempend &= (~(cacheline - 1U));

            /* Flush last unaligned line before invalidation to avoid data loss. */
            Xil_L1DCacheFlushLine(tempend);
            *l2_clean_inval_pa = tempend;
            Xil_Out32(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_SYNC_OFFSET, 0x0U);
        }

        while (tempadr < tempend)
        {
            *l2_inval_pa = tempadr;
            Xil_Out32(XPS_L2CC_BASEADDR + XPS_L2CC_CACHE_SYNC_OFFSET, 0x0U);

#if defined(__GNUC__) || defined(__ICCARM__)
            asm_cp15_inval_dc_line_mva_poc(tempadr);
#else
            {
                volatile register u32 Reg __asm(XREG_CP15_INVAL_DC_LINE_MVA_POC);
                Reg = tempadr;
            }
#endif
            tempadr += cacheline;
        }

        dsb();
        mtcpsr(currmask);
    }
}
