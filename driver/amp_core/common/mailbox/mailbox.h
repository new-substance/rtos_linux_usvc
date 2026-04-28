#ifndef MAILBOX_H
#define MAILBOX_H
#include "platform.h"

struct mailbox_event
{
    u32 tag;
    u32 val_l;
    u32 val_h;
};

#ifndef __KERNEL__
int mailbox_push(struct mailbox_event *mb_ev);
int mailbox_pop(struct mailbox_event *mb_ev);
int is_mailbox_full(void);
int is_mailbox_empty(void);
#endif

#endif // MAILBOX_H
