// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The deck's output as an AES67-style RTP stream, for a networked mixer
// (freedj-overdeck's net_input): L24 stereo, payload type 96, 192-frame
// packets (4.35 ms), unicast to a host. With no port (0) it goes to
// 5002 + 2 x our Link player number (player 2 on 5006), where Overdeck's
// net_input = "auto" listens for each player. As freedj-xdj's aes67.cpp
// (the XDJ-1000MK2 firmware), so the mixer treats both alike.
//
// The rate is the DAC's, 44100, NOT AES67's mandatory 48 kHz: RTP in AES67's
// shape, and the receiver has to be told 44100 (Overdeck: sample_rate = 44100,
// as for the XDJs). The audio task taps every block it sends the DAC, silence
// included, so the RTP clock is the DAC's clock and never stops.
//
// While it sends, the deck's own output (the codec) is muted; N0 brings it back.
//
// The destination is kept in NVS ("aes67"/"ip", "port"): set it once from the
// serial console with N, e.g. "N192.168.68.68" + Enter (port by player
// number), "N192.168.68.68:5004", or "N0" to stop.
//
// A desktop listener (GStreamer), player 2's port:
//   gst-launch-1.0 udpsrc port=5006 caps="application/x-rtp,media=audio,clock-rate=44100,
//     encoding-name=L24,channels=2,payload=96" ! rtpjitterbuffer latency=100 ! rtpL24depay
//     ! audioconvert ! audioresample ! autoaudiosink
#include <stddef.h>
#include <stdint.h>

namespace aes67 {
void begin(uint32_t rate);                  // loads the saved destination; a task on core 0
// ip in network byte order, 0 stops; port 0: by player number. Saved.
void start(uint32_t ip, uint16_t port);
// "a.b.c.d[:port]" or "0"; false if it doesn't parse.
bool startFrom(const char* text);
void tap(const int16_t* lr, size_t frames); // audio task: interleaved 16-bit stereo, as the DAC gets it
bool running();
void summary(char* out, int n);             // destination, packets, drops
} // namespace aes67
