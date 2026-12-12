#include <SPI.h>
#include <mcp_can.h>
#include <EEPROM.h>

#define CAN_INT_PIN 2
#define CAN_CS_PIN 10

MCP_CAN CAN(CAN_CS_PIN);
bool canReady = false;

const unsigned long canId = 0x226;
const unsigned long absId = 0x268;    // ABS ECU ID
const unsigned long absButton = 0x2A0;

const int eepromAddress = 0;
const unsigned long messageInterval = 4;
const unsigned long buttonMessageTimeoutMs = 150;
const byte dataLength = 7;
const byte savedDataLength = 6;

const byte absOnMsg[dataLength] PROGMEM = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const byte rearAbsOffMsg[dataLength] PROGMEM = {0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00};
const byte absOffMsg[dataLength] PROGMEM = {0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00};

enum AbsState { ABS_ON, ABS_OFF, REAR_ABS_OFF, ABS_UNKNOWN };

AbsState decodeAbsState(byte status) {
    switch (status) {
        case 0x01: return ABS_ON;
        case 0x1B: return REAR_ABS_OFF;
        case 0x1D: return ABS_OFF;
        default: return ABS_UNKNOWN;
    }
}

byte lastState[savedDataLength];
byte canMsg[dataLength];
byte lastObservedStatus = 0;
bool logNextStatus = true;

unsigned long buttonLastReceived = 0; // Timestamp of last button message
const byte longPressCount = 51;
byte buttonMsgCounter = 0;

byte readSavedData(byte* savedData) {
    for (int i = 0; i < savedDataLength; i++) {
        savedData[i] = EEPROM.read(eepromAddress + i);
    }
    return savedData[5];
}

bool hasAbsStateByte(byte length) {
    return length >= savedDataLength;
}

void resetButtonSequence() {
    buttonMsgCounter = 0;
}

void expireButtonSequenceIfNeeded() {
    if (buttonMsgCounter > 0 && millis() - buttonLastReceived > buttonMessageTimeoutMs) {
        resetButtonSequence();
    }
}

void updateEepromIfChanged(const byte* newData, size_t length) {
    bool dataChanged = false;
    for (size_t i = 0; i < length; i++) {
        if (EEPROM.read(eepromAddress + i) != newData[i]) {
            EEPROM.update(eepromAddress + i, newData[i]);
            dataChanged = true;
        }
    }
    if (dataChanged == true) {
      Serial.println("EEPROM updated");
    }
}

void sendAbsCanMessage(byte* dataToSend, byte length) {
    Serial.println("Sending ABS message:");
    for (size_t i = 0; i < length; i++) {
        Serial.print(dataToSend[i], HEX);
        Serial.print(" ");
    }
    Serial.println();

    byte sent = 0;
    for (int i = 0; i < 25; i++) {
        if (CAN.sendMsgBuf(canId, 0, length, dataToSend) == CAN_OK) {
            ++sent;
        }
        delay(messageInterval);
    }
    if (sent == 0) {
        Serial.println("Error sending ABS request");
    } else {
        Serial.print("ABS request frames sent: ");
        Serial.print(sent);
        Serial.println("/25");
    }
    // A successful CAN send does not establish which mode the ECU selected.
    logNextStatus = true;
}

void processAbsStateChange(AbsState state) {
    switch (state) {
        case ABS_ON:
            memcpy_P(canMsg, absOnMsg, dataLength);
            break;
        case REAR_ABS_OFF:
            memcpy_P(canMsg, rearAbsOffMsg, dataLength);
            break;
        case ABS_OFF:
            memcpy_P(canMsg, absOffMsg, dataLength);
            break;
        case ABS_UNKNOWN:
            return;
    }
    sendAbsCanMessage(canMsg, dataLength);
}

void restoreLastSavedState() {
    byte savedState = readSavedData(lastState);
    Serial.println("Saved state:");
    Serial.println(savedState, HEX);
    processAbsStateChange(decodeAbsState(savedState));
}

void setup() {
    Serial.begin(115200);
    pinMode(CAN_INT_PIN, INPUT);

    if (CAN.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK ||
        CAN.setMode(MCP_NORMAL) != CAN_OK) {
        Serial.println("MCP2515 initialization failed. CAN disabled.");
        return;
    }
    canReady = true;
    Serial.println("MCP2515 Initialized Successfully!");
    restoreLastSavedState();
    lastObservedStatus = lastState[5];
}

void loop() {
    if (!canReady) return;

    expireButtonSequenceIfNeeded();

    if (!digitalRead(CAN_INT_PIN)) {
        unsigned long rxId;
        byte len = 0;
        byte rxBuf[8];

        if (CAN.readMsgBuf(&rxId, &len, rxBuf) == CAN_OK) {
            if (rxId == absId && hasAbsStateByte(len)) {
                byte status = rxBuf[5];
                if (logNextStatus || status != lastObservedStatus) {
                    Serial.print(millis());
                    Serial.print(" ms ABS status 0x");
                    Serial.println(status, HEX);
                    logNextStatus = false;
                }
                if (status == 0x11 || status == 0x1A) {
                    resetButtonSequence();
                    delay(status == 0x11 ? 3000 : 1000);
                    restoreLastSavedState();
                    return;
                }

                // Restart markers must not clear the short-press guard on 0x00.
                lastObservedStatus = status;
                if (decodeAbsState(status) != ABS_UNKNOWN && status != lastState[5]) {
                    // Only persist values that restoration can decode.
                    updateEepromIfChanged(rxBuf, sizeof(lastState));
                    memcpy(lastState, rxBuf, sizeof(lastState));
                }
            } else if (rxId == absButton) {
                if (len >= 1 && rxBuf[0] == 0x80) {
                    buttonLastReceived = millis();
                    // Saturate until release so a held button cannot wrap or repeat.
                    if (buttonMsgCounter < longPressCount && ++buttonMsgCounter == longPressCount) {
                        processAbsStateChange(ABS_OFF);
                    }
                } else {
                    if (len >= 1 && rxBuf[0] == 0x00 && buttonMsgCounter > 0 &&
                        buttonMsgCounter < longPressCount && lastObservedStatus != 0x00) {
                        processAbsStateChange(REAR_ABS_OFF);
                    }
                    resetButtonSequence();
                }
            }
        }
    }
}
