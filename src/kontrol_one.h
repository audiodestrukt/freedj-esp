#pragma once
#include <stdint.h>
#include "deck_event.h"

namespace kontrol_one {

struct LedState {
    bool playing    = false;
    bool cued       = false;
    bool synced     = false;
    bool loopActive = false;
    bool keyLock    = false;
    bool quantize   = false;
    bool slip       = false;
    bool reverse    = false;
    uint8_t hotCues = 0; // Bitmaske Bit 0..7 = HotCue 1..8 gesetzt
};

class Decoder {
public:
    int decode(uint8_t status, uint8_t d1, uint8_t d2, deck::Event* out, int max);
    int decodeUsbPacket(const uint8_t p[4], deck::Event* out, int max);
    void syncLeds(const LedState& st);

private:
    bool shiftHeld_   = false;
    uint8_t activeCh_ = 0;
    LedState lastSt_  = {};
    bool firstSync_   = true;
};

} // namespace kontrol_one
