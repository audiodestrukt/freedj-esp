// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Battery gauge and charging indicator (the Freenove S3 build: a LiPo on JP1, a TP4054 charger
// fed from USB). The level comes from the battery voltage on BAT_ADC (a 1:2 divider). Charging:
// the TP4054's CHRG pin (open drain, low while charging) is not wired to the S3 on the stock
// board; a wire from it to BAT_CHRG (GPIO3, expansion socket pin 2) makes the bolt exact. Without
// the wire it's a guess: a USB host on the S3's own port, a sudden step up in the voltage, or the
// voltage climbing for two minutes. The voltage moves with the current (the charger pushes it up,
// the deck's load pulls it down), so the % comes from an open-circuit estimate (the plug-in step,
// measured, split between the two) and only falls on battery and only rises while charging.
// Other builds have no battery: read() says pct = -1.
#include "sdkconfig.h"

namespace battery {
struct Reading {
    int  mv = 0;             // battery voltage, filtered
    int  stepMv = 0;         // the plug-in step in use (measured, kept in NVS)
    int  pct = -1;           // 0..100; -1 = no battery (or no gauge on this build)
    bool charging = false;
    bool chrgWired = false;  // the CHRG pin has been seen low since boot: trusted from then on
};
#if CONFIG_IDF_TARGET_ESP32S3
void begin();                // after panel_gpio::begin() (they share ADC1)
Reading read();
#else
inline void begin() {}
inline Reading read() { return {}; }
#endif
} // namespace battery
