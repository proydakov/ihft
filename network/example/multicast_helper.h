#pragma once

#include "arg_helper.h"

#include <optional>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>

namespace ihft::network
{

inline std::optional<int> create_multicast_sender(const char* const source_iface)
{
    in_addr source_address{};
    bool const use_source = (source_iface != nullptr);

    if (use_source)
    {
        auto const parsed = parse_ipv4(source_iface);
        if (not parsed)
        {
            std::printf("invalid source interface: %s\n", source_iface);
            return std::nullopt;
        }
        source_address = *parsed;
    }

    //
    // create what looks like an ordinary UDP socket
    //
    const int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        std::perror("socket");
        return std::nullopt;
    }

    //
    // setup sender interface
    //
    // IP_MULTICAST_IF expects an interface address (struct in_addr), not the
    // ip_mreq used by IP_ADD_MEMBERSHIP. Only override the kernel's default
    // interface selection when the user explicitly provided an address.
    if (use_source)
    {
        if (setsockopt(fd, IPPROTO_IP, IP_MULTICAST_IF,
                &source_address, sizeof(source_address)) < 0)
        {
            std::perror("setsockopt");
            close(fd);
            return std::nullopt;
        }
    }

    return fd;
}

inline std::optional<int> create_multicast_listener(const char* const group, const unsigned short port, const char* const source_iface)
{
    auto const group_address = parse_ipv4(group);
    if (not group_address)
    {
        std::printf("invalid multicast group: %s\n", group);
        return std::nullopt;
    }

    if (not is_multicast_ipv4(*group_address))
    {
        std::printf("not a multicast group: %s\n", group);
        return std::nullopt;
    }

    in_addr source_address{};
    source_address.s_addr = htonl(INADDR_ANY);
    if (source_iface != nullptr)
    {
        auto const parsed = parse_ipv4(source_iface);
        if (not parsed)
        {
            std::printf("invalid source interface: %s\n", source_iface);
            return std::nullopt;
        }
        source_address = *parsed;
    }

    //
    // create what looks like an ordinary UDP socket
    //
    const int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        std::perror("socket");
        return std::nullopt;
    }

    //
    // allow multiple sockets to use the same PORT number
    //
    int const yes = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
    {
       std::perror("Reusing ADDR failed");
       close(fd);
       return std::nullopt;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes)) < 0)
    {
       std::perror("Reusing PORT failed");
       close(fd);
       return std::nullopt;
    }

    //
    // Bind to the wildcard address. The multicast group is selected below
    // with IP_ADD_MEMBERSHIP; binding to the group address is less portable.
    //
    struct sockaddr_in bind_address;
    std::memset(&bind_address, 0, sizeof(bind_address));
    bind_address.sin_family = AF_INET;
    bind_address.sin_addr.s_addr = htonl(INADDR_ANY);
    bind_address.sin_port = htons(port);

    if (bind(fd, (struct sockaddr*) &bind_address, sizeof(bind_address)) < 0)
    {
        std::perror("bind");
        close(fd);
        return std::nullopt;
    }

    //
    // use setsockopt() to request that the kernel join a multicast group
    //
    struct ip_mreq mreq;
    std::memset(&mreq, 0, sizeof(mreq));
    mreq.imr_multiaddr = *group_address;
    mreq.imr_interface = source_address;
    if (setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0)
    {
        std::perror("setsockopt");
        close(fd);
        return std::nullopt;
    }

    return fd;
}

} // namespace ihft::network
