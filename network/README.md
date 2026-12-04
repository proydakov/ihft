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

## Examples

- [UDP echo server](example/udp_echo_server.cpp)
- [UDP RTT client](example/udp_rtt_client.cpp)
- [Multicast hello sender](example/multicast_hello_sender.cpp)
- [Multicast RTT sender](example/multicast_rtt_sender.cpp)
- [Multicast RTT listener](example/multicast_rtt_listener.cpp)
- [Multicast trace listener](example/multicast_trace_listener.cpp)

The examples are standalone demonstrations, not a reusable production networking layer.
They use blocking sockets, do not add message framing or retransmission, and generally run until an error or process signal.
Multicast also requires network/interface support and may require permissions or routing configuration.

## Shared helpers

- [udp_helper.h](example/udp_helper.h) - create and bind UDP client/server sockets;
- [multicast_helper.h](example/multicast_helper.h) - join a multicast group and configure the sender interface;
- [arg_helper.h](example/arg_helper.h) - parse ports, IPv4 literals and format addresses.
