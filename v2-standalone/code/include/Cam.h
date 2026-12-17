#pragma once

#include "esp_camera.h"
#include "Utility.h"
#include "Config.h"


class Cam {
    public:

    // Holds a single frame. Its endianness can be changed, useful when modifying the frame in little-endian host or sending over network in big-endian format.
    class Frame{
        private:     
            camera_fb_t* fb_;
            bool frame_is_big_endian_;
            bool host_is_big_endian_;

            void swap_bytes();

        public:
            Utility::PointerWrapper2D<uint16_t> data;
            

            Frame(camera_fb_t* fb): fb_(fb), frame_is_big_endian_(Config::Camera::isBigEndian) {
                data.init(reinterpret_cast<uint16_t*>(fb->buf), {fb->height, fb->width});

                // Determine host endianness at runtime.
                uint16_t n = 1;
                uint8_t* ptr = reinterpret_cast<uint8_t*>(&n);
                host_is_big_endian_ = (*ptr != 1U);
            }
            

            ~Frame(){
                esp_camera_fb_return(fb_);
            }
            
            void convert_to_host();

            void convert_to_network();

    }; 
    
    esp_err_t init();

    Frame* request();

};