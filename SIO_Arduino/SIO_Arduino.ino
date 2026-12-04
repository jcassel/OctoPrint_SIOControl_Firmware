#include "src/functions.h"

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(STARTUP_DELAY_MS);
#ifdef INCLUDE_DEBUG
    debug_enabled = true;
#endif

    debugMsg(VERSION_INFO);

#ifdef INCLUDE_DEBUG
    debugMsg(F("< Types"));
#endif

    fetchIOConfig();
    configureIO();
    reportIoTypes();

#ifdef INCLUDE_DEBUG
    debugMsg(F("> Types"));
    debug_enabled = true;
#endif

    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        if (isLongPressInput(io_index)) {
            io_state[io_index] = longPressInactiveLevel(io_index);
            long_press_timing[io_index] = false;
        } else {
            io_state[io_index] = digitalRead(IO_PIN_MAP[io_index]);
        }
    }

    io_report_timer.set(INITIAL_REPORT_DELAY_MS);
    ready_for_commands_timer.set(report_interval_ms);
}

void loop() {
    checkSerial();
    if (!reporting_paused) {
        bool io_changed = checkIO();
        reportIO(io_changed);
        if (ready_for_commands_timer.check()) {
            Serial.println("RR");
            ready_for_commands_timer.set(
                report_interval_ms * READY_REPORT_INTERVAL_MULTIPLIER);
        }
    }
}
