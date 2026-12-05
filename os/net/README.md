# net

CraftOS's side of networking: plain HTTP. Everything below that (the network card, IPv4,
DNS and TCP) is in the kernel, in [`kernel/net`](../../kernel/net), and `sockets.c` reaches it
through system calls.

| File          | What it is |
| ------------- | --- |
| `sockets.c`   | The kernel's network calls: TCP connections, DNS, ping, DHCP and the settings |
| `http.c`      | URLs and the HTTP client (plain `http://` only) |
