# SPDX-FileCopyrightText: 2026 Dan Newcome
# SPDX-License-Identifier: GPL-3.0-or-later
# ui/ is plain C++ (no ESP-IDF): host/ builds the same files into PNG previews.
if(S3_BOARD STREQUAL "fnk0104")
    # bring-up only: SD + rekordbox listing, I2C probe (no screen or deck yet)
    idf_component_register(
        SRCS "bringup_fnk0104.cpp" "sd.cpp" "../../../p4/deck/main/rekordbox.cpp"
        INCLUDE_DIRS "." "../../../p4/deck/main"
        REQUIRES esp_timer esp_driver_i2c esp_driver_gpio esp_driver_sdmmc sdmmc fatfs)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BOARD_FNK0104=1)
    return()
endif()
idf_component_register(
    SRCS "main.cpp" "board.cpp" "sd.cpp" "../../../p4/deck/main/rekordbox.cpp" "ui/rgfx.cpp" "ui/round_ui.cpp" "ui/fonts.cpp"
    INCLUDE_DIRS "." "ui" "../../../p4/deck/main"
    REQUIRES nano esp_timer esp_partition esp_driver_i2s esp_driver_i2c esp_driver_gpio esp_driver_spi
             esp_driver_ledc esp_lcd esp_driver_sdmmc sdmmc fatfs)
# The UI's drawing is float-heavy and the S3 has no hardware divide or sqrt: let the compiler
# use reciprocals and the FPU's approximations there (only these files; never the audio path).
set_source_files_properties("ui/rgfx.cpp" "ui/round_ui.cpp" PROPERTIES COMPILE_OPTIONS "-ffast-math")
