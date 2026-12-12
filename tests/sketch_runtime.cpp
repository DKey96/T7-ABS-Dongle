// The compiler includes one unmodified .ino before this file.
#include <cassert>

void status(byte value, byte length = 6) {
    CAN.queue({0x268, length, {1, 2, 3, 4, 5, value}});
    loop();
}

#ifdef TEST_TFT
void button(byte value) {
    CAN.queue({0x2A0, 1, {value}});
    loop();
}

void expectCommand(byte mode) {
    const byte expected[] = {0, 0, 0, 0, 0, mode, 0};
    assert(CAN.sends == 25 && CAN.sent.id == 0x226);
    assert(CAN.sent.length == sizeof(expected));
    assert(std::memcmp(CAN.sent.data, expected, sizeof(expected)) == 0);
    CAN.sends = 0;
}
#endif

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string scenario = argv[1];
    if (scenario == "mode_failure" || scenario == "begin_failure") {
        CAN.beginResult = scenario == "begin_failure";
        CAN.modeResult = scenario == "mode_failure";
        EEPROM.data[5] = canId == 0x226 ? 0x1D : 0x1C;
        setup();
        status(0x1A);
        assert(CAN.sends == 0);
        return 0;
    }
    if (scenario == "blank_eeprom") {
        std::memset(EEPROM.data, 0xFF, sizeof(EEPROM.data));
        setup();
        status(0x1A);
        status(0x1D, 5);
        assert(CAN.sends == 0 && EEPROM.data[5] == 0xFF);
        return 0;
    }

#ifdef TEST_TFT
    EEPROM.data[5] = 0x1D;
    if (scenario == "send_failure") {
        CAN.sendResult = 1;
        setup();
        assert(CAN.sends > 0);
        assert(Serial.log.find("Restored last saved") == std::string::npos);
        assert(Serial.log.find("Error sending") != std::string::npos);
        return 0;
    }
    setup();
    expectCommand(2);
    if (scenario == "restart") {
        // Synthetic transient status, not a recorded World Raid trace.
        status(0x30);
        assert(EEPROM.data[5] == 0x1D);
        status(0x1A);
        expectCommand(2);
        status(0x1B, 8);
        status(0xFF);
        status(0x11);
        expectCommand(1);
        status(0x01);
        assert(EEPROM.data[5] == 0x01);
        status(0x1A);
        expectCommand(0);
    } else if (scenario == "interrupted_press") {
        button(0x80);
        button(0x40);
        button(0x00);
        assert(CAN.sends == 0);
        button(0x80);
        CAN.queue({0x2A0, 0, {}});
        loop();
        button(0x00);
        assert(CAN.sends == 0);
        button(0x80);
        delay(151);
        button(0x00);
        assert(CAN.sends == 0);
    } else if (scenario == "button_thresholds") {
        for (int i = 0; i < 50; ++i) button(0x80);
        button(0x00);
        expectCommand(1);
        for (int i = 0; i < 40000; ++i) button(0x80);
        assert(buttonMsgCounter == 51);
        button(0x00);
        expectCommand(2);
        status(0x00);
        button(0x80);
        button(0x00);
        assert(CAN.sends == 0);
        // A restart marker alone must not lift the zero-status interlock.
        status(0x1A);
        expectCommand(2);
        button(0x80);
        button(0x00);
        assert(CAN.sends == 0);
    } else {
        assert(false);
    }
#else
    assert(scenario == "timeout");
    EEPROM.data[5] = 0x1C;
    setup();
    assert(CAN.sends == 0);
    status(0x00, 5);
    assert(EEPROM.data[5] == 0x1C);
    status(0x00);
    assert(EEPROM.data[5] == 0x00);
    status(0x1A);
    assert(CAN.sends == 0);
    status(0x1C);
    status(0x1A);
    assert(CAN.sends == 500 && CAN.sent.id == 0x2A0);
    assert(CAN.sent.length == 1 && CAN.sent.data[0] == 0x80);
#endif
}
