// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Power-off for boards with a battery and no power switch (the Freenove S3 build): hold the
// deck's PLAY button 3 s without turning the jog (PLAY + jog browses the list), or BOOT 2 s,
// and a "Power off?" dialog comes up (jog picks OK, PLAY takes it); then the deck shuts the screen, touch, codec and amp down and the chip goes into deep sleep;
// PLAY or BOOT starts it again. The battery still feeds the regulators (no latch on the
// board): a switch in the battery lead is the real off.
// The hold doesn't power off by itself: it asks (takeRequest), the deck shows the
// "Power off?" dialog (ui::showPowerDialog), and confirm() powers off.
namespace power {
void begin();
void cancelHold();    // the jog turned while PLAY is held: that's browsing, not power-off
bool takeRequest();   // a hold went the distance since the last call: show the dialog
void confirm();       // power off now (the power task does it, once PLAY and BOOT are up)
}
