
/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org)
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in
 *   the documentation and/or other materials provided with the
 *   distribution.
 * * Neither the name of olsr.org, olsrd nor the names of its
 *   contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * Visit http://www.olsr.org for more information.
 *
 * If you find this software useful feel free to make a donation
 * to the project. For more information see the website or contact
 * the copyright holders.
 *
 */

#ifndef _OLSR_DEFS
#define _OLSR_DEFS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
// include <time.h>

#include "olsr_protocol.h"
#include "olsr_cfg.h"
// #include "olsr_time.h"
#include "anosnetdev.h"

#ifndef OLSRD_GLOBAL_CONF_FILE
#define OLSRD_CONF_FILE_NAME "olsrd.conf"
#define OLSRD_GLOBAL_CONF_FILE "/etc/olsrd/" OLSRD_CONF_FILE_NAME
#endif /* OLSRD_GLOBAL_CONF_FILE */

#define MAXMESSAGESIZE 1500 /* max broadcast size */
#define UDP_IPV4_HDRSIZE 28
#define UDP_IPV6_HDRSIZE 62

#define size_t unsigned long long

/* Debug helper macro */
#ifdef DEBUG
#define olsr_debug(lvl, format, args...)                                \
	do                                                                  \
	{                                                                   \
		OLSR_PRINTF(lvl, "%s (%s:%d): ", __func__, __FILE__, __LINE__); \
		OLSR_PRINTF(lvl, (format), ##args);                             \
	} while (0)
#endif /* DEBUG */

extern FILE *debug_handle;

#ifdef NODEBUG
#define OLSR_PRINTF(lvl, format, args...) \
	do                                    \
	{                                     \
	} while (0)
#else /* NODEBUG */
#define OLSR_PRINTF(lvl, format, args...)                     \
	do                                                        \
	{                                                         \
		if ((olsr_cnf->debug_level >= (lvl)) && debug_handle) \
			printf(debug_handle, (format), ##args);           \
	} while (0)
#endif /* NODEBUG */

/*
 * Provides a timestamp s1 milliseconds in the future according
 * to system ticks returned by times(2)
 */
// 绝对时间,基于当前的时间,距离s1后,未来的绝对时间
#define GET_TIMESTAMP(s1) anos_olsr_getTimestamp(s1)

/* Compute the time in milliseconds when a timestamp will expire. */
// 根据传入的s1时间,返回s1与当前时间的差值
#define TIME_DUE(s1) anos_olsr_getTimeDue(s1)

/* Returns TRUE if a timestamp is expired */
// 判断一个时间戳 s1 是否已经超时,基于当前时间 g_olsrNowTime,若超时返回真
#define TIMED_OUT(s1) anos_olsr_isTimedOut(s1)

#ifndef ARRAYSIZE
#define ARRAYSIZE(x) (sizeof(x) / sizeof(*(x)))
#endif /* ARRAYSIZE */
#ifndef MAX
#define MAX(x, y) ((x) > (y) ? (x) : (y))
#endif /* MAX */
#ifndef MIN
#define MIN(x, y) ((x) < (y) ? (x) : (y))
#endif /* MIN */

#define INLINE inline __attribute__((always_inline))

/*
 * On ARM, the compiler spits out additional warnings if called
 * with -Wcast-align if you cast e.g. char* -> int*. While this
 * is fine, most of that warnings are un-critical. Also the ARM
 * CPU will throw BUS_ERROR if alignment does not fit. For this,
 * we add an additional cast to (void *) to prevent the warning.
 */
#define ARM_NOWARN_ALIGN(x) ((void *)(x))
#define CONST_ARM_NOWARN_ALIGN(x) ((const void *)(x))

/*
 * A somewhat safe version of strncpy and strncat. Note, that
 * BSD/Solaris strlcpy()/strlcat() differ in implementation, while
 * the BSD compiler prints out a warning if you use plain strcpy().
 */

static INLINE char *
strscpy(char *dest, const char *src, size_t size)
{
	register size_t l = 0;
#if !defined(NODEBUG) && defined(DEBUG)
	if (NULL == dest)
		fprintf(stderr, "Warning: dest is NULL in strscpy!\n\r");
	if (NULL == src)
		fprintf(stderr, "Warning: src is NULL in strscpy!\n\r");
#endif /* !defined(NODEBUG) && defined(DEBUG) */
	if (!dest || !src)
	{
		return NULL;
	}

	/* src does not need to be null terminated */
	if (0 < size--)
		while (l < size && 0 != src[l])
			l++;
	dest[l] = 0;

	return strncpy(dest, src, l);
}

static INLINE char *
strscat(char *dest, const char *src, size_t size)
{
	register size_t l = strlen(dest);
	return strscpy(dest + l, src, size > l ? size - l : 0);
}

/*
 * Queueing macros
 */

/* First "argument" is NOT a pointer! */

#define QUEUE_ELEM(pre, new)      \
	do                            \
	{                             \
		(pre).next->prev = (new); \
		(new)->next = (pre).next; \
		(new)->prev = &(pre);     \
		(pre).next = (new);       \
	} while (0)

#define DEQUEUE_ELEM(elem)                 \
	do                                     \
	{                                      \
		(elem)->prev->next = (elem)->next; \
		(elem)->next->prev = (elem)->prev; \
	} while (0)

#define CLOSE(fd)  \
	do             \
	{              \
		close(fd); \
		(fd) = -1; \
	} while (0)

/*
 * Global olsrd configuragtion
 */
extern struct olsrd_config *olsr_cnf;

/* Timer data */
extern uint32_t g_olsrNowTime; /* current idea of times(2) reported uptime */
extern struct olsr_cookie_info *def_timer_ci;

#if defined _WIN32
extern bool olsr_win32_end_request;
extern bool olsr_win32_end_flag;
#endif /* defined _WIN32 */

#endif /* _OLSR_DEFS */

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
