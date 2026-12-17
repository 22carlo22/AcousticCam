#include "ArrayMics.h"
#include <cstring>
#include "esp_dsp.h"
#include <Arduino.h>


esp_err_t ArrayMics::init(){

    // Use averaging to find the best frequency range.
    best_freq = {0,0};
    for(size_t i = 0; i < pairs_.shape; i++){
        Utility::_1D<size_t, 2> freq = pairs_.at(i)->get_best_freq();
        best_freq[0] += freq[0];
        best_freq[1] += freq[1];
    }

    best_freq[0] /= pairs_.shape;
    best_freq[1] /= pairs_.shape;

    // Initialize PairMics objects. 
    for(size_t i = 0; i < pairs_.shape; i++){
        // All pairs will equally contribute to the overall Beamform(x, y, k).
        esp_err_t err = pairs_.at(i)->init(best_freq, 1.0/pairs_.shape);
        if(err){
            return err;
        }
    }

    // Allocate SmoothBeamform(x, y, k) in PSRAM. This will represent the smooth version (ie. low-pass filtered) of the Beamform(x, y, k).
    size_t freq_size = (best_freq[1]-best_freq[0]+1);
    float* ptr = (float*) ps_malloc(sizeof(float)*Config::Beamform::resY*Config::Beamform::resX*freq_size);
    if(ptr == nullptr){
        return ESP_ERR_NO_MEM;
    }
    smooth_beamform_.init(ptr, {Config::Beamform::resY, Config::Beamform::resX, freq_size});
    memset(smooth_beamform_.ptr, 0, smooth_beamform_.shape[0]*smooth_beamform_.shape[1]*smooth_beamform_.shape[2]*sizeof(float));

    return ESP_OK;
}

Utility::PointerWrapper3D<float> ArrayMics::alloc_beamform(){
    Utility::PointerWrapper3D<float> beamform;
    size_t freq_size = (best_freq[1]-best_freq[0]+1);
    float* ptr = (float*) ps_malloc(sizeof(float)*Config::Beamform::resY*Config::Beamform::resX*freq_size);
    beamform.init(ptr, {Config::Beamform::resY, Config::Beamform::resX, freq_size});
    return beamform;
}

esp_err_t ArrayMics::update_beamform(Utility::PointerWrapper3D<float> beamform, Utility::_1D<size_t, 2U> bandpass){
    memset(beamform.ptr, 0, beamform.shape[0]*beamform.shape[1]*beamform.shape[2]*sizeof(float));
    for(size_t i = 0; i < pairs_.shape; i++){
        esp_err_t err = pairs_.at(i)->add_beamform(beamform, bandpass);
        if(err){
            return err;
        }
    }

    return ESP_OK;
}

esp_err_t ArrayMics::integrate(Utility::PointerWrapper3D<float> beamform, Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX>& intensity, float blob, float smooth, bool clean, float peak){
    bool is_dimension_err = (
        beamform.shape[0] != smooth_beamform_.shape[0] || 
        beamform.shape[1] != smooth_beamform_.shape[1] || 
        beamform.shape[2] != smooth_beamform_.shape[2] || 
        beamform.shape[0] != intensity.size() ||
        beamform.shape[1] != intensity[0].size()
    );

    if(is_dimension_err){
        return ESP_ERR_INVALID_ARG;
    }


    // States for Clean algorithm
    memset(freq_weight_.data(), 0, sizeof(freq_weight_));  
    float max_intensity_weight = Config::Beamform::epsilon; 
    std::array<size_t, 2> max_intensity_coord{}; 


    // Actual Integration
    for(size_t y = 0; y < beamform.shape[0]; y++){
        for(size_t x = 0; x < beamform.shape[1]; x++){ 
            
            intensity[y][x] = 0;

            for(size_t k = 0; k < beamform.shape[2]; k++){

                // Apply blob control; reduce the blurry effect produce by lower frequency.
                beamform.at(y, x, k) = std::max(0.0f, (beamform.at(y, x, k)-blob));
                beamform.at(y, x, k) /= (1-blob+Config::Beamform::epsilon);
                
                // Apply smoothing filter
                smooth_beamform_.at(y, x, k) = smooth_beamform_.at(y, x, k) * smooth + beamform.at(y, x, k) * (1 - smooth);
                
                intensity[y][x] += smooth_beamform_.at(y, x, k); 

                // For Clean. 
                freq_weight_[k] = std::max(freq_weight_[k], smooth_beamform_.at(y, x, k));
            }
            

            // For Clean. Location of the dominant sound.
            if(max_intensity_weight < intensity[y][x]){
                max_intensity_weight = intensity[y][x]; 
                max_intensity_coord = {x, y};
            }
        }
    }

    // Actual Clean algorithm. 
    if(clean){
        // Compute Decay(k), scaling the decay rate proportionally to frequency contribution to the dominant sound source.
        for(size_t k = 0; k < beamform.shape[2]; k++){
            float decay = freq_weight_[k]-smooth_beamform_.at(max_intensity_coord[1], max_intensity_coord[0], k);
            decay /= freq_weight_[k]+Config::Beamform::epsilon;
            freq_weight_[k] = decay; 
        }

        // Answers the question: "what can I else hear if i remove the dominant sound?".
        max_intensity_weight = Config::Beamform::epsilon; 
        for(size_t y = 0; y < beamform.shape[0]; y++){
            for(size_t x = 0; x < beamform.shape[1]; x++){ 
                intensity[y][x] = 0;
                for(size_t k = 0; k < beamform.shape[2]; k++){
                    intensity[y][x] += smooth_beamform_.at(y, x, k)*freq_weight_[k]; 
                }
                max_intensity_weight = std::max(max_intensity_weight, intensity[y][x]); 
            }
        }
    }
    
    // Normalize Intensity(x, y) to have range of [0, 1]. Remove any weak sound sources as well.
    float* ptr_intensity = intensity.data()->data();
    for(size_t i = 0; i < sizeof(intensity)/sizeof(intensity[0][0]); i++){
        ptr_intensity[i] /= max_intensity_weight;
        ptr_intensity[i] = std::max(0.0f, ptr_intensity[i] - peak);
        ptr_intensity[i] /= (1.0f-peak + Config::Beamform::epsilon);
    }
    
    return ESP_OK;
}