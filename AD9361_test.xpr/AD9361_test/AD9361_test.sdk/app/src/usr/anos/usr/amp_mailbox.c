#include "mailbox.h"
#include "mb_constants.h"
#include "xil_types.h"
#include "xil_io.h"

int is_mailbox_empty()
{
    u32 status = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_STATUS);
    return status & 0x1;
}

int is_mailbox_full()
{
    u32 status = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE0_STATUS);
    return status & 0x2;
}

int mailbox_push(struct mailbox_event *mb_ev)
{
    if (is_mailbox_full())
        return -1;
    Xil_Out32(MAILBOX_BASEADDR + MB_OFF_CORE0_VAL_L, mb_ev->val_l);
    Xil_Out32(MAILBOX_BASEADDR + MB_OFF_CORE0_VAL_H, mb_ev->val_h);
    dsb();
    Xil_Out32(MAILBOX_BASEADDR + MB_OFF_CORE0_TAG, mb_ev->tag);
    return 0;
}

int mailbox_pop(struct mailbox_event *mb_ev)
{
    if (is_mailbox_empty())
        return -1;
    mb_ev->val_l = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_VAL_L);
    mb_ev->val_h = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_VAL_H);
    dsb();
    mb_ev->tag = Xil_In32(MAILBOX_BASEADDR + MB_OFF_CORE1_TAG);
    return 0;
}
