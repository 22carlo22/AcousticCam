#pragma once

#include "PairMics.h"
#include "Utility.h"
#include "Config.h"


// Generates Intensity(x, y).
class ArrayMics{
    private:
        Utility::PointerWrapper3D<float> smooth_beamform_;
        Utility::PointerWrapper1D<PairMics*> pairs_; 

        // Used to temporarily store the decay of the Clean algorithm.
        std::array<float, Config::Audio::samples> freq_weight_;

    public:
        // Best bin frequency range for the mic array. It will only do calculations in this range to avoid spatial aliasing and cloudy heatmap, as well as to not exhaust the volatile memory.
        Utility::_1D<size_t, 2> best_freq;

        template <size_t N>
        ArrayMics(PairMics* (&pairs)[N]){
            pairs_.init(pairs, N);
        };
        
        esp_err_t init();

        // Integrate all k in Beamform(x, y, k) => Intensity(x, y). Range is [0, 1].
        esp_err_t integrate(
            Utility::PointerWrapper3D<float> beamform, 
            Utility::_2D<float, Config::Beamform::resY,
            Config::Beamform::resX>& intensity, 
            float blob = Config::Beamform::blob, 
            float smooth = Config::Beamform::smooth, 
            bool clean = Config::Beamform::clean,
            float peak = Config::Beamform::peak
        );

        // Reserves memory for the Beamform(x, y, k) in PSRAM. Memory size is based on the best frequency range to be detected. 
        Utility::PointerWrapper3D<float> alloc_beamform();
        
        // (Beamform_m1_m2(x, y, k) + Beamform_m1_m3(x, y, k) + ... ) / N_pair * Bandpass(k) => Beamform(x, y, k)
        esp_err_t update_beamform(Utility::PointerWrapper3D<float> beamform, Utility::_1D<size_t, 2> bandpass);
};