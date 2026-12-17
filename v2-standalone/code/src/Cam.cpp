#include "Cam.h"
#include "Config.h"
#include <Arduino.h>

esp_err_t Cam::init() {

    camera_config_t config{};
    
    // PWM channel/timer used to drive the camera's XCLK pin.
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    
    // 8-bit parallel data bus pins.
    config.pin_d0 = Config::Camera::y2Pin;
    config.pin_d1 = Config::Camera::y3Pin;
    config.pin_d2 = Config::Camera::y4Pin;
    config.pin_d3 = Config::Camera::y5Pin;
    config.pin_d4 = Config::Camera::y6Pin;
    config.pin_d5 = Config::Camera::y7Pin;
    config.pin_d6 = Config::Camera::y8Pin;
    config.pin_d7 = Config::Camera::y9Pin;
    
    // Clock, sync, and I2C/SCCB control pins.
    config.pin_xclk = Config::Camera::xclkPin;
    config.pin_pclk = Config::Camera::pclkPin;
    config.pin_vsync = Config::Camera::vsyncPin;
    config.pin_href = Config::Camera::hrefPin;
    config.pin_sccb_sda = Config::Camera::siodPin;
    config.pin_sccb_scl = Config::Camera::siocPin;
    config.pin_pwdn = Config::Camera::pwdnPin;
    config.pin_reset = Config::Camera::resetPin;
    
    config.xclk_freq_hz = Config::Camera::xclkFreqHz;       
    config.frame_size = FRAMESIZE_QVGA;   
    config.pixel_format = PIXFORMAT_RGB565;

    // Grab only when consumer is ready rather than queuing stale frames.
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM; 
    config.fb_count = Config::Camera::bufCount;                     // Double-buffered queue to prevent frame tearing/drops
    
    // Initialize ESP camera hardware driver
    esp_err_t error = esp_camera_init(&config);
    if (error) {
        return error;
    }

    return ESP_OK;
}

Cam::Frame* Cam::request(){
    camera_fb_t *fb = esp_camera_fb_get();
    if(fb == nullptr){
        return nullptr;
    }
    return new Cam::Frame(fb);
}


void Cam::Frame::convert_to_host(){
    if(frame_is_big_endian_ != host_is_big_endian_){
        swap_bytes();
        frame_is_big_endian_ = !frame_is_big_endian_;
    }
}


void Cam::Frame::convert_to_network(){
    if(!frame_is_big_endian_){
        swap_bytes();
        frame_is_big_endian_ = true;
    }
}

void Cam::Frame::swap_bytes(){
    size_t total_pixels = data.shape[0] * data.shape[1];
    for(size_t i = 0; i < total_pixels; ++i){
        data.ptr[i] = __builtin_bswap16(data.ptr[i]);
    }
}

