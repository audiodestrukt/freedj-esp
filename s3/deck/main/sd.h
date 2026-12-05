// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The board's microSD (1-bit SDMMC), mounted read-only at /sd.
namespace sd {
constexpr const char* kMount = "/sd";
bool begin();       // after board_init() (the expander holds D3 high)
}
