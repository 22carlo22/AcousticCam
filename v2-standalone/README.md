<img width="3472" height="2754" alt="PXL_20261209_190524777" src="https://github.com/user-attachments/assets/3d22bae7-f6f4-4e57-aa3e-a94f60d344d2" /># Description 
Unlike Version 1, which relies on a Python script on an external device for heavy processing, Version 2 runs all calculations directly on the ESP32-S3—making it a portable, standalone acoustic camera. Right now, the hardware is hand-soldered, though I might design a custom PCB in the future.

# Quick Navigation

(Navigation here)

# Results
1. MP3 player and an earbud. Identifying which one is producing the higher frequency.

https://github.com/user-attachments/assets/24f99fed-60e8-41b0-b067-5f120f2ecfae

2. MP3 player. Uncovering weak sound sources like echo.

https://github.com/user-attachments/assets/af37fe66-7e66-486c-997d-5768c015a9e1

3. Simple Tapping. Detecting transient but periodic sound. 

https://github.com/user-attachments/assets/f2aec61b-622c-47ab-98b0-568282a847b0

4. Vacuum Roomba. A moving source.

https://github.com/user-attachments/assets/679f1474-d91b-4060-bb7e-74cd026f24e4

5. Electric Shaver. Mechanical vibration.

https://github.com/user-attachments/assets/36513254-7afe-4839-9fa8-cda1f772dea1

# About the Parameters
You can tune the device through a menu of configurable parameters to adapt to different environments. Each parameter is described below.

## Freq (Hz)
Every sound source has a characteristic frequency profile. If the user knows a source's dominant frequencies, it can be isolated and ignore other noises since this feature acts as a bandpass filter. 

<img width="299" height="113" alt="Screenshot 2026-12-17 141428" src="https://github.com/user-attachments/assets/1a5988d8-402d-44a6-b95f-a5bc1b4170f9" />

## Blob
With only four microphones, low frequencies naturally produce a blurry heatmap. The Blob parameter helps trim this excess blur.

<img width="296" height="119" alt="Screenshot 2026-12-17 141525" src="https://github.com/user-attachments/assets/c2b25741-24a3-47ca-b6a4-c568dfe1d290" />

## Clean
It's stripping away that interference to reveal the localized sources underneath. Put simply, it answers the question: "If I remove the dominant sound, what else can I hear?" 

<img width="300" height="123" alt="Screenshot 2026-12-17 141556" src="https://github.com/user-attachments/assets/54cf5568-c166-4daa-9545-673da174aa1d" />

## Smooth
Room echoes and background noise can make the heatmap jump around. Applying a smoothing filter reduces flicker and keeps the display steady on continuous sounds. 

<img width="298" height="107" alt="Screenshot 2026-12-17 141635" src="https://github.com/user-attachments/assets/32bcd7b3-baa5-46c7-98c1-2becf2783482" />

## Peak
This parameter is for visuals. It filters out faint sounds and further reduces heatmap area; increasing it lets the device display only dominant sounds. 

<img width="300" height="115" alt="Screenshot 2026-12-17 141704" src="https://github.com/user-attachments/assets/d86a13d0-2a59-4515-8f6d-454cd4baada1" />

# Architecture
## Hardware 
<img width="3135" height="2290" alt="PXL_20261209_190535730" src="https://github.com/user-attachments/assets/ce7ed816-d6de-45f8-aaa0-00e692273515" />

<img width="3472" height="2754" alt="PXL_20261209_190524777" src="https://github.com/user-attachments/assets/f625812a-d528-4f2f-8c6e-8b904c36f2e6" />

Processing is handled by the ESP32-S3, a dual-core SoC with 8MB of PSRAM, DMA, and hardware floating-point support—features that are crucial for computationally expensive, memory-hungry beamforming. Aside from this processor, four external components make up the device:

1. Array Mics: Four INMP441 mics capture sound simultaneously using the ESP32-S3's two independent I2S peripherals. Synchronization is achieved using a master-slave configuration, where one I2S peripheral shares its clock with the other. Because the ESP32-S3 is a 3.3V processor, the mics are powered directly from the 3.3V MCU supply to avoid damaging its pins.

<img width="929" height="539" alt="i2s" src="https://github.com/user-attachments/assets/d739cedd-7215-4b4d-91bc-18a7c762319c" />

2. Waveshare 2inch LCD Display: Image data is sent to the display over an SPI peripheral. Notice that the display is powered from the 5V supply rather than the MCU supply because the 3.3V rail has limited current capacity; with four mics already connected, powering the display from 3.3V could cause instability or prevent it from turning on.

<img width="827" height="383" alt="lcd" src="https://github.com/user-attachments/assets/9ecceb66-eafc-4b17-96a0-c298704270ee" />

3. Rotary encoder: Tthe ESP32-S3 reads the encoder through GPIO pins configured with internal pull-up resistors. Because the signals can float at times, enabling the internal pull-up resistors is crucial.

<img width="527" height="215" alt="rotary-encoder" src="https://github.com/user-attachments/assets/694fe4a3-a740-4c46-a992-2e52d1ab8871" />

4. OV3660 camera: Images from the camera are sent to the ESP32-S3 through its dedicated built-in camera interface hardware (i.e., DVP).

## Software
The software pipeline is shown below. To take full advantage of the MCU's throughput, the workload is evenly distributed between Core 0 and Core 1. Data is passed between stages using a double-buffering scheme built on FreeRTOS queues.

<img width="562" height="352" alt="Acoustic Audio drawio (2)" src="https://github.com/user-attachments/assets/946e594a-2938-446b-9675-00b5f6756094" />

Data flows as follows:
1. Core 0 (FFT and beamforming): Audio from the two I2S interfaces is converted to the frequency domain in Mic.cpp and passed to beamforming routines in PairMics.cpp and ArrayMic.cpp via beamform(). The output is a 3D beamform matrix B(x,y,f) with values from 0 to 1, representing confidence that sound at frequency f originates from coordinate (x,y).
2. Core 1 (Integration, overlay, and UI): The beamform matrix and camera frame captured via DVP are passed to Core 1. ArrayMic.cpp integrates the matrix via integrate() to produce a 2D sound-energy map I(x,y). Heatmap.cpp converts this I(x,y) to color and overlay it onto the camera frame. Core 1 also handles MenuUi.cpp and RotaryEncoder.cpp, outputting a QVGA frame in RGB565 format that Display.cpp transfers asynchronously to the screen using hardware SPI and DMA.

The cores, I2S, DVP, and SPI run in parallel. Because heavy computation lives on the two cores, boosting FPS comes down to optimizing code on Core 0 and Core 1. The following covers how:
- Standard beamforming processes frequencies up to the Nyquist limit—here 15 kHz, matching the upper detection range of the INMP441 microphone. Processing the full band is expensive and hurts heatmap quality: microphone spacing limits accurate spatial estimation to a narrower band: lower frequencies make the heatmap blurrier, while higher frequencies cause spatial aliasing and phantom sources.. The firmware automatically picks an optimal band—here 2 kHz to 4 kHz. Narrowing the span from 15 kHz to a 2 kHz bandwidth cuts frequency-domain computation by 7.5x, reducing execution time on both cores.
- Computing steering vectors (or theoretical phases) per frequency and coordinate requires trigonometric functions, which adds heavy overhead inside tight 3D loops. Using the ESP32's PSRAM, the firmware precomputes them into a look-up table (LUT), replacing trig calls in the inner loop with simple floating-point additions and multiplications.
- Heatmap.cpp maps intensity values I(x,y) to RGB565 colors. A naive approach uses if/else branches for color thresholds and linear interpolation to scale channel brightness, which can trigger branch mispredictions or pipeline stalls inside tight pixel loops. Precomputing the color map into a PSRAM LUT removes runtime branching and interpolation per pixel, so each core can look up RGB565 values directly from I(x,y).

# Problems Encountered


# Current Issue

# Usage of AI


