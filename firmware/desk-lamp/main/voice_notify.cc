#include "voice_notify.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstring>
#include <mutex>
#include <esp_timer.h>
#include <lwip/sockets.h>

namespace {
std::mutex lock;
sockaddr_in peer{};
int udp = -1;
int64_t expires = 0;
std::array<char, 16> cookie;
}

void RegisterVoiceListener(httpd_req_t* request) {
    // Only the authenticated HTTP peer can ask for a hint at its own IP.
    char header[32];
    if (httpd_req_get_hdr_value_str(request, "X-Mr-Li-Voice-Notify", header, sizeof(header)) != ESP_OK) return;
    const auto sep = std::strchr(header, '/');
    if (!sep || std::strlen(sep + 1) != cookie.size()) return;
    unsigned port = 0;
    const auto parsed = std::from_chars(header, sep, port);
    if (parsed.ec != std::errc{} || parsed.ptr != sep || port < 1024 || port > 65535) return;
    sockaddr_storage address{};
    socklen_t size = sizeof(address);
    if (getpeername(httpd_req_to_sockfd(request), reinterpret_cast<sockaddr*>(&address), &size)) return;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    if (address.ss_family == AF_INET) {
        dest.sin_addr = reinterpret_cast<const sockaddr_in*>(&address)->sin_addr;
#if CONFIG_LWIP_IPV6
    } else if (address.ss_family == AF_INET6) {
        const auto& ipv6 = reinterpret_cast<const sockaddr_in6*>(&address)->sin6_addr;
        if (!IN6_IS_ADDR_V4MAPPED(&ipv6)) return;
        std::memcpy(&dest.sin_addr, &ipv6.s6_addr[12], sizeof(dest.sin_addr));
#endif
    } else {
        return;
    }
    dest.sin_port = htons(port);
    std::lock_guard guard(lock);
    if (udp < 0) udp = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (udp < 0) return;
    peer = dest;
    std::copy_n(sep + 1, cookie.size(), cookie.begin());
    expires = esp_timer_get_time() + 15'000'000;
}

void NotifyVoiceListener() {
    std::lock_guard guard(lock);
    if (udp >= 0 && esp_timer_get_time() < expires)
        sendto(udp, cookie.data(), cookie.size(), MSG_DONTWAIT,
               reinterpret_cast<const sockaddr*>(&peer), sizeof(peer));
}
