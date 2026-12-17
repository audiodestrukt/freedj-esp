// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The loaded track's media (the USB stick or the SD card), or with nothing
// loaded the stick while it has a rekordbox export, served read-only
// over NFSv2 on UDP the way a Pro DJ Link player serves its USB: portmap on
// UDP 111, mountd v1 and nfsd v2 (both on UDP 2049), the media exported as
// "/C/", names on the wire in UTF-16LE. A peer that has our status's track
// ID reads our export.pdb, finds the track's path in it, and reads the file
// and its analysis from here: freedj-3000's FOLLOW and LINK loads do, and so
// Overdeck's `follow = N` mirrors this deck. Nothing listens on the dbserver
// port (TCP 12523), so lwIP resets a peer's connection and it falls back to
// the export at once. Ported from cdj2000/main/nfsd.cpp (which reads FAT by
// cluster); here files go through the VFS by path. RFC 1057, RFC 1094.
#include <stdint.h>

namespace nfsd {
void begin();                    // after net::begin(); a task on core 0
// The media root to export ("/usb", "/sdcard"); nullptr or "" serves nothing.
// Handles given out before a change go stale.
void setRoot(const char* root);
// One line for the status report: requests served, bytes read.
void summary(char* out, int n);
} // namespace nfsd
