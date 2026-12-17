# Description 
Unlike Version 1, which relies on a Python script on an external device for heavy processing, Version 2 runs all calculations directly on the ESP32—making it a portable, standalone acoustic camera. Right now, the hardware is hand-soldered, though I might design a custom PCB in the future.

# Quick Navigation

(Navigation here)


# About the Device
The device is plug-and-play—once powered on, it immediately begins detecting sound sources using its default settings. A multi-color heatmap overlays the live video feed to indicate the probability that a sound originates from a given location, with white representing the highest confidence (Figure 1).

<figure align="center">
 <img width="235" height="183" alt="unnamed (8)" src="https://github.com/user-attachments/assets/d72b74e7-ceaa-4518-a799-c724815c6a1f" />
 <figcaption><em>Figure 1: An MP3 player and earbud, with a menu visible.</em></figcaption>
</figure>

In the top-left corner of the display, a menu appears whenever the rotary encoder is used and automatically hides after a period of inactivity. Users navigate the menu by rotating counterclockwise to scroll up, rotating clockwise to scroll down, and pressing the encoder to select an option. Sections below summarizes each of the options and how it tunes the device for different sounds. 

# Results 
Here I perpared some short clips. 

 





