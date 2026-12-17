#pragma once

#include <Arduino.h>
#include "driver/gpio.h"

class RotaryEncoder{
    private:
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