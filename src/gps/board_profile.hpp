#pragma once

// Board detection for the Cap LoRa-1262 GPS receiver UART.
//
// The CardputerQ launcher identifies the product from the first entry of the
// kernel devicetree `compatible` property. The GPS app uses the same rule so
// it picks the right receiver UART without guessing:
//   CardputerZero ("raspberrypi,0-compute-module"): /dev/ttyS0
//   CardputerQ    ("arduino,imola"):                /dev/ttyM5HUB0
// On CardputerQ the Cap's GPS TX/RX pins (Cap-Bus pins 1/2) land on the HAT
// UART, which the M5IO-HUB exposes as /dev/ttyM5HUB0; /dev/ttyS0 does not
// exist there.

#include <cstddef>
#include <string>
#include <string_view>

namespace cap_gps::board_profile {

// Devicetree `compatible` property exposed by the kernel for the running
// board; the first entry identifies the product.
inline constexpr char kCompatiblePath[]          = "/sys/firmware/devicetree/base/compatible";
inline constexpr char kCompatibleEnv[]           = "CAP_GPS_BOARD_COMPATIBLE";
inline constexpr char kCardputerZeroCompatible[] = "raspberrypi,0-compute-module";
inline constexpr char kCardputerQCompatible[]    = "arduino,imola";
inline constexpr char kCardputerZeroUart[]       = "/dev/ttyS0";
inline constexpr char kCardputerQUart[]          = "/dev/ttyM5HUB0";

enum class Board {
    UNKNOWN,
    CARDPUTER_ZERO,
    CARDPUTER_Q,
};

// The kernel exposes `compatible` as a NUL-separated list. Split it the same
// way the launcher does (NUL/newline/CR), sanitize control characters and trim
// whitespace, and return the first non-empty entry. Empty when unavailable.
inline std::string first_compatible_entry(std::string_view raw)
{
    const auto is_separator = [](char ch) { return ch == '\0' || ch == '\n' || ch == '\r'; };
    const auto is_control   = [](unsigned char byte) { return byte < 0x20 || byte == 0x7f; };
    const auto is_space     = [](unsigned char byte) {
        return byte == ' ' || byte == '\t' || byte == '\n' || byte == '\r' || byte == '\v' || byte == '\f';
    };
    std::size_t begin = 0;
    while (begin < raw.size()) {
        std::size_t end = begin;
        while (end < raw.size() && !is_separator(raw[end])) ++end;
        std::string segment;
        segment.reserve(end - begin);
        for (std::size_t i = begin; i < end; ++i) {
            const unsigned char byte = static_cast<unsigned char>(raw[i]);
            segment.push_back(is_control(byte) ? ' ' : raw[i]);
        }
        std::size_t first = 0;
        std::size_t last  = segment.size();
        while (first < last && is_space(static_cast<unsigned char>(segment[first]))) ++first;
        while (last > first && is_space(static_cast<unsigned char>(segment[last - 1]))) --last;
        if (last > first) return segment.substr(first, last - first);
        if (end >= raw.size()) break;
        begin = end + 1;
    }
    return {};
}

inline Board board_from_compatible(std::string_view first_compatible)
{
    if (first_compatible == kCardputerQCompatible) return Board::CARDPUTER_Q;
    if (first_compatible == kCardputerZeroCompatible) return Board::CARDPUTER_ZERO;
    return Board::UNKNOWN;
}

// Default GPS UART for the running board. When the compatible property is
// missing or unrecognised (host tests, containers), prefer /dev/ttyM5HUB0 only
// if it is the sole device present; otherwise keep the historical /dev/ttyS0.
inline const char* default_uart_device(std::string_view first_compatible, bool ttyS0_present, bool ttyM5HUB0_present)
{
    switch (board_from_compatible(first_compatible)) {
        case Board::CARDPUTER_Q: return kCardputerQUart;
        case Board::CARDPUTER_ZERO: return kCardputerZeroUart;
        case Board::UNKNOWN: break;
    }
    if (ttyM5HUB0_present && !ttyS0_present) return kCardputerQUart;
    return kCardputerZeroUart;
}

}  // namespace cap_gps::board_profile
