// CAN message. Shared by the PC and the ESP32.
#ifndef CORE_CAN_CAN_FRAME_HPP_
#define CORE_CAN_CAN_FRAME_HPP_

#include <array>
#include <cstdint>

struct CanFrame {
    std::uint32_t id = 0;                // who sent it and what it contains
    std::uint8_t size = 0;               // number of data bytes used, 0 to 8
    std::array<std::uint8_t, 8> data{};
};

#endif  // CORE_CAN_CAN_FRAME_HPP_
