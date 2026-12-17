#pragma once

#include <cstdint>
#include <cmath>
#include "Utility.h"

namespace Config::Camera {
    // Pins.
    constexpr std::int8_t pwdnPin    = -1;  // -1 for disabled pins
    constexpr std::int8_t resetPin   = -1;
    constexpr std::int8_t xclkPin    = 15;
    constexpr std::int8_t sccbSdaPin = 4;
    constexpr std::int8_t sccbSclPin = 5;

    constexpr std::int8_t d7Pin = 16; 
    constexpr std::int8_t d6Pin = 17; 
    constexpr std::int8_t d5Pin = 18; 
    constexpr std::int8_t d4Pin = 12; 
    constexpr std::int8_t d3Pin = 10; 
    constexpr std::int8_t d2Pin = 8;  
    constexpr std::int8_t d1Pin = 9;  
    constexpr std::int8_t d0Pin = 11; 

    constexpr std::int8_t vsyncPin = 6; 
    constexpr std::int8_t hrefPin  = 7;  
    constexpr std::int8_t pclkPin  = 13; 

    constexpr std::size_t xclkFreqHz = 20000000;

    constexpr std::size_t bufCount = 3;

    constexpr std::size_t widthPx = 320;
    constexpr std::size_t heightPx = 240;

    // Sensor dimension. 
    constexpr float sensorWidthMm = 3.52;
    constexpr float focalLenMm    = 3.59;
    constexpr float focalPix = (static_cast<float>(widthPx) * focalLenMm) / sensorWidthMm;

    // Endianness of the image it produces.
    constexpr bool isBigEndian = true;
}

namespace Config::Display {
    // Pins.
    constexpr std::int8_t clkPin = 1;  
    constexpr std::int8_t dinPin = 2; 
    constexpr std::int8_t csPin  = 3;  
    constexpr std::int8_t dcPin  = 14;
    constexpr std::int8_t rstPin = 21; 
    constexpr std::uint32_t spiFreqHz    = 27000000;

    constexpr std::size_t widthPx = 320;
    constexpr std::size_t heightPx = 240;

    // The display used is hardwired as BGR. 
    constexpr bool isBgrOrder = true;

    // Change them accordingly if the display is flipped.
    constexpr bool mirrorHorizontal = false;
    constexpr bool mirrorVertical   = true; 

    // Actual rotation for the display driver.
    constexpr std::uint8_t rotation = 
        (mirrorHorizontal && mirrorVertical) ? 3 : // Both mirrors = 180° Inverted Landscape (320x240)
        mirrorHorizontal                     ? 5 : // Horizontal mirror only (320x240)
        mirrorVertical                       ? 7 : // Vertical mirror only (320x240)
        1;                                         // Standard Landscape (320x240)
}

namespace Config::Audio {
    // Pins.
    constexpr std::int8_t sckPin = 39; 
    constexpr std::int8_t wsPin  = 40; 
    constexpr std::int8_t sd1Pin = 41; // for Mics 1 & 2 (I2S_NUM_0)
    constexpr std::int8_t sd2Pin = 42; // for Mics 3 & 4 (I2S_NUM_1)

    // Sampling.
    constexpr std::uint32_t freqHz  = 30000; // INMP441 is capped up to 15kHz. By Nyquist rate, sampling rate should be 30kHz.
    constexpr std::size_t   samples = 1024;  // Must be a power of 2. 
    constexpr std::size_t bufCount = 5;

    
    constexpr Utility::_2D<float, 4, 3> micCoordsM{
        {{0.03f, 0.02f, 0.0f},  // Coord. M1
        {-0.03f, 0.02f, 0.0f},  // Coord. M2
        {0.03f, -0.03f, 0.0f},  // Coord. M3
        {-0.03f, -0.03f, 0.0f}} // Coord. M4
    };

}

namespace Config::RotaryEncoder{
    constexpr std::int8_t aPin = 48;
    constexpr std::int8_t bPin = 47;
    constexpr std::int8_t swPin = 45; 

    // Debouncer is timer-based.
    constexpr std::size_t tickMs = 1;      
    constexpr std::size_t debounceTick = 5;  

    constexpr std::size_t queueSize = 20;
}

namespace Config::Beamform{
    constexpr float soundSpeedMps = 343.0;

    // The distance of the sound source relative to the camera. Only makes a difference if the distance is short.
    constexpr float sourceDistanceM = 0.5;

    // Range [0, 1]. Heatmap settings. 
    constexpr float quality = 0.12;         
    constexpr float alphaHeatmap = 0.4;     
    constexpr std::size_t resX = static_cast<std::size_t>(Camera::widthPx*quality);
    constexpr std::size_t resY = static_cast<std::size_t>(Camera::heightPx*quality);
    // Change them accordingly if the heatmap is flipped.
    constexpr bool mirrorHorizontal = false;
    constexpr bool mirrorVertical   = true; 

    // Range [0, 1]. Beamform param default values.
    constexpr float smooth = 0.9;
    constexpr float blob = 0.9;
    constexpr float peak = 0.5;
    constexpr bool clean = false;

    // Increase this if you want to detect lower frequency (or broaden the frequency range). Note it may increase the "blurry" effect of the heatmap, and may decrease fps. Range [0, inf].
    constexpr float lowFreqCutoff = 2; 


    // Helper functions to convert between "Hz" and frequency bin "k"
    constexpr float epsilon = 1e-7;
    constexpr float to_hz(size_t k){
        return static_cast<float>(1.0f * k * Audio::freqHz / Audio::samples);
    }

    constexpr size_t to_k(float hz){
        return static_cast<size_t>(std::round(hz * Audio::samples / Audio::freqHz));
    }
}

namespace Config::Menu{
    constexpr std::size_t x = 0, y = 0;
    constexpr float size = 2;
    constexpr std::size_t rotation = 4; 
    constexpr unsigned long inactiveTimeoutMs = 5000; 

    constexpr std::size_t freqRangeStepHz = 100;

    constexpr float blobMin = 0.1, blobMax = 0.95;
    constexpr float blobStep = 0.05;

    constexpr float smoothMin = 0.1, smoothMax = 0.95;
    constexpr float smoothStep = 0.05;

    constexpr float peakMin = 0.1, peakMax = 0.95;
    constexpr float peakStep = 0.05;
    
}