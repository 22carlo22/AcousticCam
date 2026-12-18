#pragma once

#include "Mic.h"
#include "Config.h"
#include "Utility.h"
#include "Scanner.h"

// Computes Beamform(x, y, k) from a given two mics.
class PairMics{
    public:

        PairMics(const Mic& m1, const Mic& m2, const Scanner::GridT& grid): mic1_(m1), mic2_(m2), grid_(grid), is_delay_init_(false){}

        // bandpass: bin frequency range it is going to be detecting. 
        // scalar: how much it will contribute to the shared Beamform(x, y, k).
        esp_err_t init(Utility::_1D<size_t, 2> bandpass, float scalar = 1.0f);
        
        // Beamform(x, y, k) += Beamform_m1_m2(x, y, k) * Bandpass(k). Beamform is PHAT; only uses the phase information. 
        esp_err_t add_beamform(Utility::PointerWrapper3D<float>& beamform, Utility::_1D<size_t, 2>  bandpass);

        // Returns the best frequency range that can be detected based on the two mics location.
        Utility::_1D<size_t, 2> get_best_freq();

    private: 
        const Mic& mic1_;
        const Mic& mic2_;
        const Scanner::GridT& grid_;

        Utility::PointerWrapper4D<float> steering_;    
        Utility::_2D<float, Config::Audio::samples, 2> cross_spectrum_;
        float offset_beamform_;

        using DelayT = Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX>;
        DelayT& get_delay();    // Calculates TDOA
        DelayT delay_;
        bool is_delay_init_;   // Theoretical delay is only computed once; no need to compute it again as this is computationally expensive.

        // Calculation is bounded by this strict frequency range.
        Utility::_1D<size_t, 2> strict_freq_;



    
};