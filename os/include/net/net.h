#pragma once
#include <abi.h>
#include <ip.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * networking, from craftos's side. the network card and the whole ipv4 stack
 * under it (arp, dhcp, dns, icmp, udp and tcp) live in the kernel, since the
 * card's interrupts get handled there. craftos asks for what it needs through
 * system calls (os/net/sockets.c), and builds http on top of tcp
 * itself.
 *
 * net_info() is a fresh copy of the kernel's settings and counters (whether
 * there's a card, the address, and so on), and `net` is shorthand for it, so
 * net.ip reads the current address.
 */

const struct net_config *net_info(void);
#define net (*net_info())

/*
 * runs dhcp, waiting up to about four seconds. true once we've got an
 * address.
 */
bool net_dhcp(void);

/*
 * sends one ping, and gives back how long the round trip took in ticks, or an
 * error.
 */
int net_ping(uint32_t ip, uint16_t seq, uint32_t timeout_ticks);

/*
 * looks up a name (or just reads a dotted address) and puts the address in
 * ip. 0, or an error.
 */
int net_resolve(const char *name, uint32_t *ip);

/* for /proc/net. */
int net_describe(char *buf, int size);

/*
 * tcp, but only as a client. tcp_connect gives back a socket number, or an
 * error. tcp_write waits until the other side has said it got the data.
 * tcp_read copies out whatever has turned up so far: it gives back how many
 * bytes it copied, 0 if nothing's waiting yet, or NET_ERR_CLOSED once the
 * other side has hung up and everything has been read. tcp_close says goodbye
 * and frees the socket.
 */
int tcp_connect(uint32_t ip, uint16_t port, uint32_t timeout_ticks);
int tcp_write(int s, const void *data, int len);
int tcp_read(int s, void *buf, int max);
void tcp_close(int s);
