#include <abi.h>
#include <ip.h>
#include <string.h>

/*
 * the bits of networking that are just text: writing an ip address out,
 * reading one back in, and what each network error means. the kernel and
 * craftos both need these, so they live here and get built into both.
 */

void net_format_ip(uint32_t ip, char *out)
{
    ksnprintf(out, 16, "%u.%u.%u.%u", ip >> 24, ip >> 16 & 0xFF, ip >> 8 & 0xFF, ip & 0xFF);
}

bool net_parse_ip(const char *s, uint32_t *ip)
{
    uint32_t value = 0;
    for (int part = 0; part < 4; part++) {
        if (*s < '0' || *s > '9')
            return false;
        uint32_t n = 0;
        while (*s >= '0' && *s <= '9')
            n = n * 10 + (uint32_t)(*s++ - '0');
        if (n > 255)
            return false;
        value = value << 8 | n;
        if (part < 3 && *s++ != '.')
            return false;
    }
    if (*s)
        return false;
    *ip = value;
    return true;
}

const char *net_error(int err)
{
    switch (err) {
    case NET_ERR_NO_CARD: return "no network card (start qemu with -nic user,model=rtl8139)";
    case NET_ERR_NO_ADDRESS: return "no network address yet (try dhcp)";
    case NET_ERR_TIMEOUT: return "timed out";
    case NET_ERR_NO_HOST: return "host not found";
    case NET_ERR_REFUSED: return "connection refused";
    case NET_ERR_RESET: return "connection reset";
    case NET_ERR_FULL: return "too many connections";
    case NET_ERR_CLOSED: return "connection closed";
    case NET_ERR_BAD_URL: return "bad address";
    case NET_ERR_NO_ROUTE: return "no route to host";
    }
    return "network error";
}
