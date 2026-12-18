#pragma once

#include "Utility.h"
#include "Config.h"
#include "esp_err.h"

// Converts a data from time domain to frequency domain. Magnitude and phase can be accessed.
class Mic {
    public:
        const Utility::_1D<float, 3> coord;

        // Must be aligned to meet the esp-dsp requirement.
        __attribute__((aligned(16))) Utility::_1D<float, Config::Audio::samples> mag; 
        __attribute__((aligned(16))) Utility::_2D<float, Config::Audio::samples, 2> phase; 

        Mic(Utility::_1D<float, 3> c): coord(c){}; 

        // Must be initialize only once for all objects.
        static esp_err_t init();

        void update(const Utility::_1D<std::int32_t, Config::Audio::samples>& data);

};
