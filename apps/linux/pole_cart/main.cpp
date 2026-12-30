// The control program for the PC. 200 times per second it reads the sensors and updates the state
// machine. The motor is not turned on yet. Stop with Ctrl+C.
//
// The cart position is 0 where the cart stands when the program starts.
//
// Usage: pole_cart

#include <chrono>
#include <thread>

#include "apps/linux/pole_cart/pole_cart.hpp"

int main() {
    PoleCart pole_cart;

    if (pole_cart.Configure() != PoleCart::Status::kOk){
        //TODO handle more errors
        return 1;
    }

    while (pole_cart.RunOnce() == PoleCart::Status::kOk){
        // 1. Read the sensors
        // 2. command = state_machine_.Update(time, readings);
        // 3. Send the command to the motor
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
