#include <SPI.h>
#include <mcp_can.h>
#include <EEPROM.h>

#define CAN_INT_PIN 2
#define CAN_CS_PIN 10

MCP_CAN CAN(CAN_CS_PIN);
bool canReady = false;

const unsigned long canId = 0x2A0;
const unsigned long absId = 0x268;    // ABS ECU ID

const unsigned long absInit = 0x18;  // Initialization byte
const int eepromAddress = 0;

const byte absOnMsg[6] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const byte absOffMsg[6] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x1C};
byte buttonPressMsg[1] = {0x80}; // Button press message

const float delayMs = 4;
const unsigned long initializationTimeoutMs = 10000;

enum AbsState { ABS_ON, ABS_OFF };
AbsState currentState = ABS_ON;

byte lastState[6];    // Holds the last state read from EEPROM
bool stateRestored = false;

bool hasAbsStateByte(byte length) {
    return length >= sizeof(lastState);
}

void sendAbsCanMessage(byte* dataToSend, byte length) {
    Serial.println("Sending CAN message:");
    for (byte i = 0; i < length; i++) {
        Serial.print(dataToSend[i], HEX);
        Serial.print(" ");
    }
    Serial.println();

    for (int i = 0; i < 500; i++) {
        if (CAN.sendMsgBuf(canId, 0, length, dataToSend) == CAN_OK) {
            Serial.print("Message sent [");
            Serial.print(i + 1);
            Serial.println("/500]");
        } else {
            Serial.println("Error sending message...");
        }
        delay(delayMs);  // Short delay to prevent flooding

        // Check if ABS message 0x30 appears, stop sending if detected
        if (!digitalRead(CAN_INT_PIN)) {
            unsigned long rxId;
            byte len = 0;
            byte rxBuf[8];

            if (CAN.readMsgBuf(&rxId, &len, rxBuf) == CAN_OK && rxId == absId && hasAbsStateByte(len) && rxBuf[5] == 0x30) {
                Serial.println("Detected ABS message 0x30. Stopping button press messages.");
                return;
            }
        }
    }
}

void processAbsStateChange(AbsState state) {
    switch (state) {
        case ABS_ON:
            Serial.println("ABS ON by default. No state change required.");
            break;
        case ABS_OFF:
            break;
    }
}

void restoreLastSavedState() {
    // Read saved data from EEPROM
    for (int i = 0; i < 6; i++) {
        lastState[i] = EEPROM.read(eepromAddress + i);
    }

    Serial.println("Saved ABS state:");
    for (byte i : lastState) {
        Serial.print(i, HEX);
        Serial.print(" ");
    }
    Serial.println();

    if (lastState[5] == 0x1C) { // ABS OFF
        currentState = ABS_OFF;
        Serial.println("Requesting ABS OFF");
        sendAbsCanMessage(buttonPressMsg, 1);           // Send button press message
    } else { // Default to ABS ON
        currentState = ABS_ON;
        Serial.println("No ABS OFF request");
    }

    processAbsStateChange(currentState);
}

void updateEepromIfChanged(const byte* newData, size_t length) {
    bool dataChanged = false;
    for (size_t i = 0; i < length; i++) {
        if (EEPROM.read(eepromAddress + i) != newData[i]) {
            EEPROM.update(eepromAddress + i, newData[i]);
            dataChanged = true;
        }
    }
    if (dataChanged) {
        Serial.println("EEPROM updated.");
    }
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

    Serial.println("Waiting for ABS initialization...");
    unsigned long waitStartedAt = millis();
    while (!stateRestored && millis() - waitStartedAt < initializationTimeoutMs) {
        if (!digitalRead(CAN_INT_PIN)) {
            unsigned long rxId;
            byte len = 0;
            byte rxBuf[8];

            if (CAN.readMsgBuf(&rxId, &len, rxBuf) == CAN_OK && rxId == absId && hasAbsStateByte(len) && rxBuf[5] == absInit) {
                Serial.println("Received initialization message. Restoring state...");
                delay(1000);
                restoreLastSavedState();
                stateRestored = true;
            }
        }
    }

    if (!stateRestored) {
        // Compare the first live status against EEPROM even without an init frame.
        lastState[5] = EEPROM.read(eepromAddress + 5);
        Serial.println("ABS initialization timed out. Continuing to listen...");
    }
    Serial.println("Listening for CAN messages...");
}

void loop() {
    if (!canReady) return;

    if (!digitalRead(CAN_INT_PIN)) {
        unsigned long rxId;
        byte len = 0;
        byte rxBuf[8];

        if (CAN.readMsgBuf(&rxId, &len, rxBuf) == CAN_OK) {
            if (rxId == absId && hasAbsStateByte(len)) {
                byte requiredByte = rxBuf[5];
                byte currentByte = lastState[5];

                if (requiredByte == absInit) {
                    Serial.println("Received ABS initialization. Sending saved state...");
                    delay(3000); // Sleep for 3 seconds before sending
                    restoreLastSavedState();
                    stateRestored = true;
                } else if (requiredByte != currentByte && requiredByte != 0x1A && requiredByte != 0x30 && requiredByte != absInit) {
                    Serial.println("State change detected. Updating EEPROM...");
                    updateEepromIfChanged(rxBuf, sizeof(lastState));
                    Serial.println(requiredByte, HEX);
                    lastState[5] = requiredByte;
                    stateRestored = false;
                } else if (requiredByte == 0x1A) {
                    Serial.println("Received 0x1A. Sending last saved ABS state...");
                    delay(1000);
                    restoreLastSavedState();
                    stateRestored = true;
                }
            }
        }
    }
}
