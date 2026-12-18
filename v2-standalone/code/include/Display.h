#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "Utility.h"

// This class is for SPI ST7789 panel only.
class LGFX_ST7789 : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789  _panel_instance;
    lgfx::Bus_SPI       _bus_instance;

public:
    LGFX_ST7789();
};

class Display{
private:
    LGFX_ST7789 tft_;
public:
    esp_err_t init();

    // Sends the image (assuming RGB565 format and same endianness as the core) to the display with DMA, only if the image matches the same dimension as the display.
    esp_err_t update(Utility::PointerWrapper2D<uint16_t> img);
};
