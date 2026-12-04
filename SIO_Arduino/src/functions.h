#pragma once

#include "variables.h"

bool removeIOSettings() {
    // updating IO Settings in EProm to be defaults.
    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        io_type[io_index] = DEFAULT_IO_TYPE[io_index];
    }
    storeIOConfig();
    configureIO();
    return true;
}

void storeIOConfig() {
#ifdef INCLUDE_DEBUG
    debugMsg(F("< Saving IO Config"));
#endif
    uint16_t checksum = 0;
    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        EEPROM.update(
            io_index + 1, io_type[io_index]);  // store IO type map in eeprom but only if they
                                // are different... Will make it last a little
                                // longer but unlikely to really matter.:)
        checksum += io_type[io_index];
#ifdef INCLUDE_DEBUG
        if (debug_enabled) {
            debugMsgPrefix();
            Serial.print(F("EE Pos:"));
            Serial.print(io_index);
            Serial.print(F(" typ:"));
            Serial.println(io_type[io_index]);
            Serial.print(F(" Cur CS:"));
            Serial.println(checksum);
        }
#endif
    }
    EEPROM.update(0, checksum);
#ifdef INCLUDE_DEBUG
    if (debug_enabled) {
        debugMsgPrefix();
        Serial.print(F("Chk-S:"));
        Serial.println(checksum);
    }
#endif
}

void fetchIOConfig() {
    uint16_t checksum = EEPROM.read(0);
    uint16_t calculated_checksum = 0;
    uint8_t stored_io_types[IO_SIZE];

    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        stored_io_types[io_index] = EEPROM.read(io_index + 1);  // retreve IO type map from eeprom.
        calculated_checksum += stored_io_types[io_index];
    }

#ifdef INCLUDE_DEBUG
    if (debug_enabled) {
        debugMsgPrefix();
        Serial.print(F("Calculated checksum: "));
        Serial.println(calculated_checksum);
    }
#endif

    if (checksum == calculated_checksum) {
        if (debug_enabled) {
            Serial.println(F("Apply EEPROM IO settings"));
        }
        for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
            io_type[io_index] = stored_io_types[io_index];
        }
        return;
    }
#ifdef INCLUDE_DEBUG
    if (debug_enabled) {
        debugMsgPrefix();
        Serial.print(F("!:Using IO defaults"));
        Serial.println(calculated_checksum);
    }
#endif
}

bool isOutput(uint8_t io_index) {
    // return (IOType[IOP] == OUTPUT || IOType[IOP] == OUTPUT_PWM);
    return (io_type[io_index] == OUTPUT);
}

bool isInput(uint8_t io_index) {
    return (io_type[io_index] == INPUT) || (io_type[io_index] == INPUT_PULLUP) ||
           (io_type[io_index] == LP_INPUT) || (io_type[io_index] == LP_INPUT_PULLUP);
}

// Long-press modes retain normal electrical pin behavior and filter only reporting.
bool isLongPressInput(uint8_t io_index) {
    return io_type[io_index] == LP_INPUT || io_type[io_index] == LP_INPUT_PULLUP;
}

// Plain inputs are active HIGH; pull-up inputs are active LOW.
uint8_t longPressInactiveLevel(uint8_t io_index) {
    return io_type[io_index] == LP_INPUT_PULLUP ? HIGH : LOW;
}

uint8_t longPressActiveLevel(uint8_t io_index) {
    return io_type[io_index] == LP_INPUT_PULLUP ? LOW : HIGH;
}

void configureIO() {
#ifdef INCLUDE_DEBUG
    debugMsg(F("< Set IO"));
#endif
    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        long_press_timing[io_index] = false;
        uint8_t pin_type = io_type[io_index];

        // Arduino sees ordinary input modes; checkIO() handles the hold duration.
        if (pin_type == LP_INPUT)
            pin_type = INPUT;
        else if (pin_type == LP_INPUT_PULLUP)
            pin_type = INPUT_PULLUP;

        if (pin_type == INPUT || pin_type == INPUT_PULLUP) {  // if it is an input
            pinMode(IO_PIN_MAP[io_index], pin_type);
            debouncers[io_index].attach(IO_PIN_MAP[io_index], pin_type);
            debouncers[io_index].interval(INPUT_DEBOUNCE_INTERVAL_MS);
            if (isLongPressInput(io_index)) {
                io_state[io_index] = longPressInactiveLevel(io_index);
            }
        } else {
            pinMode(IO_PIN_MAP[io_index], pin_type);
            digitalWrite(IO_PIN_MAP[io_index], LOW);
        }
    }
}

void reportIO(bool force_report) {
    if (io_report_timer.check() || force_report) {
        Serial.print(F("IO:"));
        for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
            // Use the qualified long-press state instead of the current pin level.
            if (!isLongPressInput(io_index)) {
                io_state[io_index] = digitalRead(IO_PIN_MAP[io_index]);
            }
            Serial.print(io_state[io_index]);
        }
        Serial.println();
        io_report_timer.set(report_interval_ms);
    }
}

bool checkIO() {
    bool changed = false;

    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        if (isLongPressInput(io_index)) {
            bool input_changed = false;
            debouncers[io_index].update();
            uint8_t input_state = debouncers[io_index].read();
            if (input_state == longPressActiveLevel(io_index)) {
                if (!long_press_timing[io_index]) {
                    long_press_timing[io_index] = true;
                    long_press_started_at[io_index] = millis();
                } else if (millis() - long_press_started_at[io_index] >=
                               LONG_PRESS_DURATION_MS &&
                           io_state[io_index] != longPressActiveLevel(io_index)) {
                    io_state[io_index] = longPressActiveLevel(io_index);
                    input_changed = true;
                    changed = true;
                }
            } else {
                // A debounced release cancels the hold and restores the inactive report level.
                long_press_timing[io_index] = false;
                if (io_state[io_index] != longPressInactiveLevel(io_index)) {
                    io_state[io_index] = longPressInactiveLevel(io_index);
                    input_changed = true;
                    changed = true;
                }
            }
            if (input_changed && debug_enabled) {
                debugMsgPrefix();
                Serial.print(F("Long press input changed: "));
                Serial.println(io_index);
            }
        } else if (isInput(io_index)) {
            debouncers[io_index].update();
            if (debouncers[io_index].changed()) {
                changed = true;
                io_state[io_index] = debouncers[io_index].read();
                if (debug_enabled) {
                    debugMsgPrefix();
                    Serial.print(F("Input Changed: "));
                    Serial.println(io_index);
                }
            }
        } else if (isOutput(io_index)) {
            // is the current state of this output not the same as it was on
            // last report. this really should not happen if the only way an
            // output can be changed is through Serial commands. the serial
            // commands force a report after it takes action.
            if (io_state[io_index] != digitalRead(IO_PIN_MAP[io_index])) {
                if (debug_enabled) {
                    debugMsgPrefix();
                    Serial.print(F("Output Changed: "));
                    Serial.println(io_index);
                }
                changed = true;
            }
            //}else if(IOType[i] == INPUT_DHT || IOType[i] == OUTPUT_PWM ){
            // not checking digital change on this type of IO
        }
    }

    return changed;
}

void reportIoTypes() {
    Serial.print(F("IT:"));
    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        Serial.print(String(io_type[io_index]));
        Serial.print(F(","));
    }
    Serial.println();
#ifdef INCLUDE_DEBUG
    if (debug_enabled) {
        debugMsgPrefix();
        Serial.print(F("IOSize:"));
        Serial.println(String(IO_SIZE));
    }
#endif
}

void displayIoTypeConstants() {
    Serial.print(F("TC "));
    Serial.print(F("INPUT:"));
    Serial.print(INPUT);
    Serial.print(",");  // 0
    Serial.print(F("OUTPUT:"));
    Serial.print(OUTPUT);
    Serial.print(",");  // 1
    Serial.print(F("INPUT_PULLUP:"));
    Serial.print(INPUT_PULLUP);
    Serial.print(",");  // 2
    Serial.print(F("LP_INPUT:"));
    Serial.print(LP_INPUT);
    Serial.print(",");
    Serial.print(F("LP_INPUT_PULLUP:"));
    Serial.println(LP_INPUT_PULLUP);
    // Serial.print(F("INPUT_PULLUP:"));Serial.print(INPUT_PULLUP);Serial.print(",");//5
    // Serial.print("INPUT_PULLDOWN:");Serial.print(INPUT_PULLDOWN);Serial.print(",");//9
    // Serial.print("OUTPUT_OPEN_DRAIN:");Serial.print(OUTPUT_OPEN_DRAIN);Serial.print(",");//18
    // Serial.print("INPUT_DHT:");Serial.print(INPUT_DHT);Serial.print(",");//-3
    // Serial.print("OUTPUT_PWM:");Serial.println(OUTPUT_PWM);//-2
}

void checkSerial() {
    if (Serial.available()) {
        String serial_buffer = Serial.readStringUntil('\n');
        serial_buffer.trim();
        if (debug_enabled) {
            debugMsg("buf:" + serial_buffer);
        }
        int16_t separator_position = serial_buffer.indexOf(" ");
        String command = "";
        String command_value = "";

        if (separator_position != -1) {
            command = serial_buffer.substring(0, separator_position);
            command_value = serial_buffer.substring(separator_position + 1);
            ;

#ifdef INCLUDE_DEBUG
            if (debug_enabled) {
                debugMsgPrefix();
                Serial.print(F("cmnd:["));
                Serial.print(command);
                Serial.println(F("]"));
                debugMsgPrefix();
                Serial.print(F("val:["));
                Serial.print(command_value);
                Serial.println(F("]"));
            }
#endif
        } else {
            command = serial_buffer;
#ifdef INCLUDE_DEBUG
            if (debug_enabled) {
                debugMsgPrefix();
                Serial.print(F("cmnd:["));
                Serial.print(command);
                Serial.println(F("]"));
            }
#endif
        }
        if (command.startsWith("N") || command == "M115") {
            ack();

            Serial.println(F("Looks like OctoPrint thinks I am a printer."));
            Serial.println(
                F("I not printer; Am SIOControler. Send disconnect host action "
                  "cmnd."));
#ifdef INCLUDE_DEBUG
            Serial.println(
                F("To avoide this you should place the name/path of this port "
                  "in the [Blacklisted serial ports] section of Octoprint"));
            Serial.println(
                F("This can be found in the settings dialog under 'Serial "
                  "Connection'"));
#endif
            Serial.println(F("//action:disconnect"));
        } else if (command == "BIO") {
            ack();
            reporting_paused = false;  // restarts IO reporting
            return;
        } else if (command == "EIO") {  // this is the command meant to test for
                                        // good connection.
            ack();
            reporting_paused =
                true;  // stops all IO reporting so it does not get in the way
                       // of a good confimable response.
            return;
        } else if (command == "VC") {  // version and compatibility
            ack();
            Serial.print(F("VI:"));
            Serial.println(VERSION_INFO);
            Serial.print(F("CP:"));
            Serial.println(COMPATIBILITY_INFO);
            Serial.print("FS:");
            Serial.println(FLASH_SIZE);
            Serial.print("XT BRD:");
#ifdef __AVR_ATmega1280__
            Serial.print("ATmega1280");
#elif __AVR_ATmega2560__
            Serial.println("ATmega2560");
#elif __AVR_ATmega328P__
              Serial.println("ATmega328P");
#elif __AVR_ATmega168__
            Serial.println("ATmega168");
#elif __AVR_ATmega32U4__
            Serial.println("ATmega32U4");
#elif __AVR_ATmega16U4__
            Serial.println("ATmega16U4");
#else
            Serial.println(F("Unknown board"));
#endif
        } else if (command == "IC") {  // io count.
            ack();
            Serial.print(F("IC:"));
            Serial.println(IO_SIZE - 1);
            return;
        }

        else if (command == "debug" && command_value.length() == 1) {
            ack();
#ifdef INCLUDE_DEBUG
            if (command_value == "1") {
                debug_enabled = true;
                debugMsg(F("Debug On"));
            } else {
                debug_enabled = false;
                debugMsg(F("Debug Off"));
            }
#else
            debugMsg(F("debug disabled"));
#endif
            return;
        } else if (command == "CIO") {  // set IO Configuration
            ack();
            if (command_value.length() == 0) {  // set IO Configuration
                if (debug_enabled) {
#ifdef INCLUDE_DEBUG
                    debugMsg(F("ERR: val out of rng"));
#endif
                }
            } else if (validateNewIoConfig(command_value)) {
                updateIoConfig(command_value);
            }
            return;
        }

        else if (command == "SIO") {
            ack();
            storeIOConfig();
            return;
        } else if (command == "IOT") {
            ack();
            reportIoTypes();
            return;
        } else if (command == "TC") {
            ack();
            displayIoTypeConstants();
            return;
        }

        // Set IO point high or low (only applies to IO set to output)
        else if (command == "IO") {
            ack();
            if (command_value.length() < 3) {
                debugMsg(F("ERR: value out of range"));
                return;
            }

            if (command_value.indexOf(" ") >= 1 &&
                command_value.substring(command_value.indexOf(" ") + 1).length() ==
                    1) {  // is there at least one character for the IO number
                          // and the value for this IO point must be only one
                          // character (1||0)
                String io_point_text = command_value.substring(0, command_value.indexOf(" "));
                String io_value_text =
                    command_value.substring(command_value.indexOf(" ") +
                                    1);  // leaving this as a string allows for
                                         // easy check on correct posible values
                int32_t parsed_io_index = io_point_text.toInt();
                if (parsed_io_index < 0 || parsed_io_index >= IO_SIZE ||
                    (parsed_io_index == 0 && io_point_text != "0")) {
                    debugMsg(F("ERR: Atmpt set IO index out of range"));
                } else {
                    // Bound the parsed value before using it as an array index.
                    uint8_t io_index = static_cast<uint8_t>(parsed_io_index);
#ifdef INCLUDE_DEBUG
                    if (debug_enabled) {
                        debugMsgPrefix();
                        Serial.print(F("IO#:"));
                        Serial.println(io_point_text);
                        debugMsgPrefix();
                        Serial.print(F("GPIO#:"));
                        Serial.println(IO_PIN_MAP[io_index]);
                        debugMsgPrefix();
                        Serial.print(F("Set to:"));
                        Serial.println(io_value_text);
                    }
#endif

                    if (isOutput(io_index)) {
                        if (io_value_text == "0" || io_value_text == "1") {
                            if (io_value_text == "1") {
                                digitalWrite(IO_PIN_MAP[io_index], HIGH);
                            } else {
                                digitalWrite(IO_PIN_MAP[io_index], LOW);
                            }
                        } else {
                            debugMsg(F("ERR: Atmpt set IO value not valid"));
                        }
                    } else {
                        debugMsg(F("ERR: Atmpt set IO not an output"));
                    }
                }
                reportIO(true);
            } else {
                debugMsg(F("ERR: invalid cmd/vlu"));
            }
            return;
        }

        // Set AutoReporting Interval
        else if (command == "SI") {
            ack();
            if (command_value.length() > 2) {
                int32_t new_time_ms = command_value.toInt();
                if (new_time_ms >= MINIMUM_REPORT_INTERVAL_MS &&
                    (String(new_time_ms) == command_value)) {
                    report_interval_ms = new_time_ms;
                    io_report_timer.clear();
                    io_report_timer.set(report_interval_ms);
                    debugMsgPrefix();
                    Serial.print(F("ART now:"));
                    Serial.println(String(report_interval_ms));
                } else {
                    debugMsg(F("ERR: # out of range."));
                }
                return;
            }
            debugMsg(F("ERR: # out of range."));
            return;
        }
        // Enable event trigger reporting Mostly used for E-Stop
        else if (command == "SE") {
            ack();
            if (command_value.length() == 1) {
                if (command_value == "1" || command_value == "0") {
                    event_triggering_enabled = command_value.toInt();
                } else {
                    debugMsg(F("EROR: val out of range"));
                }
            } else {
                debugMsg(F("EROR: val bad format"));
            }
            return;
        } else if (command == "restart" || command == "reset" ||
                   command == "reboot") {  // could remove this completely to
                                           // save some memory
            ack();
            debugMsg(F("!supported"));
        }

        // Get States
        else if (command == "GS") {
            ack();
            reportIO(true);
            return;
        } else if (command == "FS") {
            ack();
            if (command_value == "FormatSPIFFS") {
                debugMsg(F("FormatSPIFFS unsupported in Arduino"));
            } else if (command_value == "RemoveSavedIOSettings") {
                bool settings_removed = removeIOSettings();
                if (settings_removed)
                    debugMsg(F("IOSettings remove success"));
                else
                    debugMsg(F("IOSettings remove failed"));
            }
        } else {
            debugMsgPrefix();
            Serial.print(F("ERR: bad cmnd["));
            Serial.print(command);
            Serial.println(F("]"));
        }
    }
}

void ack() { Serial.println(F("OK")); }

bool validateNewIoConfig(String io_config) {
    uint8_t new_io_types[IO_SIZE];
    uint8_t incoming_size = 0;
    uint16_t expected_length = IO_SIZE * 3 - 1;

    if (io_config.length() != expected_length) {
        debugMsgPrefix();
        Serial.print(F("IOConfig validation failed(Wrong len): required len["));
        Serial.print(expected_length);
        Serial.print(F("] supplied len["));
        Serial.print(io_config.length());
        Serial.println("]");
        return false;
    }

    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        uint8_t token_start = io_index * 3;
        String type_token = io_config.substring(token_start, token_start + 2);
        if (type_token.length() != 2 || !isDigit(type_token.charAt(0)) ||
            !isDigit(type_token.charAt(1)) ||
            (io_index < IO_SIZE - 1 && io_config.charAt(token_start + 2) != ',')) {
            debugMsgPrefix();
            Serial.print(
                F("IOConfig validation failed: invalid format at position:["));
            Serial.print(io_index);
            Serial.println(F("]"));
            return false;
        }
        if (debug_enabled) {
            debugMsgPrefix();
            Serial.print(F("Token: "));
            Serial.println(type_token.toInt());
        }
        new_io_types[io_index] = type_token.toInt();
        if (!isValidIoType(new_io_types[io_index])) {
            debugMsgPrefix();
            Serial.print(F("IO Type is invalid: ["));
            Serial.print(type_token.toInt());
            Serial.print(F("] @ position:["));
            Serial.print(io_index);
            Serial.println(F("]"));
            return false;
        }
        incoming_size = io_index;
    }

    if (incoming_size + 1 != IO_SIZE) {
        debugMsg(
            F("IOConfig validation failed. IO pattern did not have the correct "
              "number of point configs."));
        debugMsg("IO Count: " + String(IO_SIZE));
        debugMsg("Parttern Count: " + String(incoming_size));
        return false;
    }

    if (debug_enabled) {
        debugMsg(F("New Config passed Validation"));
        debugMsgPrefix();
        for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
            Serial.print("[");
            Serial.print(new_io_types[io_index]);
            Serial.print("],");
        }
        Serial.println("");
    }

    return true;  // seems its a good set of point Types.
}

// newIOConfig format is "##,##,##,##,##..." where each ## should be a 2 char
// string representing an integer with a leading zero where needed. A negative
// number like -3 does not need a leading zero. Where as a number like 1 or  5
// should belike this 01 05
void updateIoConfig(String new_io_config) {
    for (uint8_t io_index = 0; io_index < IO_SIZE; io_index++) {
        uint8_t token_start = io_index * 3;
        String type_token = new_io_config.substring(token_start, token_start + 2);
        io_type[io_index] = type_token.toInt();
        if (isOutput(io_index)) digitalWrite(IO_PIN_MAP[io_index], LOW);
        // set outputs to low since they will be high coming from INPUT_PULLUP
    }
    configureIO();  // Configure IO immediately after updating ioType
}

String getIoTypeString(uint8_t io_type_value) {
    if (io_type_value == INPUT) return F("INPUT");
    if (io_type_value == OUTPUT) return F("OUTPUT");
    if (io_type_value == INPUT_PULLUP) return F("INPUT_PULLUP");
    if (io_type_value == LP_INPUT) return F("LP_INPUT");
    if (io_type_value == LP_INPUT_PULLUP) return F("LP_INPUT_PULLUP");

    return "UnSupported Type: " + String(io_type_value);
}

int8_t getIoType(String type_name) {
    if (type_name == "INPUT") return INPUT;
    if (type_name == "OUTPUT") return OUTPUT;
    if (type_name == "INPUT_PULLUP") return INPUT_PULLUP;
    if (type_name == "LP_INPUT") return LP_INPUT;
    if (type_name == "LP_INPUT_PULLUP") return LP_INPUT_PULLUP;

    return -1;
}

bool isValidIoType(uint8_t io_type_value) {
    return (io_type_value == INPUT || io_type_value == OUTPUT || io_type_value == INPUT_PULLUP ||
            io_type_value == LP_INPUT || io_type_value == LP_INPUT_PULLUP);
}

void debugMsg(String msg) {
    debugMsgPrefix();
    Serial.println(msg);
}

void debugMsgPrefix() { Serial.print(F("DG:")); }

