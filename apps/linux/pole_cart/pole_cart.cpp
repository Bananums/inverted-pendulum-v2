#include "apps/linux/pole_cart/pole_cart.hpp"


enum class [[nodiscard]] ReadStatus {
    kOk,
    kError, // general error
    kTimeout, // no reply in time
    kCorrupt   // the check bits were wrong
};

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

// Asks the pendulum encoder for its count. Returns nothing if there is no valid reply in time.
static ReadStatus ReadPendulum(SerialPort &port, std::uint16_t &count, const std::int32_t read_deadline_ms) {
    std::uint8_t reply[amt21::kReplySize];

    if (port.DiscardInput() != SerialStatus::kOk) {
        return ReadStatus::kError;
    }

    if (port.WriteByte(amt21::kPositionRequest) != SerialStatus::kOk) {
        return ReadStatus::kError;
    }

    const SerialStatus status = port.ReadExact(reply, amt21::kReplySize, read_deadline_ms);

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

// Empties the CAN queue and keeps the newest position and heartbeat. Gives kTimeout if there was no
// new position. The heartbeat only comes every 20 ms, so most cycles do not have one.
static ReadStatus ReadOdrive(CanSocket &can, std::int32_t &motor_count, odrive::Heartbeat &heartbeat,
                             int max_frames_per_cycle) {
    ReadStatus result = ReadStatus::kTimeout;  // until a position arrives
    bool error_seen = false;

    CanFrame frame;
    for (int i = 0; i < max_frames_per_cycle; ++i) {
        const CanSocket::CanStatus status = can.Read(frame, 0);  // 0: do not wait
        if (status == CanSocket::CanStatus::kTimeout) break;     // the queue is empty
        if (status != CanSocket::CanStatus::kOk) return ReadStatus::kError;

        if (odrive::DecodeEncoderCount(frame, config::kMotorNode, motor_count) == odrive::Status::kOk) {
            result = ReadStatus::kOk;
            continue;
        }

        // Keep an error, even if a later heartbeat in the same cycle has none.
        if (!error_seen &&
            odrive::DecodeHeartbeat(frame, config::kMotorNode, heartbeat) == odrive::Status::kOk) {
            error_seen = heartbeat.axis_error != 0 || heartbeat.part_error;
        }
    }
    return result;
}


PoleCart::Status PoleCart::Configure(){
    if (InitSerial(port_) != SerialStatus::kOk){
        return Status::kError;
    }

    if (can_.Open(config::kCanInterface) != CanSocket::CanStatus::kOk) {
        std::perror("Not able to open CAN");
        return Status::kError;
    }

    return Status::kOk;
}

PoleCart::Status PoleCart::WaitForReadings() {
    for (int i = 0; i < kMaxStartupTries; ++i) {
        const ReadStatus pendulum_status = ReadPendulum(port_, pendulum_count_, kReadDeadlineMs);
        const ReadStatus motor_status = ReadOdrive(can_, motor_count_, heartbeat_, kMaxFramesPerCycle);

        if (pendulum_status == ReadStatus::kError || motor_status == ReadStatus::kError) {
            std::perror("Lost contact while starting");
            return Status::kError;
        }
        if (pendulum_status == ReadStatus::kOk && motor_status == ReadStatus::kOk) {
            return Status::kOk;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::printf("No answer from the pendulum encoder or the ODrive\n");
    return Status::kError;
}

PoleCart::Status PoleCart::RunOnce() {
    ReadStatus pendulum_status = ReadPendulum(port_, pendulum_count_, kReadDeadlineMs);
    //std::cout << "Count is: " << pendulum_count_ << ". Count as angle: " << amt21::CountsToAngle(pendulum_count_, machine::kPendulumZero, -1) << std::endl;
        
    const ReadStatus motor_status = ReadOdrive(can_, motor_count_, heartbeat_, kMaxFramesPerCycle);


    if(pendulum_status == ReadStatus::kTimeout){
        timeout_count_+= 1;
    }

    if(motor_status == ReadStatus::kTimeout){
        motor_timeout_count_+= 1;
    }

    if (pendulum_status == ReadStatus::kError || motor_status == ReadStatus::kError){
        return Status::kError;
    }

    ++cycles_since_print_;
    if (cycles_since_print_ >= kPrintEvery) {
    cycles_since_print_ = 0;
    std::printf("pendulum: %u  motor: %d  state: %u  error: 0x%x  part error: %s  timeouts: %u / %u\n",
                pendulum_count_, motor_count_, heartbeat_.axis_state, heartbeat_.axis_error,
                heartbeat_.part_error ? "yes" : "no", timeout_count_, motor_timeout_count_);
    }

    return Status::kOk;
    
}
