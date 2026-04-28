#include <stdarg.h>
#include "xil_types.h"
#include "cmm_ocm.h"
#include "amp_service.h"
#include <stdio.h>
#include "xpseudo_asm_gcc.h"

static char global_log_buf[LOG_BUF_SIZE];

static int logbuf_write(struct amp_log_buf *log, const char *data, int len)
{
    u32 wr = log->wr_idx;
    u32 rd = log->rd_idx;

    u32 free_space = QUICK_MOD((rd - wr - 1 + LOG_BUF_SIZE), LOG_BUF_SIZE);

    if (len > (int)free_space)
        len = free_space;

    if (len == 0)
        return 0;

    u32 space_to_end = LOG_BUF_SIZE - wr;

    if ((u32)len <= space_to_end)
    {
        memcpy((char *)&log->buf[wr], data, len);
    }
    else
    {
        memcpy((char *)&log->buf[wr], data, space_to_end);
        memcpy((char *)&log->buf[0], data + space_to_end, len - space_to_end);
    }

    dmb();
    log->wr_idx = QUICK_MOD(wr + len, LOG_BUF_SIZE);
    return len;
}

int _amp_printf(const char *fmt, ...)
{
    va_list args;
    struct amp_log_buf *log = &ocm->log;
    int len;

    va_start(args, fmt);

    len = vsnprintf(global_log_buf, LOG_BUF_SIZE, fmt, args);
    if (len < 0)
    {
        va_end(args);
        return -1;
    }

    if (len >= LOG_BUF_SIZE)
        len = LOG_BUF_SIZE - 1;

    len = logbuf_write(log, global_log_buf, len);

    va_end(args);
    return len;
}
