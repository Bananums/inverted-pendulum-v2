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
#include "core/pendulum_encoder/amt21.hpp"
#include "core/machine/machine.hpp"

class PoleCart {

//using Clock = std::chrono::steady_clock;

public:
 enum class Status {
    kOk,
    kError
 };

 PoleCart() = default;
 ~PoleCart() = default;

 Status Configure();
 Status RunOnce();

private:
  std::uint16_t count_{};
  SerialPort port_{};
  std::uint32_t timeout_count_{};
  std::uint32_t error_count_{};
  int readings_since_print_{};

  //constexpr std::chrono::milliseconds kPeriod(5);  // 200 Hz
  static constexpr int kReadDeadlineMs = 3;
  static constexpr int kPrintEvery = 200;          // good readings, once per second

};

#endif  // APPS_LINUX_POLE_CART_POLE_CART_HPP_
