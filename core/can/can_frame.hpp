// CAN message. Shared by the PC and the ESP32.
#pragma once

#include <array>
#include <cstdint>

struct CanFrame {
    std::uint32_t id = 0;                // who sent it and what it contains
    std::uint8_t size = 0;               // number of data bytes used, 0 to 8
    std::array<std::uint8_t, 8> data{};
};
