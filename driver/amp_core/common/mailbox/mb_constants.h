#ifndef MB_CONSTANTS_H
#define MB_CONSTANTS_H

////////////////////////////////
// MAILBOX IRQ NUMBER           //
////////////////////////////////
/* linux上是从SPI IRQ0开始算，第一个SPI的IRQ �?2*/
#define MB_IRQ_CORE0 (56 + 32)
#define MB_IRQ_CORE1 (57 + 32)

////////////////////////////////
// MAILBOX REGs           //
////////////////////////////////
#define MAILBOX_BASEADDR XPAR_H_Z7_CTRL_MATRIX_TESTMAILBOX_0_S00_AXI_BASEADDR
#define MB_OFF_CORE0_VAL_L (0x00)
#define MB_OFF_CORE0_VAL_H (0x04)
#define MB_OFF_CORE0_TAG (0x08)
#define MB_OFF_CORE0_STATUS (0x0C)
#define MB_OFF_CORE1_TAG (0x18)
#define MB_OFF_CORE1_VAL_L (0x10)
#define MB_OFF_CORE1_VAL_H (0x14)
#define MB_OFF_CORE1_STATUS (0x1C)

////////////////////////////////
// event definetion           //
////////////////////////////////
enum
{
    MB_EVENT_NONE = 0,
    MB_EVENT_TEST,
    MB_EVENT_PKT_READY,  /* CORE1 -> CORE0: C0_net_ring 有数�?*/
    MB_EVENT_TX_READY,   /* CORE0 -> CORE1: C1_net_ring 有数�?*/

    MB_EVENT_AMP_FREE,
    MB_EVENT_MAX
};

#endif
