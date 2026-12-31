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


PoleCart::Status PoleCart::Configure(){
    if (InitSerial(port_) != SerialStatus::kOk){
        return Status::kError;
    }

    return Status::kOk;
}

PoleCart::Status PoleCart::RunOnce() {
    ReadStatus read_status = ReadPendulum(port_, count_, kReadDeadlineMs);
    if(read_status == ReadStatus::kOk){
        ++readings_since_print_;
        if(readings_since_print_ >= kPrintEvery){
            readings_since_print_ = 0;
            std::cout << "Count is: " << count_ << ". Count as angle: " << amt21::CountsToAngle(count_, machine::kPendulumZero, -1) << std::endl;
        }
        return Status::kOk;
    }

    if(read_status == ReadStatus::kTimeout){
        timeout_count_+= 1;
        return Status::kOk;
    }

    return Status::kError;
    
}
