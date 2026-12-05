#pragma once
#include <stdbool.h>
#include <stdint.h>

/*
 * ip addresses are kept as plain numbers with the first byte at the top, so
 * 10.0.2.15 is 0x0a00020f.
 */
#define IP(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))

/* like "10.0.2.15" (out needs room for 16 characters) */
void net_format_ip(uint32_t ip, char *out);
bool net_parse_ip(const char *s, uint32_t *ip);

/* what one of the NET_ERR_ codes (in abi.h) means, in words. */
const char *net_error(int err);
