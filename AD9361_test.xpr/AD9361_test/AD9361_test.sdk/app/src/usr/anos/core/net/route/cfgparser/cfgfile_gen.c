/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2005, Andreas Tonnesen(andreto@olsr.org)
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

#include "olsrd_conf.h"
#include "../builddata.h"
#include "../ipcalc.h"
#include "../net_olsr.h"
#include "../common/autobuf.h"
#include "../egressTypes.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>

static int
if_appendf(struct autobuf *autobuf, bool comments, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static int
if_appendf(struct autobuf *autobuf, bool comments, const char *fmt, ...)
{
  int rv;
  va_list ap;
  char *first;

  if (!comments)
  {
    va_start(ap, fmt);
    first = va_arg(ap, char *);
    va_end(ap);
    if (*first)
    {
      return 0;
    }
  }

  va_start(ap, fmt);
  rv = abuf_vappendf(autobuf, fmt, ap);
  va_end(ap);
  return rv;
}

static void olsrd_write_if_autobuf(struct autobuf *out, struct if_config_options *cnfi, bool comments)
{
  struct ipaddr_str ipbuf;
  struct olsr_lq_mult *mult;

  abuf_puts(out, "{\n\r");
  if (comments)
    abuf_appendf(out,
                 "    # Interface Mode is used to prevent unnecessary\n\r"
                 "    # packet forwarding on switched ethernet interfaces\n\r"
                 "    # valid Modes are \"mesh\" and \"ether\"\n\r"
                 "    # (default is \"%s\")\n\r"
                 "    \n\r",
                 OLSR_IF_MODE[DEF_IF_MODE]);
  if_appendf(out, comments, "    %sMode \"%s\"\n\r",
             cnfi->mode == DEF_IF_MODE ? "# " : "",
             OLSR_IF_MODE[cnfi->mode]);
  if (comments)
    abuf_puts(out,
              "    \n\r"
              "    # IPv4 broadcast address for outgoing OLSR packets.\n\r"
              "    # One useful example would be 255.255.255.255\n\r"
              "    # The second useful value would be to\n\r"
              "    # specify the peer address of an ptp-tunnel.\n\r"
              "    # another name of this parameter is \"IPv4Multicast\"\n\r"
              "    # (default is 0.0.0.0, which triggers the usage of the\n\r"
              "    # interface broadcast IP)\n\r"
              "    \n\r");
  if_appendf(out, comments, "    %sIp4Broadcast      %s\n\r",
             cnfi->ipv4_multicast.v4.s_addr == 0 ? "# " : "",
             inet_ntop(AF_INET, &cnfi->ipv4_multicast, ipbuf.buf, sizeof(ipbuf)));
  if (comments)
    abuf_appendf(out,
                 "    \n\r"
                 "    # IPv6 multicast address\n\r"
                 "    # (default is %s, the manet-router linklocal multicast)\n\r"
                 "    \n\r",
                 inet_ntop(AF_INET6, &ipv6_def_multicast, ipbuf.buf, sizeof(ipbuf)));
  if_appendf(out, comments, "    %sIPv6Multicast %s\n\r",
             memcmp(&cnfi->ipv6_multicast, &ipv6_def_multicast, sizeof(ipv6_def_multicast)) == 0 ? "# " : "",
             inet_ntop(AF_INET6, &cnfi->ipv6_multicast, ipbuf.buf, sizeof(ipbuf)));
  if (comments)
    abuf_puts(out,
              "    \n\r"
              "    # IPv4 src address for outgoing OLSR packages\n\r"
              "    # (default is 0.0.0.0, which triggers usage of the interface IP)\n\r"
              "    \n\r");
  if_appendf(out, comments, "    %sIPv4Src %s\n\r",
             cnfi->ipv4_src.v4.s_addr == 0 ? "# " : "",
             inet_ntop(AF_INET, &cnfi->ipv4_src, ipbuf.buf, sizeof(ipbuf)));
  if (comments)
    abuf_puts(out,
              "    \n\r"
              "    # IPv6 src prefix. OLSRd will choose one of the interface IPs\n\r"
              "    # which matches the prefix of this parameter.\n\r"
              "    # (default is 0::/0, which triggers the usage\n\r"
              "    # of a not-linklocal interface IP)\n\r"
              "    \n\r");
  if_appendf(out, comments, "    %sIPv6Src %s\n\r",
             cnfi->ipv6_src.prefix_len == 0 ? "# " : "",
             inet_ntop(AF_INET6, &cnfi->ipv6_src, ipbuf.buf, sizeof(ipbuf)));
  if (comments)
    abuf_appendf(out,
                 "    \n\r"
                 "    # Emission intervals in seconds.\n\r"
                 "    # If not defined, Freifunk network defaults are used.\n\r"
                 "    # (defaults: Hello = %.1f/%.1f,  TC  = %.1f/%.1f,\n\r"
                 "    #            MID   = %.1f/%.1f, HNA = %.1f/%.1f)\n\r"
                 "    \n\r",
                 (double)HELLO_INTERVAL, (double)NEIGHB_HOLD_TIME,
                 (double)TC_INTERVAL, (double)TOP_HOLD_TIME,
                 (double)MID_INTERVAL, (double)MID_HOLD_TIME,
                 (double)HNA_INTERVAL, (double)HNA_HOLD_TIME);
  if_appendf(out, comments, "    %sHelloInterval       %3.1f\n\r",
             cnfi->hello_params.emission_interval == HELLO_INTERVAL ? "# " : "",
             (double)cnfi->hello_params.emission_interval);
  if_appendf(out, comments, "    %sHelloValidityTime   %3.1f\n\r",
             cnfi->hello_params.validity_time == NEIGHB_HOLD_TIME ? "# " : "",
             (double)cnfi->hello_params.validity_time);
  if_appendf(out, comments, "    %sTcInterval          %3.1f\n\r",
             cnfi->tc_params.emission_interval == TC_INTERVAL ? "# " : "",
             (double)cnfi->tc_params.emission_interval);
  if_appendf(out, comments, "    %sTcValidityTime      %3.1f\n\r",
             cnfi->tc_params.validity_time == TOP_HOLD_TIME ? "# " : "",
             (double)cnfi->tc_params.validity_time);
  if_appendf(out, comments, "    %sMidInterval         %3.1f\n\r",
             cnfi->mid_params.emission_interval == MID_INTERVAL ? "# " : "",
             (double)cnfi->mid_params.emission_interval);
  if_appendf(out, comments, "    %sMidValidityTime     %3.1f\n\r",
             cnfi->mid_params.validity_time == MID_HOLD_TIME ? "# " : "",
             (double)cnfi->mid_params.validity_time);
  if_appendf(out, comments, "    %sHnaInterval         %3.1f\n\r",
             cnfi->hna_params.emission_interval == HNA_INTERVAL ? "# " : "",
             (double)cnfi->hna_params.emission_interval);
  if_appendf(out, comments, "    %sHnaValidityTime     %3.1f\n\r",
             cnfi->hna_params.validity_time == HNA_HOLD_TIME ? "# " : "",
             (double)cnfi->hna_params.validity_time);
  if (comments)
    abuf_puts(out,
              "    \n\r"
              "    # When multiple links exist between hosts\n\r"
              "    # the weight of interface is used to determine\n\r"
              "    # the link to use. Normally the weight is\n\r"
              "    # automatically calculated by olsrd based\n\r"
              "    # on the characteristics of the interface,\n\r"
              "    # but here you can specify a fixed value.\n\r"
              "    # Olsrd will choose links with the lowest value.\n\r"
              "    # Note:\n\r"
              "    # Interface weight is used only when LinkQualityLevel is set to 0.\n\r"
              "    # For any other value of LinkQualityLevel, the interface ETX\n\r"
              "    # value is used instead.\n\r");
  if_appendf(out, comments, "    %sWeight %d\n\r",
             !cnfi->weight.fixed ? "# " : "",
             cnfi->weight.value);
  if (comments)
    abuf_puts(out,
              "    \n\r"
              "    # If a certain route should be preferred\n\r"
              "    # or ignored by the mesh, the Link Quality\n\r"
              "    # value of a node can be multiplied with a factor\n\r"
              "    # entered here. In the example the route\n\r"
              "    # using 192.168.0.1 would rather be ignored.\n\r"
              "    # A multiplier of 0.5 will result in a small\n\r"
              "    # (bad) LinkQuality value and a high (bad)\n\r"
              "    # ETX value.\n\r"
              "    # Note:\n\r"
              "    # Link quality multiplier is used only when\n\r"
              "    # LinkQualityLevel is greater than 0.\n\r"
              "    \n\r");
  mult = cnfi->lq_mult;

  if (mult == NULL)
  {
    if (comments)
      abuf_puts(out, "    # LinkQualityMult 192.168.0.1 0.5\n\r");
  }
  else
  {
    while (mult != NULL)
    {
      if_appendf(out, comments, "    LinkQualityMult    %s %0.2f\n\r",
                 olsr_ip_to_string(&ipbuf, &mult->addr),
                 (double)((float)(mult->value) / 65536.0f));
      mult = mult->next;
    }
  }
  abuf_puts(out, "}\n\r");
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
