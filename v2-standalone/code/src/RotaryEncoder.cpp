#include "RotaryEncoder.h"
#include "Config.h"

void RotaryEncoder::SignalDebouncer::init(int8_t pin, size_t edge){
    this->pin = pin;
    this->edge = edge;

    pinMode(pin, INPUT_PULLUP);

    // Initialize the debouncer state based on the current pin reading.
    this->state = digitalRead(pin);
    this->counter = (this->state == HIGH) ? edge : 0;            
    this->signal_hist = (this->state == HIGH) ? 0xFF : 0x00;
                        
    this->is_rising = false;
    this->is_falling = false;
}

void RotaryEncoder::SignalDebouncer::update(){
    bool reading = digitalRead(pin);

    // Apply low pass filter. 
    if (reading && counter < edge) {
        counter++;
    } else if (!reading && counter > 0) {
        counter--;
    }

    if (counter == edge) {
        state = HIGH;
    } else if (counter == 0) {
        state = LOW;
    }

    // Detect edges.
    signal_hist = (signal_hist << 1) | (state ? 1 : 0);
    bool prev_state = bitRead(signal_hist, 1);
    bool curr_state = bitRead(signal_hist, 0);
    is_rising  = (!prev_state &&  curr_state); 
    is_falling = ( prev_state && !curr_state); 
}

void RotaryEncoder::init(UBaseType_t uxPriority, BaseType_t xCoreID){
    a.init(Config::RotaryEncoder::aPin, Config::RotaryEncoder::debounceTick);
    b.init(Config::RotaryEncoder::bPin, Config::RotaryEncoder::debounceTick);
    sw.init(Config::RotaryEncoder::swPin, Config::RotaryEncoder::debounceTick);

    queue = xQueueCreate(Config::RotaryEncoder::queueSize, sizeof(RotaryEncoder::Event)); 

    xTaskCreatePinnedToCore(
        task,
        "Rotary Encoder Task",
        4096, 
        this,
        uxPriority,
        nullptr,
        xCoreID
    );
}

void RotaryEncoder::perform(){
    while(true){
        a.update();
        b.update();
        sw.update();

        Event event;

        // Check if the button was pressed. 
        if(sw.is_falling){
            event = Event::ButtonPressed;
            xQueueSend(queue, &event, 0);
        }

        // Check if the encoder was rotated.
        if(a.is_rising){
            if(b.state == LOW){
                event = Event::CounterClockwise;
                xQueueSend(queue, &event, 0);
            }
            else if(b.state == HIGH){
                event = Event::Clockwise;
                xQueueSend(queue, &event, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(Config::RotaryEncoder::tickMs)); 
    }
}