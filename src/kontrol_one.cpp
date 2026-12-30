#include "kontrol_one.h"
#include "usb_midi.h"

namespace kontrol_one {

using deck::Event;
using deck::Type;
using deck::DeckA;
using deck::DeckAny;

namespace {

// ── Hier bei Bedarf Drehrichtungen umdrehen ──────────────────────────────
constexpr bool kInvertPitch = true;   // true: oben = langsamer (-), unten = schneller (+)
constexpr bool kInvertJog   = true;  // true: dreht Jog-Richtung um
// ────────────────────────────────────────────────────────────────────────

struct SimpleButton { uint8_t note; Type type; uint8_t deck; };

const SimpleButton kButtons[] = {
    {0x1B, Type::PlayPause,  DeckA},
    {0x1C, Type::Cue,        DeckA},
    {0x1D, Type::Sync,       DeckA},
    {0x19, Type::TempoReset, DeckA},
    {0x1E, Type::TempoRange, DeckA},
    {0x04, Type::Load,       DeckA},
    {0x03, Type::Back,       DeckAny},
    {0x01, Type::Pfl,        DeckA},
    {0x18, Type::LoopIn,     DeckA},
    {0x17, Type::LoopOut,    DeckA},
    {0x16, Type::ReloopExit, DeckA},
};

int hotCueIndex(uint8_t note)
{
    switch (note) {
        case 0x09: return 1; case 0x08: return 2; case 0x07: return 3; case 0x06: return 4;
        case 0x0E: return 5; case 0x0D: return 6; case 0x0C: return 7; case 0x0B: return 8;
        default:   return 0;
    }
}

float beatLoopBeats(uint8_t note)
{
    switch (note) {
        case 0x13: return 1.0f;
        case 0x12: return 2.0f;
        case 0x11: return 4.0f;
        case 0x10: return 8.0f;
        default:   return 0.0f;
    }
}

int16_t relative(uint8_t v) { return v < 64 ? v : (int16_t)(v - 128); }

Event makeEvent(Type t, uint8_t deck, bool pressed = false, int16_t delta = 0, float pos = 0.0f)
{
    Event e; e.type = t; e.deck = deck; e.pressed = pressed; e.delta = delta; e.position = pos;
    return e;
}

void sendLed(uint8_t ch, uint8_t note, bool on)
{
    const uint8_t pkt[4] = {0x09, (uint8_t)(0x90 | (ch & 0x0F)), note, (uint8_t)(on ? 0x7F : 0x00)};
    usb_midi::sendPacket(pkt);
}

} // namespace

int Decoder::decode(uint8_t status, uint8_t d1, uint8_t d2, Event* out, int max)
{
    if (max < 1) return 0;
    const uint8_t kind = status & 0xF0;
    activeCh_ = status & 0x0F; // Merkt sich aktive Stellung des 1..4 Drehschalters
    const bool noteOn  = (kind == 0x90 && d2 > 0);
    const bool noteOff = (kind == 0x80 || (kind == 0x90 && d2 == 0));

    if (noteOn || noteOff) {
        if (d1 == 0x1A) {
            shiftHeld_ = noteOn;
            sendLed(activeCh_, 0x1A, noteOn);
            out[0] = makeEvent(Type::Shift, DeckA, noteOn);
            return 1;
        }

        if (int hc = hotCueIndex(d1)) {
            out[0] = makeEvent(Type::HotCue, DeckA, noteOn, (int16_t)hc, shiftHeld_ ? 1.0f : 0.0f);
            return 1;
        }

        // Row 3: Mit Shift -> Quantize / KeyLock / Slip / Reverse; ohne Shift -> BeatLoop 1/2/4/8
        if (shiftHeld_) {
            switch (d1) {
                case 0x13: out[0] = makeEvent(Type::Quantize, DeckA, noteOn); return 1;
                case 0x12: out[0] = makeEvent(Type::KeyLock,  DeckA, noteOn); return 1;
                case 0x11: out[0] = makeEvent(Type::Slip,     DeckA, noteOn); return 1;
                case 0x10: out[0] = makeEvent(Type::Reverse,  DeckA, noteOn); return 1;
                default: break;
            }
        } else if (float beats = beatLoopBeats(d1); beats > 0.0f) {
            out[0] = makeEvent(Type::BeatLoop, DeckA, noteOn, 0, beats);
            return 1;
        }

        if (d1 == 0x15) {
            out[0] = makeEvent(shiftHeld_ ? Type::LoopDouble : Type::LoopHalve, DeckA, noteOn);
            return 1;
        }
        if (d1 == 0x02) {
            out[0] = makeEvent(shiftHeld_ ? Type::MemoryDelete : Type::MemoryAdd, DeckA, noteOn);
            return 1;
        }

        for (const SimpleButton& b : kButtons) {
            if (b.note == d1) {
                out[0] = makeEvent(b.type, b.deck, noteOn);
                return 1;
            }
        }
        return 0;
    }

    if (kind == 0xB0) {
        switch (d1) {
            case 0x20: {
                int16_t d = relative(d2);
                out[0] = makeEvent(Type::Jog, DeckA, false, kInvertJog ? -d : d);
                return 1;
            }
            case 0x21: {
                float p = d2 / 127.0f;
                float pos = (d2 == 63 || d2 == 64) ? 0.5f : (kInvertPitch ? 1.0f - p : p);
                out[0] = makeEvent(Type::TempoFader, DeckA, false, 0, pos);
                return 1;
            }
            case 0x37:
                out[0] = makeEvent(Type::Browse, DeckAny, false, relative(d2));
                return 1;
            case 0x36:
                out[0] = makeEvent(Type::BeatJump, DeckA, false, relative(d2) * (shiftHeld_ ? 4 : 1));
                return 1;
            case 0x35:
                out[0] = makeEvent(Type::CueCall, DeckA, false, relative(d2) > 0 ? 1 : -1);
                return 1;
            default:
                return 0;
        }
    }
    return 0;
}

int Decoder::decodeUsbPacket(const uint8_t p[4], Event* out, int max)
{
    const uint8_t cin = p[0] & 0x0F;
    if (cin != 0x8 && cin != 0x9 && cin != 0xB) return 0;
    return decode(p[1], p[2], p[3], out, max);
}

void Decoder::syncLeds(const LedState& st)
{
    if (firstSync_ || st.playing != lastSt_.playing)       sendLed(activeCh_, 0x1B, st.playing);
    if (firstSync_ || st.cued != lastSt_.cued)             sendLed(activeCh_, 0x1C, st.cued);
    if (firstSync_ || st.synced != lastSt_.synced)         sendLed(activeCh_, 0x1D, st.synced);
    if (firstSync_ || st.loopActive != lastSt_.loopActive) sendLed(activeCh_, 0x16, st.loopActive);
    if (firstSync_ || st.quantize != lastSt_.quantize)     sendLed(activeCh_, 0x13, st.quantize);
    if (firstSync_ || st.keyLock != lastSt_.keyLock)       sendLed(activeCh_, 0x12, st.keyLock);
    if (firstSync_ || st.slip != lastSt_.slip)             sendLed(activeCh_, 0x11, st.slip);
    if (firstSync_ || st.reverse != lastSt_.reverse)       sendLed(activeCh_, 0x10, st.reverse);

    static const uint8_t kHcNotes[8] = {0x09, 0x08, 0x07, 0x06, 0x0E, 0x0D, 0x0C, 0x0B};
    for (int i = 0; i < 8; i++) {
        bool on  = (st.hotCues >> i) & 1;
        bool old = (lastSt_.hotCues >> i) & 1;
        if (firstSync_ || on != old) sendLed(activeCh_, kHcNotes[i], on);
    }
    lastSt_ = st;
    firstSync_ = false;
}

} // namespace kontrol_one
