#pragma once

#include <Arduino.h>
#include <stdint.h>

// Shared units and defaults keep the timer's public values explicitly 32-bit.
constexpr uint32_t DEFAULT_TIMER_DELAY_MS = 30000,
                   MILLISECONDS_PER_SECOND = 1000;

// A one-shot millisecond timer used for periodic status and readiness reports.
class TimeRelease {
public:
    TimeRelease();
    void setMaxDelay(uint32_t delay_ms);
    void set();
    void clear();
    void set(uint32_t delay_ms);
    bool check();
    bool isRunning();
    uint32_t timeLeft();

private:
    uint32_t max_delay_ms;  // Configured delay before the one-shot timer expires.
    uint32_t last_set_ms;   // millis() value recorded when the timer was started.
    uint32_t ms_left;       // Elapsed milliseconds from the latest check.
    bool is_running;        // Prevents an expired timer from firing repeatedly.
};

inline TimeRelease::TimeRelease()
    : max_delay_ms(DEFAULT_TIMER_DELAY_MS), last_set_ms(0), ms_left(0),
      is_running(false) {}

inline void TimeRelease::setMaxDelay(uint32_t delay_ms) {
    max_delay_ms = delay_ms;
    set();
}

inline void TimeRelease::set(uint32_t delay_ms) {
    setMaxDelay(delay_ms);
    set();
}

inline void TimeRelease::set() {
    last_set_ms = millis();
    is_running = true;
}

inline void TimeRelease::clear() {
    last_set_ms = 0;
    is_running = false;
}

inline bool TimeRelease::isRunning() { return is_running; }

inline uint32_t TimeRelease::timeLeft() {
    return is_running ? (max_delay_ms - ms_left) / MILLISECONDS_PER_SECOND : 0;
}

inline bool TimeRelease::check() {
    if (!is_running) return false;

    uint32_t now_ms = millis();
    ms_left = now_ms - last_set_ms;
    if (ms_left > max_delay_ms) {
        last_set_ms = now_ms;
        is_running = false;
        return true;
    }

    return false;
}
