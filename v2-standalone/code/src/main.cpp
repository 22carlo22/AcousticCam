#include <Arduino.h>
#include <variant>
#include "Config.h"
#include "Mic.h"
#include "I2SAudio.h"
#include "Utility.h"
#include "Scanner.h"
#include "PairMics.h"
#include "ArrayMics.h"
#include "Cam.h"
#include "Heatmap.h" 
#include "Display.h"
#include "RotaryEncoder.h"
#include "MenuUi.h"


// Message used to exhange information between the two cores.
class Message{
    public:
        enum class Type : uint8_t{
            Beamform,
            Frame,
            Smooth,
            Blob,
            Peak,
            FreqRange, 
            Clean
        };

        Type type;
        
        using Variant = std::variant<Utility::PointerWrapper3D<float>, Cam::Frame*, std::array<float, 2>, float, bool>;
        Variant payload;

        Message(Type t, Variant p) : type(t), payload(p) {}
        Message() {}
        void set(Type t, Variant p){
            type = t; 
            payload = p;
        }
}; 

// Queue-----------------------------------------------
QueueHandle_t queue_core0;
QueueHandle_t queue_core1;
QueueHandle_t queue_display;

// Core 0-----------------------------------------------
I2SAudio audio;
Mic mic1(Config::Audio::micCoordsM[0]);
Mic mic2(Config::Audio::micCoordsM[1]);
Mic mic3(Config::Audio::micCoordsM[2]);
Mic mic4(Config::Audio::micCoordsM[3]);

// In this example, two pairs are only used. This gives us a suitable 10fps with the current configuration. 
PairMics pair1(mic1, mic4, Scanner::grid);
PairMics pair2(mic2, mic3, Scanner::grid);
PairMics* pairs[] = {&pair1, &pair2};
ArrayMics array(pairs);

void task_core0(void* param){
    Mic::init();
    audio.init(); 
    array.init(); 
    
    // Inform Core1 about the best frequency as it needs to intialize the Frequency Range Widget for the menu.
    std::array<float, 2> freq_hz = {Config::Beamform::to_hz(array.best_freq[0]), Config::Beamform::to_hz(array.best_freq[1])};
    Message msg(Message::Type::FreqRange, freq_hz);
    xQueueSend(queue_core1, &msg, portMAX_DELAY);
    

    // Double buffering beamform.
    msg.set(Message::Type::Beamform, array.alloc_beamform());
    xQueueSend(queue_core0, &msg, portMAX_DELAY);

    msg.set(Message::Type::Beamform, array.alloc_beamform());
    xQueueSend(queue_core0, &msg, portMAX_DELAY);

    std::array<size_t, 2> bandpass = array.best_freq;

    while(true){
        vTaskDelay(1);  // Run other lower priority tasks. Otherwise, watchdog timer may trigger. 
        
        xQueueReceive(queue_core0, &msg, portMAX_DELAY);
        

        switch(msg.type){
            case Message::Type::Beamform: {
                auto beamform = std::get<Utility::PointerWrapper3D<float>>(msg.payload); 
                auto& samples = audio.get_data();
                mic1.update(samples[0]);
                mic2.update(samples[1]);
                mic3.update(samples[2]);
                mic4.update(samples[3]);

                array.update_beamform(beamform, bandpass);

                msg.set(Message::Type::Beamform, beamform);
                xQueueSend(queue_core1, &msg, portMAX_DELAY);
                break;
            }
            case Message::Type::FreqRange: {
                freq_hz = std::get<std::array<float,2>>(msg.payload);
                bandpass[0] = Config::Beamform::to_k(freq_hz[0]);
                bandpass[1] = Config::Beamform::to_k(freq_hz[1]);
                break;
            }
            default:{
                break;
            }
        }
    }
}


// Core 1-----------------------------------------------
void callback_blob(float val){
    Message msg(Message::Type::Blob, val);
    xQueueSend(queue_core1, &msg, portMAX_DELAY);
}

void callback_smooth(float val){
    Message msg(Message::Type::Smooth, val);
    xQueueSend(queue_core1, &msg, portMAX_DELAY);

}

void callback_peak(float val){
    Message msg(Message::Type::Peak, val);
    xQueueSend(queue_core1, &msg, portMAX_DELAY);

}

void callback_clean(bool state){
    Message msg(Message::Type::Clean, state);
    xQueueSend(queue_core1, &msg, portMAX_DELAY);
}

void callback_freq(float i, float j){
    std::array<float, 2> freq_hz = {i, j};
    Message msg(Message::Type::FreqRange, freq_hz);
    xQueueSend(queue_core0, &msg, portMAX_DELAY);
}

Cam cam;
RotaryEncoder rotary_encoder;
Heatmap heatmap;
Utility::_2D<float, Config::Beamform::resY, Config::Beamform::resX> intensity;
void task_core1(void* param){

    // Initialize menu widgets
    float blob = Config::Beamform::blob;
    MenuUi::Slider slider_blob(
        callback_blob, 
        "Blob", 
        Config::Menu::size, 
        Config::Menu::x,
        Config::Menu::y,
        blob,
        Config::Menu::blobMin,
        Config::Menu::blobMax,
        Config::Menu::blobStep
    );

    float smooth = Config::Beamform::smooth;
    MenuUi::Slider slider_smooth(
        callback_smooth,
        "Smooth",
        Config::Menu::size, 
        Config::Menu::x,
        Config::Menu::y,
        smooth,
        Config::Menu::smoothMin,
        Config::Menu::smoothMax,
        Config::Menu::smoothStep
    );
    
    float peak = Config::Beamform::peak; 
    MenuUi::Slider slider_peak(
        callback_peak,
        "Peak",
        Config::Menu::size, 
        Config::Menu::x,
        Config::Menu::y,
        peak,
        Config::Menu::peakMin,
        Config::Menu::peakMax,
        Config::Menu::peakStep
    );


    bool clean = Config::Beamform::clean;
    MenuUi::Enable enable_clean(
        callback_clean,
        "Clean",
        Config::Menu::size, 
        Config::Menu::x,
        Config::Menu::y,
        clean
    );

    Message msg;
    xQueueReceive(queue_core1, &msg, portMAX_DELAY);
    auto best_freq_hz = std::get<std::array<float, 2>>(msg.payload);
    MenuUi::Range range_freq(
        callback_freq,
        "Freq(Hz)",
        Config::Menu::size, 
        Config::Menu::x,
        Config::Menu::y,
        best_freq_hz[0], 
        best_freq_hz[1],
        best_freq_hz[0],
        best_freq_hz[1],
        Config::Menu::freqRangeStepHz,
        0
    );

    MenuUi::Widget* widgets[] = {
        &slider_blob,
        &slider_peak,
        &slider_smooth,
        &enable_clean,
        &range_freq
    };

    MenuUi menu(
        Config::Menu::x,
        Config::Menu::y,
        Config::Menu::size,
        widgets
    );

    cam.init();
    rotary_encoder.init(1, 1);

    while(true){
        xQueueReceive(queue_core1, &msg, portMAX_DELAY);
        switch(msg.type){
            case Message::Type::Beamform: {
                Cam::Frame* frame = cam.request();
                // Convert to core endianness as this frame will be modified pixel by pixel. 
                frame->convert_to_host();      
                
                // Apply heatmap.
                auto beamform = std::get<Utility::PointerWrapper3D<float>>(msg.payload); 
                array.integrate(beamform, intensity, blob, smooth, clean, peak);
                heatmap.overlay(frame->data, intensity);
                
                // Push event to the menu.
                RotaryEncoder::Event event;
                if(xQueueReceive(rotary_encoder.queue, &event, 0) == pdPASS){
                    menu.update(frame->data, event);
                }
                else{
                    menu.update(frame->data);
                }
                
                
                msg.set(Message::Type::Frame, frame);
                xQueueSend(queue_display, &msg, portMAX_DELAY);

                msg.set(Message::Type::Beamform, beamform);
                xQueueSend(queue_core0, &msg, portMAX_DELAY);
                break;
            }
            case Message::Type::Blob:{
                blob = std::get<float>(msg.payload);
                break;
            }
            case Message::Type::Clean:{
                clean = std::get<bool>(msg.payload);
                break;
            }
            case Message::Type::Peak:{
                peak = std::get<float>(msg.payload);
                break;
            }
            case Message::Type::Smooth:{
                smooth = std::get<float>(msg.payload);
                break;
            }
            default:{
                break;
            }
        }   
    }
}

Display display;
void task_display(void* param){
    display.init();

    Message msg;
    while(true){
        xQueueReceive(queue_display, &msg, portMAX_DELAY);
        
        if(msg.type == Message::Type::Frame){
            auto frame = std::get<Cam::Frame*>(msg.payload);
            display.update(frame->data);
            delete frame;
        }
    }
}

void setup() {

    queue_core0 = xQueueCreate(5, sizeof(Message));
    queue_core1 = xQueueCreate(5, sizeof(Message));
    queue_display = xQueueCreate(5, sizeof(Message));

   xTaskCreatePinnedToCore(
        task_core0,
        "Task Core 0",
        4096, 
        nullptr,
        1,
        nullptr,
        0
    );

    xTaskCreatePinnedToCore(
        task_core1,
        "Task Core 1",
        4096, 
        nullptr,
        1,
        nullptr,
        1
    );


    xTaskCreatePinnedToCore(
        task_display,
        "Task Display",
        4096, 
        nullptr,
        1,
        nullptr,
        1
    );
    
}
 
void loop() {
    vTaskDelete(nullptr);
}