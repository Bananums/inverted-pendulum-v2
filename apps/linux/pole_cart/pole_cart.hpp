#ifndef APPS_LINUX_POLE_CART_POLE_CART_HPP_
#define APPS_LINUX_POLE_CART_POLE_CART_HPP_

#include <cstdint>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

#include <iostream>

#include "apps/linux/config/connections.hpp"
#include "platform/linux/serial_port.hpp"
#include "platform/linux/can_socket.hpp"
#include "core/pendulum_encoder/amt21.hpp"
#include "core/odrive/odrive_can.hpp"
#include "core/machine/machine.hpp"

class PoleCart {

//using Clock = std::chrono::steady_clock;

public:
 enum class [[nodiscard]] Status {
    kOk,
    kError
 };

 PoleCart() = default;
 ~PoleCart() = default;

 Status Configure();
 Status WaitForReadings(); // Waits until both sensors have answered in the same try.
 Status RunOnce();

private:
  std::uint16_t pendulum_count_{};
  std::int32_t motor_count_{};
  odrive::Heartbeat heartbeat_{};  // the newest one, up to 20 ms old
  SerialPort port_{};
  CanSocket can_{};

  std::uint32_t timeout_count_{};
  std::uint32_t motor_timeout_count_{};
  std::uint32_t error_count_{};
  int cycles_since_print_{};

  static constexpr int kReadDeadlineMs = 3;
  static constexpr std::uint16_t kMaxFramesPerCycle{50};
  static constexpr uint16_t kMaxStartupTries{200};
  static constexpr int kPrintEvery = 200;          // good readings, once per second

};

#endif  // APPS_LINUX_POLE_CART_POLE_CART_HPP_
