#include "Heatmap.h"
#include "esp_dsp.h"
#include <Arduino.h>

static constexpr Utility::_2D<float, UINT8_MAX+1, 3> generate_rgb_lut(){
    Utility::_2D<float, UINT8_MAX+1, 3> lut{};
    for(size_t i = 0; i < lut.size(); i++){
        float val = static_cast<float>(i) / (lut.size()-1);
        float r = 0;
        float g = 0;
        float b = 0;

        if(val < 0.25){
            val = val / 0.25;
            r = 0;
            g = 0;
            b = val;
        }
        else if(val < 0.5){
            val = (val - 0.25) / 0.25;
            r = 0;
            g = val;
            b = 1-val;
        }
        else if(val < 0.75){
            val = (val - 0.5) / 0.25;
            r = val;
            g = 1-val;
            b = 0;
        }
        else{
            val = (val - 0.75) / 0.25;
            r = 1;
            g = val;
            b = val;
        }

        lut[i][0] = r * ((1U << 5) - 1);
        lut[i][1] = g * ((1U << 6) - 1);
        lut[i][2] = b * ((1U << 5) - 1);
    }
    return lut;
}


void Heatmap::overlay(Utility::PointerWrapper2D<uint16_t> img, const Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX>& intensity){
    static constexpr Utility::_2D<float, UINT8_MAX+1, 3> rgb_lut = generate_rgb_lut();

    for(size_t y = 0; y < img.shape[0]; y++){
        for(size_t x = 0; x < img.shape[1]; x++){

            int heat_x = x * intensity[0].size() / img.shape[1];
            int heat_y = y * intensity.size() / img.shape[0]; 
            float weight = intensity[heat_y][heat_x]; 

            // Find the corresponding color based on the Intensity(x, y).
            uint8_t i = static_cast<uint8_t>(255.0f*weight);
            float heat_r = rgb_lut[i][0]; 
            float heat_g = rgb_lut[i][1];
            float heat_b = rgb_lut[i][2];

            // Overlay it with the image.
            uint16_t color = img.at(y, x);
            float img_r = static_cast<float>((color >> 11) & ((1U << 5) - 1));
            float img_g = static_cast<float>((color >> 5) & ((1U << 6) - 1));
            float img_b = static_cast<float>(color & ((1U << 5) - 1));
            float alpha = Config::Beamform::alphaHeatmap * weight;
            img_r = (1-alpha)*img_r + alpha*heat_r;
            img_g = (1-alpha)*img_g + alpha*heat_g;
            img_b = (1-alpha)*img_b + alpha*heat_b;

            img.at(y, x) = (static_cast<uint16_t>(img_r) << 11) | (static_cast<uint16_t>(img_g) << 5) | (static_cast<uint16_t>(img_b));
        }
    }

}