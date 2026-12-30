#include "gps/board_profile.hpp"

#include <cstdio>
#include <cstring>
#include <string_view>

namespace {

#define CHECK(condition)                                                                         \
    do {                                                                                         \
        if (!(condition)) {                                                                      \
            std::fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                            \
        }                                                                                        \
    } while (false)

}  // namespace

int main()
{
    using namespace cap_gps::board_profile;

    // The launcher-style compatible parser: NUL-separated list, first non-empty
    // entry, control characters sanitized and whitespace trimmed.
    const std::string_view q_compatible{"arduino,imola\0qcom,qrb2210\0qcom,qcm2290", 40};
    CHECK(first_compatible_entry(q_compatible) == "arduino,imola");
    CHECK(first_compatible_entry("raspberrypi,0-compute-module\n") == "raspberrypi,0-compute-module");
    CHECK(first_compatible_entry(std::string_view("\0\n\r  arduino,imola  \0qcom,qrb2210", 30)) == "arduino,imola");
    CHECK(first_compatible_entry("") == "");

    CHECK(board_from_compatible("arduino,imola") == Board::CARDPUTER_Q);
    CHECK(board_from_compatible("raspberrypi,0-compute-module") == Board::CARDPUTER_ZERO);
    CHECK(board_from_compatible("something,else") == Board::UNKNOWN);

    // CardputerQ's Cap GPS TX/RX lands on the M5IO-HUB HAT UART.
    CHECK(std::strcmp(default_uart_device("arduino,imola", false, false), "/dev/ttyM5HUB0") == 0);
    CHECK(std::strcmp(default_uart_device("raspberrypi,0-compute-module", true, true), "/dev/ttyS0") == 0);
    // Missing/unknown compatible: probe which UART actually exists.
    CHECK(std::strcmp(default_uart_device("", false, true), "/dev/ttyM5HUB0") == 0);
    CHECK(std::strcmp(default_uart_device("unknown", true, true), "/dev/ttyS0") == 0);
    CHECK(std::strcmp(default_uart_device("unknown", false, false), "/dev/ttyS0") == 0);
    return 0;
}
