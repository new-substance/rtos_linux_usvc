#include "defs.h"

static int
inet_pton4(const char *src, unsigned char *dst);

static int
inet_pton6(const char *src, unsigned char *dst);

int inet_pton(int af, const char *src, void *dst);

static char *
inet_ntop4(const unsigned char *src, char *dst, int size);

static char *
inet_ntop6(const unsigned char *src, char *dst, int size);

char *
inet_ntop(int af, const void *src, char *dst, int size);