#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "router.hpp"

/**
 * @brief Wrapper class for SD card based flash storage.
 */
class Flash
{
public:
    Flash(const uint8_t chip_select_pin) : cs_pin(chip_select_pin) {}

    bool begin()
    {
        return SD.begin(cs_pin);
    }
    
    
    
private:
    inline static const std::string file_name = "global_variables.txt";
    uint8_t cs_pin;

    std::vector<uint32_t> offsets;
    std::unordered_map<std::string, size_t> variables; // Key to line number

    

    
};