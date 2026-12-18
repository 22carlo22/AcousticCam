#pragma once

#include <Arduino.h>
#include "driver/gpio.h"


// A simple timer-based rotary encoder driver. Produces events in a queue. 
class RotaryEncoder{
    private:
        // Considers a signal to be stable if it remains the same for N consecutive samples.
        class SignalDebouncer{
            private: 
                uint8_t signal_hist;
                int8_t pin;
                size_t counter;
                size_t edge;

            public:
                bool state;
                bool is_rising;
                bool is_falling;

                void init(int8_t pin, size_t edge);

                void update();

        };

        // Task running in the background to poll the encoder.
        static void task(void* param){
            RotaryEncoder* instance = static_cast<RotaryEncoder*>(param);
            instance->perform();
        } 
        void perform();

    public: 
        SignalDebouncer a, b, sw;

        QueueHandle_t queue;
        enum class Event:uint8_t{ButtonPressed, Clockwise, CounterClockwise};
        void init(UBaseType_t uxPriority, BaseType_t xCoreID);

};