#pragma once

#include <Arduino.h>
#include <Bounce2.h>
#include <EEPROM.h>
#include <stdint.h>

#include "TimeRelease.h"

// These strings identify this firmware build in replies to OctoPrint queries.
constexpr char VERSION_INFO[] = "SIO_Arduino_General 1.0.11",
               COMPATIBILITY_INFO[] = "SIOPlugin 0.1.1",
               FLASH_SIZE[] = "NA";

// Custom protocol values follow Arduino's INPUT, OUTPUT, and INPUT_PULLUP IDs.
constexpr uint8_t LP_INPUT = 3, LP_INPUT_PULLUP = 4;

// Time settings use milliseconds; SI can change the report interval after startup.
constexpr uint32_t LONG_PRESS_DURATION_MS = 3000,
                   DEFAULT_REPORT_INTERVAL_MS = 3000,
                   MINIMUM_REPORT_INTERVAL_MS = 500,
                   STARTUP_DELAY_MS = 300,
                   INITIAL_REPORT_DELAY_MS = 100,
                   READY_REPORT_INTERVAL_MULTIPLIER = 3;
constexpr uint32_t SERIAL_BAUD_RATE = 115200;
// Bounce2 uses this short filter interval before the long-press timer starts.
constexpr uint8_t INPUT_DEBOUNCE_INTERVAL_MS = 5;
// This legacy array size is retained for the firmware's additional timer slots.
constexpr uint8_t IO_TIMER_COUNT = 9;

#ifdef __AVR_ATmega2560__
// Logical I/O points 0-18 map to these Mega digital and analog pins.
constexpr uint8_t IO_SIZE = 19;
constexpr uint8_t IO0_PIN = 3, IO1_PIN = 4, IO2_PIN = 5, IO3_PIN = 6,
                  IO4_PIN = 7, IO5_PIN = 8, IO6_PIN = 9, IO7_PIN = 10,
                  IO8_PIN = 11, IO9_PIN = 12, IO10_PIN = 13, IO11_PIN = A0,
                  IO12_PIN = A1, IO13_PIN = A2, IO14_PIN = A3, IO15_PIN = A4,
                  IO16_PIN = A5, IO17_PIN = A6, IO18_PIN = A7;
#elif __AVR_ATmega328P__
// Logical I/O points 0-17 map to Nano D2-D13 and A0-A5; D13 has the onboard LED.
constexpr uint8_t IO_SIZE = 18;
constexpr uint8_t IO0_PIN = 2, IO1_PIN = 3, IO2_PIN = 4, IO3_PIN = 5,
                  IO4_PIN = 6, IO5_PIN = 7, IO6_PIN = 8, IO7_PIN = 9,
                  IO8_PIN = 10, IO9_PIN = 11, IO10_PIN = 12, IO11_PIN = 13,
                  IO12_PIN = A0, IO13_PIN = A1, IO14_PIN = A2, IO15_PIN = A3,
                  IO16_PIN = A4, IO17_PIN = A5;
#else
#error "Unknown/unconfigured board"
#endif
