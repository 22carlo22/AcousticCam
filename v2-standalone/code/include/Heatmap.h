#pragma once

#include "Utility.h"
#include "Config.h"
#include "esp_err.h"

class Heatmap{        
    public:
        class BilinearCell{
            public:
                float weight;
                int n0;
                int n1; 
        };

        void overlay(Utility::PointerWrapper2D<uint16_t> img, const Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX>& intensity);
}; 