# net

The network stack, from the network card's frames up to TCP. It lives in the kernel because
frames arrive on the card's interrupt and get handled right there. CraftOS uses it through
system calls, and builds HTTP on top (see [`os/net`](../../os/net)).

| File    | What it is |
| ------- | --- |
| `net.c` | Ethernet, ARP, IPv4, ICMP (ping), UDP, DHCP and DNS |
| `tcp.c` | TCP connections (the client side) |
