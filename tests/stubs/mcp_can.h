#pragma once

#include <cassert>

#define CAN_OK 0
#define MCP_ANY 0
#define CAN_500KBPS 0
#define MCP_8MHZ 0
#define MCP_NORMAL 0

struct Frame {
    unsigned long id;
    byte length;
    byte data[8];
};

class MCP_CAN {
public:
    explicit MCP_CAN(int) {}
    byte beginResult = CAN_OK;
    byte modeResult = CAN_OK;
    byte sendResult = CAN_OK;
    Frame incoming = {};
    Frame sent = {};
    unsigned sends = 0;

    byte begin(byte, byte, byte) { return beginResult; }
    byte setMode(byte) { return modeResult; }
    byte sendMsgBuf(unsigned long id, byte extended, byte length, byte* data) {
        assert(!extended && length <= sizeof(sent.data));
        sent = {id, length, {}};
        std::memcpy(sent.data, data, length);
        ++sends;
        return sendResult;
    }
    void queue(Frame frame) {
        assert(!framePending && frame.length <= sizeof(frame.data));
        incoming = frame;
        framePending = true;
    }
    byte readMsgBuf(unsigned long* id, byte* length, byte* data) {
        assert(framePending);
        framePending = false;
        *id = incoming.id;
        *length = incoming.length;
        std::memcpy(data, incoming.data, *length);
        return CAN_OK;
    }
};
