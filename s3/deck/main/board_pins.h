// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The board's pin header, picked at build time: idf.py -DS3_BOARD=fnk0104 (default ws146).
#if defined(BOARD_FNK0104)
#include "board_fnk0104.h"
#else
#include "board_ws146.h"
#endif
#ifndef SD_WIDTH
#define SD_WIDTH 1
#endif
