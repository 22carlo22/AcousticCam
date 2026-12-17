#include "Display.h"
#include "Config.h"

LGFX_ST7789::LGFX_ST7789() {
    {
        auto cfg = _bus_instance.config();
        cfg.spi_host = SPI3_HOST;          
        cfg.spi_mode = 0;
        cfg.freq_write = Config::Display::spiFreqHz;
        cfg.freq_read  = 16000000;
        cfg.pin_sclk = Config::Display::clkPin;
        cfg.pin_mosi = Config::Display::dinPin;
        cfg.pin_miso = -1;
        cfg.pin_dc   = Config::Display::dcPin;
        _bus_instance.config(cfg);
        _panel_instance.setBus(&_bus_instance);
    }

    {
        auto cfg = _panel_instance.config();
        cfg.pin_cs           = Config::Display::csPin;
        cfg.pin_rst          = Config::Display::rstPin;
        cfg.pin_busy         = -1;

        // widthPx and heightPx is the dimension in landscape, but the driver use portrait orientation initially, so we swap the values here.
        cfg.panel_height     = Config::Display::widthPx;
        cfg.panel_width      = Config::Display::heightPx;
        cfg.offset_x         = 0;
        cfg.offset_y         = 0;
        cfg.invert           = true;

        cfg.rgb_order        = !Config::Display::isBgrOrder;      
        _panel_instance.config(cfg);
    }

    setPanel(&_panel_instance);
}

esp_err_t Display::init() {
    if(!tft_.init()){
        return ESP_FAIL;
    }

    tft_.setRotation(Config::Display::rotation);    

    return ESP_OK;
}

// Sends the image to the display with DMA, only if the image matches the same dimension as the display. The image is assumed to be in RGB565 format.
esp_err_t Display::update(Utility::PointerWrapper2D<uint16_t> img) {
    if(img.shape[0] != tft_.height() || img.shape[1] != tft_.width()){
        return ESP_ERR_INVALID_ARG;
    }

    tft_.startWrite();
    tft_.pushImageDMA(0, 0, img.shape[1], img.shape[0], reinterpret_cast<lgfx::rgb565_t*>(img.ptr));
    tft_.waitDMA();
    tft_.endWrite();

    return ESP_OK;
}       