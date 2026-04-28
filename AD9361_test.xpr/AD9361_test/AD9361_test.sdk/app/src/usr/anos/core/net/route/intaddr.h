


#ifndef _sockaddrs_IN_DEFINED
#define _sockaddrs_IN_DEFINED

 #include <stdint.h>
 typedef unsigned char	u_char;
 typedef unsigned short	u_short;
 typedef unsigned int	u_int;
 typedef unsigned long u_long;

 typedef struct in_addr {
     union {
     struct { u_char  s_b1, s_b2, s_b3, s_b4; } S_un_b;
     struct { u_short s_w1, s_w2; } S_un_w;
     u_long S_addr;
     } S_un;
 } IN_ADDR, *PIN_ADDR, *LPIN_ADDR;

 #define s_addr	S_un.S_addr
 #define s_host	S_un.S_un_b.s_b2
 #define s_net	S_un.S_un_b.s_b1
 #define s_imp	S_un.S_un_w.s_w2
 #define s_impno	S_un.S_un_b.s_b4
 #define s_lh	S_un.S_un_b.s_b3

 typedef struct in6_addr {
     union {
     u_char Byte[6];
     u_short Word[8];
 //#ifdef __INSIDE_CYGWIN__
     // uint32_t __s6_addr32[4];
 //#endif
     } u;
 } IN6_ADDR, *PIN6_ADDR, *LPIN6_ADDR;

 #define in_addr6	in6_addr

 #define _S6_un		u
 #define _S6_u8		Byte
 #define s6_addr		_S6_un._S6_u8

 #define s6_bytes	u.Byte
 #define s6_words	u.Word


 struct sockaddrs {
 	u_short	sa_family;
 	char	sa_data[14];
 };

 struct sockaddrs_in {
 	short	sin_family;
 	u_short	sin_port;
 	struct in_addr	sin_addr;
 	char	sin_zero[8];
 };

 struct sockaddrs_in6 {
     short sin6_family;
     u_short sin6_port;
     u_long sin6_flowinfo;
     struct in6_addr sin6_addr;
 };

#endif

