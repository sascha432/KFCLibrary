/**
  Author: sascha_lammers@gmx.de
*/

#pragma once

#include <Arduino_compat.h>

// provides a timer based on millis that doesn't suffer from unsigned long overflow and doesn't use 64bit counters.
// it stores the start time and compares the elapsed time (unsigned difference) with the delay, which works across the
// millis() overflow. an end time compared with millis() missed the timeout when it was checked after the overflow

class MillisTimer {
public:
    static constexpr uint32_t kMaxDelay = 0x7fffffffU;

    MillisTimer();
    // max. kMaxDelay milliseconds (24.8 days), a longer delay is clamped
    MillisTimer(uint32_t delay);

    void set(uint32_t delay);
    int32_t get() const; // does not change the state, reached() or disable() must be called
    void disable();
    bool isActive() const; // does not change the state, reached() or disable() must be called
    bool reached(bool reset = false);
    void restart();

    // 0 if the timer is not active
    uint32_t getTimeLeft() const;

    // the delay of the last set(), also after the timer has been disabled
    uint32_t getDelay() const;

private:
    uint32_t _start;    // millis() of the last set()
    int32_t _delay;     // >= 0 active, < 0 inactive and ~_delay is the delay
};

static_assert(sizeof(MillisTimer) == sizeof(uint32_t) * 2, "something went wrong");

inline MillisTimer::MillisTimer() :
    _start(0),
    _delay(~0)
{
}

inline MillisTimer::MillisTimer(uint32_t delay) :
    _start(0),
    _delay(~0)
{
    set(delay);
}

inline bool MillisTimer::isActive() const
{
    return _delay >= 0;
}

inline uint32_t MillisTimer::getDelay() const
{
    return static_cast<uint32_t>(_delay >= 0 ? _delay : ~_delay);
}

inline void MillisTimer::disable()
{
    if (_delay >= 0) {
        _delay = ~_delay;
    }
}

inline void MillisTimer::set(uint32_t delay)
{
    _start = millis();
    _delay = static_cast<int32_t>(delay > kMaxDelay ? kMaxDelay : delay);
}

inline uint32_t MillisTimer::getTimeLeft() const
{
    if (_delay < 0) {
        return 0;
    }
    uint32_t elapsed = millis() - _start;
    uint32_t delay = static_cast<uint32_t>(_delay);
    if (elapsed < delay) {
        return delay - elapsed;
    }
    return 0;
}

inline int32_t MillisTimer::get() const
{
    if (_delay < 0) {
        return -1;
    }
    return static_cast<int32_t>(getTimeLeft());
}

inline bool MillisTimer::reached(bool reset)
{
    if (_delay >= 0 && millis() - _start >= static_cast<uint32_t>(_delay)) {
        if (reset) {
            set(static_cast<uint32_t>(_delay));
        }
        else {
            disable();
        }
        return true;
    }
    return false;
}

inline void MillisTimer::restart()
{
    set(getDelay());
}
