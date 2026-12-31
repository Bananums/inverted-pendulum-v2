#ifndef PLATFORM_LINUX_SIGNALS_HPP_
#define PLATFORM_LINUX_SIGNALS_HPP_

namespace signalhandler {

    bool RegisterSignals();
    bool KeepRunning();

} //namespace signalhandler

#endif //PLATFORM_LINUX_SIGNALS_HPP_
