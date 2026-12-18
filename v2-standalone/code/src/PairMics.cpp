#include "PairMics.h"
#include <Arduino.h>


esp_err_t PairMics::init(Utility::_1D<size_t, 2> bandpass, float scalar){
    if(bandpass[0] > bandpass[1] || bandpass[1] >= Config::Audio::samples){
        return ESP_ERR_INVALID_ARG;
    }

    strict_freq_ = bandpass;
    size_t freq_size = (bandpass[1]-bandpass[0]+1);
    
    // Initialize the steering vector. 
    float* ptr = (float*) ps_malloc(sizeof(float)*Config::Beamform::resY*Config::Beamform::resX*freq_size*2);
    if(ptr == nullptr){
        return ESP_ERR_NO_MEM;
    }
    steering_.init(ptr, {Config::Beamform::resY, Config::Beamform::resX, freq_size, 2});
    offset_beamform_ = scalar/2; 
    const DelayT& delay = get_delay();
    for(size_t y = 0; y < Config::Beamform::resY; y++){
        for(size_t x = 0; x < Config::Beamform::resX; x++){
            for(size_t k = bandpass[0]; k <= bandpass[1]; k++){
                float phase = -2*M_PI*delay[y][x]*k/Config::Audio::samples;
                steering_.at(y, x, k-bandpass[0], 0) = cos(phase)*offset_beamform_;
                steering_.at(y, x, k-bandpass[0], 1) = sin(phase)*offset_beamform_;
            }
        }
    }

    return ESP_OK;
}

PairMics::DelayT& PairMics::get_delay(){
    if(is_delay_init_){
        return delay_;
    }

    for(size_t y = 0; y < delay_.size(); y++){
        for(size_t x = 0; x < delay_[0].size(); x++){
            float x1_diff = grid_[y][x][0]-mic1_.coord[0];
            float y1_diff = grid_[y][x][1]-mic1_.coord[1];
            float z1_diff = grid_[y][x][2]-mic1_.coord[2];

            float x2_diff = grid_[y][x][0]-mic2_.coord[0];
            float y2_diff = grid_[y][x][1]-mic2_.coord[1];
            float z2_diff = grid_[y][x][2]-mic2_.coord[2];

            float d1 = sqrt(x1_diff*x1_diff + y1_diff*y1_diff + z1_diff*z1_diff);
            float d2 = sqrt(x2_diff*x2_diff + y2_diff*y2_diff + z2_diff*z2_diff);
            delay_[y][x] = (d2-d1)*Config::Audio::freqHz/Config::Beamform::soundSpeedMps;
        }
    }
    
    is_delay_init_ = true;
    return delay_;
}

Utility::_1D<size_t, 2> PairMics::get_best_freq(){
    float max_delay = 0;
    const DelayT& delay = get_delay();
    for(size_t y = 0; y < delay.size(); y++){
        for(size_t x = 0; x < delay[0].size(); x++){
            max_delay = std::max(max_delay, delay[y][x]); 
        }
    }

    return {
        static_cast<size_t>(Config::Audio::samples / ((2+Config::Beamform::lowFreqCutoff)*max_delay)),
        static_cast<size_t>(Config::Audio::samples / (2*max_delay))
    };   
}



esp_err_t PairMics::add_beamform(Utility::PointerWrapper3D<float>& beamform, Utility::_1D<size_t, 2>  bandpass){
    bool is_filter_error = (
        bandpass[0] > bandpass[1] ||
        bandpass[1] >= Config::Audio::samples ||
        bandpass[0] < strict_freq_[0] ||
        bandpass[1] > strict_freq_[1]  
    );

    bool is_dimension_error = (
        beamform.shape[0] != steering_.shape[0] ||
        beamform.shape[1] != steering_.shape[1] ||
        beamform.shape[2] != steering_.shape[2]
    ); 
    
    
    if(is_filter_error || is_dimension_error){
        return ESP_ERR_INVALID_ARG;
    }

    // Cross specturm.
    memset(cross_spectrum_.data()->data(), 0, sizeof(cross_spectrum_));    
    for(size_t k = bandpass[0]; k <= bandpass[1]; k++){
        float real = mic1_.phase[k][0]*mic2_.phase[k][0] + mic1_.phase[k][1]*mic2_.phase[k][1];
        float imag = mic1_.phase[k][1]*mic2_.phase[k][0] - mic1_.phase[k][0]*mic2_.phase[k][1];
        cross_spectrum_[k][0] = real;
        cross_spectrum_[k][1] = imag;
    }

    // Beamform. 
    for(size_t y = 0; y < Config::Beamform::resY; y++){
        for(size_t x = 0; x < Config::Beamform::resX; x++){
            for(size_t k = strict_freq_[0]; k <= strict_freq_[1]; k++){
                size_t rel_k = k-strict_freq_[0];
                beamform.at(y,x,rel_k) += cross_spectrum_[k][0]*steering_.at(y,x,rel_k,0) - cross_spectrum_[k][1]*steering_.at(y,x,rel_k,1) + offset_beamform_;
            }
        }
    }

    return ESP_OK;
}