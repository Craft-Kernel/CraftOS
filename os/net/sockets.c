#include <net.h>
#include <sys.h>

/*
 * the network, through the kernel. every one of these is just a system call:
 * the kernel does the real work (and the waiting), and hands back the answer.
 */

const struct net_config *net_info(void)
{
    static struct net_config copy;
    syscall1(SYS_NET_INFO, (uint32_t)&copy);
    return &copy;
}

bool net_dhcp(void)
{
    return syscall0(SYS_NET_DHCP);
}

int net_ping(uint32_t ip, uint16_t seq, uint32_t timeout_ticks)
{
    return syscall3(SYS_NET_PING, ip, seq, timeout_ticks);
}

int net_resolve(const char *name, uint32_t *ip)
{
    return syscall2(SYS_NET_RESOLVE, (uint32_t)name, (uint32_t)ip);
}

int net_describe(char *buf, int size)
{
    return syscall2(SYS_NET_DESCRIBE, (uint32_t)buf, size);
}

int tcp_connect(uint32_t ip, uint16_t port, uint32_t timeout_ticks)
{
    return syscall3(SYS_TCP_CONNECT, ip, port, timeout_ticks);
}

int tcp_write(int s, const void *data, int len)
{
    return syscall3(SYS_TCP_WRITE, s, (uint32_t)data, len);
}

int tcp_read(int s, void *buf, int max)
{
    return syscall3(SYS_TCP_READ, s, (uint32_t)buf, max);
}

void tcp_close(int s)
{
    syscall1(SYS_TCP_CLOSE, s);
}
