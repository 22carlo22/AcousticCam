#include "Mic.h"
#include <math.h>
#include "esp_dsp.h"


static Utility::_1D<float, Config::Audio::samples> hann;

esp_err_t Mic::init() {
    dsps_wind_hann_f32(hann.data(), hann.size());
    esp_err_t error = dsps_fft2r_init_fc32(NULL, Config::Audio::samples);
    if(error){
        return error;
    }

    return ESP_OK;
}

void Mic::update(const Utility::_1D<std::int32_t, Config::Audio::samples>& data) {
    // Apply FFT
    for(size_t i = 0; i < Config::Audio::samples; i++) {
        float sample = (float) data[i]; 
        sample *= hann[i];   
        phase[i][0] = sample;
        phase[i][1] = 0.0f;
    }
    dsps_fft2r_fc32(phase.data()->data(), phase.size());
    dsps_bit_rev_fc32(phase.data()->data(), phase.size());



    // Find Magnitude(k) and Phase(k).
    for (size_t i = 0; i < Config::Audio::samples; i++) {
        float real = phase[i][0];
        float imag = phase[i][1];
        mag[i] = sqrt(real * real + imag * imag) + Config::Beamform::epsilon;
        phase[i][0] /= mag[i];
        phase[i][1] /= mag[i];
    }
}
