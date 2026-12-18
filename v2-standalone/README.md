# Description 
Unlike Version 1, which relies on a Python script on an external device for heavy processing, Version 2 runs all calculations directly on the ESP32-S3—making it a portable, standalone acoustic camera. Right now, the hardware is hand-soldered, though I might design a custom PCB in the future.

# Quick Navigation
-[How to Upload the Code](code/README.md)
-[Results](#results)
-[Configuring the Device](#configuring-the-device)
-[Hardware Diagram](#hardware)
-[Software Architecture](#sofwtware)
-[Problems Encountered](#problems-encountered)
-[Current Issues](#current-issues)
-[Math Stuff Used for Beamforming](../v1-prototype/code-python-script/README.md#how-does-it-work)

(Navigation here)

# Results
1. MP3 player + earbud: identifying which one is producing the higher frequency.

https://github.com/user-attachments/assets/24f99fed-60e8-41b0-b067-5f120f2ecfae

2. MP3 player: uncovering weak sound sources like echo.

https://github.com/user-attachments/assets/af37fe66-7e66-486c-997d-5768c015a9e1

3. Tapping: detecting transient but periodic sound. 

https://github.com/user-attachments/assets/f2aec61b-622c-47ab-98b0-568282a847b0

4. Vacuum roomba: detecting a moving source.

https://github.com/user-attachments/assets/679f1474-d91b-4060-bb7e-74cd026f24e4

5. Electric Shaver: detecting mechanical vibrations.

https://github.com/user-attachments/assets/36513254-7afe-4839-9fa8-cda1f772dea1

# Configuring the Device
You can tune the device through a menu of configurable parameters to adapt to different environments. Each parameter is described below.

## Freq (Hz)
Every sound source has a characteristic frequency profile. If the user knows a source's dominant frequencies, it can be isolated and ignore other noises since this feature acts as a bandpass filter. 

<img width="500" alt="Screenshot 2026-12-17 141428" src="https://github.com/user-attachments/assets/1a5988d8-402d-44a6-b95f-a5bc1b4170f9" />

## Blob
With only four microphones, low frequencies naturally produce a blurry heatmap. The Blob parameter helps trim this excess blur.

<img width="500" alt="Screenshot 2026-12-17 141525" src="https://github.com/user-attachments/assets/c2b25741-24a3-47ca-b6a4-c568dfe1d290" />

## Clean
It's stripping away that interference to reveal the localized sources underneath. Put simply, it answers the question: "If I remove the dominant sound, what else can I hear?" 

<img width="500" alt="Screenshot 2026-12-17 141556" src="https://github.com/user-attachments/assets/54cf5568-c166-4daa-9545-673da174aa1d" />

## Smooth
Room echoes and background noise can make the heatmap jump around. Applying a smoothing filter reduces flicker and keeps the display steady on continuous sounds. 

<img width="500" alt="Screenshot 2026-12-17 141635" src="https://github.com/user-attachments/assets/32bcd7b3-baa5-46c7-98c1-2becf2783482" />

## Peak
This parameter is for visuals. It filters out faint sounds and further reduces heatmap area; increasing it lets the device display only dominant sounds. 

<img width="500" alt="Screenshot 2026-12-17 141704" src="https://github.com/user-attachments/assets/d86a13d0-2a59-4515-8f6d-454cd4baada1" />

# Hardware
The actual device is shown below, 

<img width="500" alt="PXL_20261209_190524777" src="https://github.com/user-attachments/assets/f625812a-d528-4f2f-8c6e-8b904c36f2e6" />

Notice that the processing is handled by the ESP32-S3, a dual-core SoC with 8MB of PSRAM, DMA, and hardware floating-point support—features that are crucial for computationally expensive, memory-hungry beamforming. Aside from this processor, four external components make up the device.

## Array Mics
Four INMP441 mics capture sound simultaneously using the ESP32-S3's two independent I2S peripherals. Synchronization is achieved using a master-slave configuration, where one I2S peripheral shares its clock with the other. Because the ESP32-S3 is a 3.3V processor, the mics are powered directly from the 3.3V MCU supply to avoid damaging its pins.

<img width="500" alt="i2s" src="https://github.com/user-attachments/assets/d739cedd-7215-4b4d-91bc-18a7c762319c" />

## LCD Display
Image data is sent to a Waveshare 2inch LCD Display over an SPI peripheral. Notice it is powered from the 5V supply rather than the MCU supply because the 3.3V rail has limited current capacity; with four mics already connected, powering the display from 3.3V could cause instability or prevent it from turning on.

<img width="500" alt="lcd" src="https://github.com/user-attachments/assets/9ecceb66-eafc-4b17-96a0-c298704270ee" />

## Rotary Encoder 
The ESP32-S3 reads the encoder through GPIO pins configured with internal pull-up resistors. Because the signals can float at times, enabling the internal pull-up resistors is crucial.

<img width="527" height="215" alt="rotary-encoder" src="https://github.com/user-attachments/assets/694fe4a3-a740-4c46-a992-2e52d1ab8871" />

## OV3660 camera
Images from the camera are sent to the ESP32-S3 through its dedicated built-in camera interface hardware (i.e., DVP).

# Software
The software pipeline is shown below. To take full advantage of the MCU's throughput, the workload is evenly distributed between Core 0 and Core 1. 

<img width="562" height="352" alt="Acoustic Audio drawio (2)" src="https://github.com/user-attachments/assets/946e594a-2938-446b-9675-00b5f6756094" />


Data flows as follows:

1. Core 0: Audio from the two I2S interfaces is converted to the frequency domain in Mic.cpp and passed to beamforming routines in PairMics.cpp and ArrayMic.cpp via beamform(). The output is a 3D beamform matrix B(x,y,f) with values from 0 to 1, representing confidence that sound with frequency f originates from coordinate (x,y).
2. Core 1: The beamform matrix and camera frame captured via DVP are passed to Core 1. ArrayMic.cpp integrates the matrix via integrate() to produce a 2D sound-energy map I(x,y). Heatmap.cpp converts this I(x,y) to color and overlay it onto the camera frame. Core 1 also handles MenuUi.cpp and RotaryEncoder.cpp, outputting a QVGA frame in RGB565 format that Display.cpp transfers asynchronously to the screen using hardware SPI and DMA.

The cores, I2S, DVP, and SPI run in parallel, and data is passed between stages using a double-buffering scheme built on FreeRTOS queues. Because heavy computation lives on the two cores, boosting FPS comes down to optimizing code on Core 0 and Core 1. The following covers how.

## Frequency-Band Filtering
Standard beamforming processes frequencies up to the Nyquist limit—15 kHz here, matching the upper detection range of the INMP441 microphone. Processing the full band is computationally expensive, and much of that range is counterproductive: lower frequencies blur the heatmap, while higher frequencies introduce spatial aliasing (phantom sources). To prevent this, the system automatically selects an optimal band—here 2 kHz to 4 kHz—based on microphone spacing. Narrowing the span from 15 kHz to a 2 kHz bandwidth reduces frequency-domain computation by 7.5×, speeding up execution across both cores.

## LUT
In Core 0, steering vectors (or theoretical phases) per frequency are involved. Naturally, trigonometric functions are required to compute them, which adds heavy overhead—especially inside 3D loops that require Beamform(x, y, f). This can be avoided using PSRAM, where the device precomputes them into a look-up table (LUT), replacing trig calls in the inner loop with simple floating-point operations.

A LUT is also used to reduce the execution time of Core 1. As mentioned earlier, Heatmap.cpp maps intensity values I(x, y) to RGB565 colors. A naive approach uses if/else branches for color thresholds and linear interpolation to scale channel brightness, which can trigger branch mispredictions or pipeline stalls inside tight pixel loops. Precomputing the color map into a PSRAM LUT removes this inefficiency.

# Problems Encountered
Of course, developing this project was not smooth sailing. I encountered many problems, most of which are embedded-related issues that a novice like me might run into. I discuss some of them below, and you might find them useful when working with an ESP32 processor. 

## Improper MSynchronization
Initially, the device showed an unexpected beamforming bias: a sound source centered on the microphone array was localized far off to one side. I later found out the error was due to improper synchronization between the two I2S peripherals rather than the beamforming algorithm itself. Although I initially assumed incoming audio entered the allocated SRAM DMA buffers directly, each I2S peripheral contains a separate internal hardware FIFO that retained stale samples during startup. Explicitly flushing both hardware FIFOs during the sync sequence eliminated the sample offset between channels.

##  Endianness Mismatch
Overlaying the heatmap onto the camera feed initially produced inverted colors on the LCD. I found out later that there was an endianness mismatch across the pipeline: the camera stores pixels in PSRAM in big-endian order, the ESP32 operates in little-endian order, and the LCD expects big-endian data. Byte-swapping the camera frame to little-endian prior to core processing—and configuring the display driver to swap little-endian framebuffers back to big-endian upon transfer—resolved the color corruption.

## Misaligned Data
The esp-dsp library is used to compute the FFT (a function that converts audio into the frequency domain), taking advantage of the DSP hardware. However, the DSP requires the buffer to be 16-byte aligned in memory. Due to my lack of experience, I initially just declared the global buffer and let the linker decide where to allocate it, which caused the calculated FFT to silently produce corrupted values. This was an easy fix: I used the compiler attribute aligned(16) to align the buffer properly.

## Data Coherence
In my data flow, I use DMA to push the image from PSRAM to SPI. However, this caused the LCD screen to flicker, and in rare cases, a portion of the image had inverted colors—which shouldn't have happened since I had already fixed the endianness mismatch. What I encountered is a common cache coherence problem. In the ESP32 architecture, DMA has direct access to PSRAM, while the CPU core accesses it indirectly through a cache in SRAM. Any recent pixel modification made by the core is temporarily held in SRAM cache, leaving the pixel in PSRAM stale for DMA to read. After inspecting the LCD driver I was using, I found that my version did not handle this case, so I switched to another version. Alternatively, I can also flush/write back or invalidate the cache so that PSRAM has the updated image data.

# Current Issues
- Random black pixels appear in the LCD—an issue that I still need to figure out how to fix. Sometimes, these black pixels show up all over the image; most of the time, though, upon reset, an image is displayed perfectly on the LCD. I know for a fact that it seems to depend on the I2S, as the more I increase its sampling rate, the more black pixels appear. There is likely some arbitration happening at the bus level (since I2S and the LCD both use DMA) that I am not aware of. Maybe the I2S (being a hard real-time system) stalls the bus that the DMA for the SPI LCD is accessing, causing an underflow in the SPI. 
- Currently, I'm polling the rotary encoder on every RTOS tick, which is inefficient and risky for a fast-switching sensor because it may miss detent or edge events—and Core 1 could be spending those cycles on beamforming calculations instead. I plan to switch to an interrupt-based approach instead.
