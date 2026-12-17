#pragma once

#include "driver/i2s.h" 
#include "Config.h"
#include "Utility.h"

class I2SAudio {
private:
    Utility::_1D<std::int32_t, 2*Config::Audio::samples> buf_i2s0_;
    Utility::_1D<std::int32_t, 2*Config::Audio::samples> buf_i2s1_;
    Utility::_2D<std::int32_t, 4, Config::Audio::samples> samples_;

public:
    esp_err_t init();
    Utility::_2D<std::int32_t, 4, Config::Audio::samples>& get_data();
};
