# Description 
Unlike Version 1, which relies on a Python script on an external device for heavy processing, Version 2 runs all calculations directly on the ESP32—making it a portable, standalone acoustic camera. Right now, the hardware is hand-soldered, though I might design a custom PCB in the future.

# Quick Navigation

(Navigation here)

# Results
If you're curious how each parameter affects the heatmap, check it out [here](../v1-prototype/README.md#results).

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
You can tune the device through a menu to isolate different sound sources. Each parameter is described below. 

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

## Software


