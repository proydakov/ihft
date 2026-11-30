# ihft::network

This module contains network related code.

It is under development stage.

## Scope

The current network module and examples support IPv4 only:

- addresses are numeric IPv4 literals parsed with `inet_pton(AF_INET, ...)`;
- hostname resolution via `getaddrinfo()` is not used;
- IPv6 is not supported;
- multicast examples target IPv4 multicast (`224.0.0.0/4`);
- APIs and examples use `sockaddr_in`/`in_addr`, not `sockaddr_storage` or
  IPv6 address types.

Adding hostname or IPv6 support requires changing the address API and the
examples; it is outside the current scope.
