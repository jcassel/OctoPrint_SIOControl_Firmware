#pragma once

#include "defines.h"

#ifdef __AVR_ATmega2560__
// Default modes provide EEPROM fallback; the pin map binds each logical index to hardware.
constexpr uint8_t DEFAULT_IO_TYPE[IO_SIZE]{
    OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT,
    OUTPUT, OUTPUT, INPUT,  INPUT,  INPUT,  INPUT,  INPUT,  INPUT,  INPUT,
    INPUT},
    IO_PIN_MAP[IO_SIZE]{
        IO0_PIN,  IO1_PIN,  IO2_PIN,  IO3_PIN,  IO4_PIN,  IO5_PIN,  IO6_PIN,
        IO7_PIN,  IO8_PIN,  IO9_PIN,  IO10_PIN, IO11_PIN, IO12_PIN, IO13_PIN,
        IO14_PIN, IO15_PIN, IO16_PIN, IO17_PIN, IO18_PIN};
// Current modes may be updated by CIO and persisted with SIO.
uint8_t io_type[IO_SIZE]{OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT,
                         OUTPUT, OUTPUT, OUTPUT, OUTPUT, OUTPUT, INPUT,
                         INPUT, INPUT, INPUT, INPUT, INPUT, INPUT, INPUT};
// Logical labels are retained for integrations that address points by name.
const char* const io_name_map[IO_SIZE]{
    "IO0",  "IO1",  "IO2",  "IO3",  "IO4",  "IO5",  "IO6",  "IO7",  "IO8",
    "IO9",  "IO10", "IO11", "IO12", "IO13", "IO14", "IO15", "IO16", "IO17",
    "IO18"};
#elif __AVR_ATmega328P__
// Default modes provide EEPROM fallback; the pin map binds each logical index to hardware.
constexpr uint8_t DEFAULT_IO_TYPE[IO_SIZE]{
    INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP,
    INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP,
    INPUT_PULLUP, INPUT_PULLUP, OUTPUT,       OUTPUT,       OUTPUT,
    OUTPUT,       OUTPUT,       OUTPUT},
    IO_PIN_MAP[IO_SIZE]{
        IO0_PIN, IO1_PIN,  IO2_PIN,  IO3_PIN,  IO4_PIN,  IO5_PIN,
        IO6_PIN, IO7_PIN,  IO8_PIN,  IO9_PIN,  IO10_PIN, IO11_PIN,
        IO12_PIN, IO13_PIN, IO14_PIN, IO15_PIN, IO16_PIN, IO17_PIN};
// Current modes may be updated by CIO and persisted with SIO.
uint8_t io_type[IO_SIZE]{
    INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP,
    INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP, INPUT_PULLUP,
    INPUT_PULLUP, INPUT_PULLUP, OUTPUT,       OUTPUT,       OUTPUT,
    OUTPUT,       OUTPUT,       OUTPUT};
// Logical labels are retained for integrations that address points by name.
const char* const io_name_map[IO_SIZE]{
    "IO0",  "IO1",  "IO2",  "IO3",  "IO4",  "IO5",
    "IO6",  "IO7",  "IO8",  "IO9",  "IO10", "IO11",
    "IO12", "IO13", "IO14", "IO15", "IO16", "IO17"};
#endif

// Runtime toggles control diagnostics, the retained event-trigger setting, and reporting.
bool debug_enabled = false, event_triggering_enabled = true,
     reporting_paused = false;

// These levels are serialized; long-press entries stay inactive until a hold qualifies.
uint8_t io_state[IO_SIZE]{};
// Bounce2 filters electrical changes before input logic handles them.
Bounce debouncers[IO_SIZE];
// These timers drive periodic reports and retain the sketch's additional timer slots.
TimeRelease io_report_timer, io_timers[IO_TIMER_COUNT], ready_for_commands_timer;

// SI may change this runtime setting; its constexpr initializer is only the startup interval.
uint32_t report_interval_ms = DEFAULT_REPORT_INTERVAL_MS;

// Per-point timestamps and flags measure a debounced hold without delaying release.
uint32_t long_press_started_at[IO_SIZE]{};
bool long_press_timing[IO_SIZE]{};

bool removeIOSettings();
void storeIOConfig();
void fetchIOConfig();
bool isOutput(uint8_t io_index);
bool isInput(uint8_t io_index);
bool isLongPressInput(uint8_t io_index);
uint8_t longPressInactiveLevel(uint8_t io_index);
uint8_t longPressActiveLevel(uint8_t io_index);
void configureIO();
void setup();
void loop();
void reportIO(bool force_report);
bool checkIO();
void reportIoTypes();
void displayIoTypeConstants();
void checkSerial();
void ack();
bool validateNewIoConfig(String io_config);
void updateIoConfig(String new_io_config);
String getIoTypeString(uint8_t io_type_value);
int8_t getIoType(String type_name);
bool isValidIoType(uint8_t io_type_value);
void debugMsg(String message);
void debugMsgPrefix();
