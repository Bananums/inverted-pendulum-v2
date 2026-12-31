#ifndef APPS_LINUX_POLE_CART_LOOP_STATS_HPP_
#define APPS_LINUX_POLE_CART_LOOP_STATS_HPP_

#include <cstdint>
#include <iostream>

class LoopStats {

//    Number - Question - If it's high
// late - Did Linux wake us on time? - The PC is busy
// work - How long did RunOnce take? - The code or the encoder is slow
// overrun - Was end past the next planned start? - This is the missed 5 ms target

public:
    void Add(double late_ms, double work_ms){
       cycles_+=1;

       late_sum_ms_+=late_ms;
       work_sum_ms_+=work_ms;

       if(late_ms > late_max_ms_){
          late_max_ms_ = late_ms;
       }

       if(work_ms > work_max_ms_){
        work_max_ms_ = work_ms;
       }
    }

    void AddOverrun(){
        overruns_+=1;
    }

    std::uint32_t Cycles() const { return cycles_; }

    // The numbers are since the program started. Call Add() at least once first.
    void Print() const {
        std::cout << "cycles: " << cycles_
                  << " - work avg: " << work_sum_ms_ / cycles_ << " ms, max: " << work_max_ms_
                  << " ms - late avg: " << late_sum_ms_ / cycles_ << " ms, max: " << late_max_ms_
                  << " ms - overruns: " << overruns_ << std::endl;
    }

private:
    std::uint32_t cycles_{0};
    std::uint32_t overruns_{0};
    double late_sum_ms_{0};
    double late_max_ms_{0};
    double work_sum_ms_{0};  //Total working time
    double work_max_ms_{0};  //Longest working time
};

#endif  // APPS_LINUX_POLE_CART_LOOP_STATS_HPP_