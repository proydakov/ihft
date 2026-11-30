#pragma once

#include <charconv>
#include <cstddef>
#include <cstring>
#include <optional>
#include <system_error>

#include <arpa/inet.h>
#include <netinet/in.h>

namespace ihft::network
{

inline std::optional<unsigned short> parse_port(char const* text) noexcept
{
    if (text == nullptr)
    {
        return std::nullopt;
    }

    std::size_t const size = std::strlen(text);

    unsigned int value{};
    auto const [end, ec] = std::from_chars(text, text + size, value);
    if (ec != std::errc() || end != text + size || value == 0 || value > 65535u)
    {
        return std::nullopt;
    }

    return static_cast<unsigned short>(value);
}

// The network module is IPv4-only by design: this parser intentionally does
// not resolve hostnames or handle IPv6 addresses.
inline std::optional<in_addr> parse_ipv4(char const* text) noexcept
{
    if (text == nullptr)
    {
        return std::nullopt;
    }

    in_addr addr{};
    if (::inet_pton(AF_INET, text, &addr) != 1)
    {
        return std::nullopt;
    }

    return addr;
}

inline bool is_multicast_ipv4(in_addr const& address) noexcept
{
    return (ntohl(address.s_addr) & 0xF0000000u) == 0xE0000000u;
}

inline char const* format_ipv4(in_addr const& address, char (&buffer)[INET_ADDRSTRLEN]) noexcept
{
    return ::inet_ntop(AF_INET, &address, buffer, sizeof(buffer)) ? buffer : "?";
}

} // namespace ihft::network
