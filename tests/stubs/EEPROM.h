#pragma once

#include <cassert>

class EEPROMStub {
public:
    byte data[6] = {};
    byte read(int address) {
        assert(address >= 0 && address < 6);
        return data[address];
    }
    void update(int address, byte value) {
        assert(address >= 0 && address < 6);
        data[address] = value;
    }
};

static EEPROMStub EEPROM;
