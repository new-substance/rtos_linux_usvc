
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

#include "generate_msg.h"
#include "defs.h"
#include "olsr.h"
#include "build_msg.h"
#include "packet.h"

/*
 * Infomation repositiries
 */
#include "hna_set.h"
#include "mid_set.h"
#include "tc_set.h"
#include "mpr_selector_set.h"
#include "duplicate_set.h"
#include "neighbor_table.h"
#include "link_set.h"
#include "two_hop_neighbor_table.h"
#include "net_olsr.h"

static char pulsedata[] = {'\\', '|', '/', '-'};

#define PULSE_MAX 4
static uint8_t pulse_state = 0;

void generate_hello( anos_twtim_t *f_thisOlsrTimerd_ptr, void *p)
{
  struct hello_message hellopacket;
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  olsr_build_hello_packet(&hellopacket, ifn);

  if (queue_hello(&hellopacket, ifn))
    net_output(ifn);

  olsr_free_hello_packet(&hellopacket);
}

void test_80211_generate_hello( anos_twtim_t *f_thisOlsrTimerd_ptr, void *p)
{
  struct hello_message hellopacket;
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  olsr_build_hello_packet(&hellopacket, ifn);

  if (test_80211_queue_hello(&hellopacket, ifn))
    test_80211_net_output(ifn);

  olsr_free_hello_packet(&hellopacket);
}

void generate_tc(anos_twtim_t *f_thisOlsrTimerd_ptr, void *p)
{
  struct tc_message tcpacket;
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  olsr_build_tc_packet(&tcpacket);

  // 如果发送tc消息成功并且olsr接口转发时间已经是相对于现在的过去时间
  if (queue_tc(&tcpacket, ifn) && TIMED_OUT(ifn->fwdtimer))
  {
    // 重新设置olsr接口的转发时间
    set_buffer_timer(ifn);
  }
  //  if (queue_tc(&tcpacket, ifn)) {
  //    net_output(ifn);
  //  }
  olsr_free_tc_packet(&tcpacket);
}

void test_80211_generate_tc(anos_twtim_t *f_thisOlsrTimerd_ptr,void *p)
{
  struct tc_message tcpacket;
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  olsr_build_tc_packet(&tcpacket);

  if (test_80211_queue_tc(&tcpacket, ifn) && TIMED_OUT(ifn->fwdtimer))
  {
    set_buffer_timer(ifn);
  }
  //  if (queue_tc(&tcpacket, ifn)) {
  //    net_output(ifn);
  //  }
  olsr_free_tc_packet(&tcpacket);
}

void generate_mid(anos_twtim_t *f_thisOlsrTimerd_ptr, void *p)
{
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  if (queue_mid(ifn) && TIMED_OUT(ifn->fwdtimer))
  {
    set_buffer_timer(ifn);
  }
}

void generate_hna( anos_twtim_t *f_thisOlsrTimerd_ptr, void *p)
{
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  if (queue_hna(ifn) && TIMED_OUT(ifn->fwdtimer))
  {
    set_buffer_timer(ifn);
  }
}

void test_80211_generate_hna( anos_twtim_t *f_thisOlsrTimerd_ptr,void *p)
{
  struct interface_olsr *ifn = (struct interface_olsr *)p;

  if (test_80211_queue_hna(ifn) && TIMED_OUT(ifn->fwdtimer))
  {
    set_buffer_timer(ifn);
  }
}

void generate_stdout_pulse(void *foo __attribute__((unused)))
{
  if (olsr_cnf->debug_level == 0)
    return;

  pulse_state = pulse_state == 3 ? 0 : pulse_state + 1;

  xil_printf("%c\r", pulsedata[pulse_state]);
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
