#pragma once

#include "Utility.h"
#include "Config.h"
#include "esp_err.h"

// Converts Intensity(x, y) into a colored heatmap.
class Heatmap{        
    public:
        // Assumes 0 <= Intensity(x, y) <= 1. 
        void overlay(Utility::PointerWrapper2D<uint16_t> img, const Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX>& intensity);
}; 