// The control program for the PC. 200 times per second it reads the sensors and updates the state
// machine. The motor is not turned on yet. Stop with Ctrl+C.
//
// The cart position is 0 where the cart stands when the program starts.
//
// Usage: pole_cart

#include <chrono>
#include <cstdint>
#include <thread>

#include "platform/linux/signals.hpp"
#include "apps/linux/pole_cart/pole_cart.hpp"
#include "apps/linux/pole_cart/loop_stats.hpp"

constexpr std::chrono::milliseconds kPeriod(5);  // 200 Hz
constexpr std::uint32_t kPrintEvery = 200;       // cycles, once per second

static double ToMs(const std::chrono::duration<double, std::milli>& duration){
  return duration.count();
}

int main() {
    if(!signalhandler::RegisterSignals()){
        return EXIT_FAILURE;
    }

    PoleCart pole_cart;
    LoopStats loop_stats;

    if (pole_cart.Configure() != PoleCart::Status::kOk){
        //TODO handle more errors
        return 1;
    }

    if(pole_cart.WaitForReadings() != PoleCart::Status::kOk){
        std::cout << "Failed to get initial readings" << std::endl;
        return 1;
    }

    // WaitForReadings has just emptied the CAN queue, so give new messages time to arrive.
    //
    // WaitForReadings done     first RunOnce        second RunOnce
    //         |------- 5 ms ---------|------- 5 ms --------|
    //        now              now + kPeriod        now + 2 x kPeriod
    std::chrono::time_point next_cycle = std::chrono::steady_clock::now() + kPeriod;
    std::this_thread::sleep_until(next_cycle);

    int exit_code = EXIT_SUCCESS;

    while (signalhandler::KeepRunning()){
        const std::chrono::time_point start = std::chrono::steady_clock::now();

        if(pole_cart.RunOnce() != PoleCart::Status::kOk) {
            // RunOnce does the following (will do atm)
            // 1. Read the sensors
            // 2. command = state_machine_.Update(time, readings);
            // 3. Send the command to the motor
            std::cout << "Stopping because of an error" << std::endl;
            exit_code = EXIT_FAILURE;
            break;
        }

        const std::chrono::time_point end = std::chrono::steady_clock::now();

        const std::chrono::duration work = end - start;
        const std::chrono::duration late = start - next_cycle;
        
        loop_stats.Add(ToMs(late), ToMs(work));

        next_cycle += kPeriod;

        if(end > next_cycle) {
            loop_stats.AddOverrun();
            next_cycle = end; //// start again from here, do not rush to catch up
        }

        if(loop_stats.Cycles() % kPrintEvery == 0) {
            loop_stats.Print();
        }

        std::this_thread::sleep_until(next_cycle);
    }

    std::cout << "Shutting down..." << std::endl;
    //TODO do shutdown/close down
    loop_stats.Print();
    return exit_code;
}
