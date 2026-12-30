// The control program for the PC. 200 times per second it reads the sensors and updates the state
// machine. The motor is not turned on yet. Stop with Ctrl+C.
//
// The cart position is 0 where the cart stands when the program starts.
//
// Usage: pole_cart

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

#include <iostream>

#include "apps/linux/config/connections.hpp"
#include "platform/linux/serial_port.hpp"
#include "core/pendulum_encoder/amt21.hpp"

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds kPeriod(5);  // 200 Hz
constexpr int kReadDeadlineMs = 3;
constexpr int kPrintEvery = 20;           // cycles, ten times per second

enum class [[nodiscard]] ReadStatus {
    kOk,
    kError, // general error
    kTimeout, // no reply in time
    kCorrupt   // the check bits were wrong
};

// Asks the pendulum encoder for its count. Returns nothing if there is no valid reply in time.
static ReadStatus ReadPendulum(SerialPort &port, std::uint16_t &count) {
    std::uint8_t reply[amt21::kReplySize];

    if (port.DiscardInput() != SerialStatus::kOk) {
        return ReadStatus::kError;
    }

    if (port.WriteByte(amt21::kPositionRequest) != SerialStatus::kOk) {
        return ReadStatus::kError;
    }

    const SerialStatus status = port.ReadExact(reply, amt21::kReplySize, kReadDeadlineMs);

    if (status == SerialStatus::kTimeout){ 
        return ReadStatus::kTimeout;
    }

    if (status != SerialStatus::kOk){
        return ReadStatus::kError;
    }

    if (amt21::Decode(reply[0], reply[1], count) != amt21::Status::kOk) {
        return ReadStatus::kCorrupt;
    }

    return ReadStatus::kOk;
}

//Open and configure serial port
static SerialStatus InitSerial(SerialPort &port){    
    const SerialStatus status = port.Open(config::kEncoderPort);
    if(status != SerialStatus::kOk){
         std::perror("Not able to open the encoder");
        return status;
    }

    if(port.SetLowLatency() != SerialStatus::kOk){
      std::cout << "Warning: failed to enable low latency mode" << std::endl;
    }

    return SerialStatus::kOk;
}


int main() {
    std::uint16_t pendulum_count{};

    SerialPort port;
    if(InitSerial(port) != SerialStatus::kOk){
        return 1;
    }

    const ReadStatus status = ReadPendulum(port, pendulum_count);
    if(status == ReadStatus::kOk){
        std::cout << "count: " << pendulum_count << std::endl;
    }

    return 0;
}
