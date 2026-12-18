#include "MenuUi.h"
#include "Config.h"

bool MenuUi::Slider::update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event){
    if(event.has_value()){
        switch(event.value()){
            case RotaryEncoder::Event::Clockwise:
                val_ = std::min(upper_, val_+step_);
                callback_(val_);
                break;
            case RotaryEncoder::Event::CounterClockwise:
                val_ = std::max(lower_, val_-step_);
                callback_(val_);
                break;
            case RotaryEncoder::Event::ButtonPressed:
                return true;
            default:
                break;
        }
    }

    sprite->setCursor(x_, y_);              
    sprite->setTextColor(TFT_WHITE, TFT_BLACK);           
    sprite->setTextSize(size_);
    
    sprite->print((name_+": ").c_str());
    sprite->println(val_, rounded_);

    return false;
}

bool MenuUi::Range::update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event){
    if(event.has_value()){
        switch(event.value()){
            case RotaryEncoder::Event::Clockwise:
                // Adjust it such that it always meet the condition (lower val) < (upper val).
                if(is_changing_left_){
                    val_left_ = std::min(upper_-step_, val_left_+step_);
                    val_right_ = std::max(val_left_+step_, val_right_);
                }
                else{
                    val_right_ = std::min(upper_, val_right_+step_); 
                }
                callback_(val_left_, val_right_);
                break;
            case RotaryEncoder::Event::CounterClockwise:
                if(is_changing_left_){
                    val_left_ = std::max(lower_, val_left_-step_);
                }
                else{
                    val_right_ = std::max(lower_+step_, val_right_-step_); 
                    val_left_ = std::min(val_right_-step_, val_left_); 
                }
                callback_(val_left_, val_right_);
                break;
            case RotaryEncoder::Event::ButtonPressed:
                if(is_changing_left_){
                    is_changing_left_ = false; 
                }
                else{
                    is_changing_left_ = true; 
                    return true;
                }
                break;
            default:
                break;
        }
    }
    
    sprite->setCursor(x_, y_);              
    sprite->setTextColor(TFT_WHITE, TFT_BLACK);           
    sprite->setTextSize(size_);
    sprite->print((name_+": ").c_str());
    
    sprite->setTextColor(TFT_WHITE, is_changing_left_ ? TFT_RED : TFT_BLACK); 
    sprite->print(val_left_, rounded_); 

    sprite->setTextColor(TFT_WHITE, TFT_BLACK);    
    sprite->print(" - ");

    sprite->setTextColor(TFT_WHITE, !is_changing_left_ ? TFT_RED : TFT_BLACK); 
    sprite->println(val_right_, rounded_); 

    return false;
}


bool MenuUi::Enable::update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event){
    if(event.has_value()){
        switch(event.value()){
            case RotaryEncoder::Event::Clockwise:
            case RotaryEncoder::Event::CounterClockwise:
                val_ = !val_;
                callback_(val_);
                break;
            case RotaryEncoder::Event::ButtonPressed:
                return true;
            default:
                break;
        }
    }

    sprite->setCursor(x_, y_);              
    sprite->setTextColor(TFT_WHITE, TFT_BLACK);           
    sprite->setTextSize(size_);
    sprite->print((name_+": ").c_str());
    
    if(val_){
        sprite->println("True");
    }
    else{
        sprite->println("False");
    }
    
    return false;
}




void MenuUi::update(Utility::PointerWrapper2D<uint16_t> img, std::optional<RotaryEncoder::Event> event){

    LGFX_Sprite sprite;
    sprite.setColorDepth(lgfx::rgb565_nonswapped);
    sprite.setBuffer(img.ptr, img.shape[1], img.shape[0]);
    sprite.setRotation(Config::Menu::rotation);

    // If there is no event from the rotary encoder for a while now, make the menu invisible and show the fps.
    if(state_ == State::Idle){    
        sprite.setCursor(x_, y_);              
        sprite.setTextSize(size_);
        sprite.setTextColor(TFT_WHITE);    
        
        sprite.print(1000.0/(millis()-last_frame_ms_), 0);
        sprite.println(" fps");
        last_frame_ms_ = millis();


        if(event.has_value()){
            state_ = State::Scrolling;
            since_active_ = millis();
        }
        
    }
    // Otherwise make the menu visible, and scroll accordingly.
    else if(state_ == State::Scrolling){
        if(event.has_value()){
            since_active_ = millis();
            
            switch(event.value()){
                case RotaryEncoder::Event::Clockwise:
                    selected_widget_ = std::min(static_cast<int>(widgets_.shape-1), selected_widget_+1);
                    break;
                case RotaryEncoder::Event::CounterClockwise:
                    selected_widget_ = std::max(0, selected_widget_-1);
                    break;
                case RotaryEncoder::Event::ButtonPressed:
                    state_ = State::InWidget;
                    break;
                default:
                    break;
            }
        }

        // Check for any inactivity in the rotary encoder.
        if(millis()-since_active_ > Config::Menu::inactiveTimeoutMs){
            state_ = State::Idle;
        }

        sprite.setCursor(x_, y_);              
        sprite.setTextSize(size_);
        
        for(size_t i = 0; i < widgets_.shape; i++){
            if(i == selected_widget_){
                sprite.setTextColor(TFT_WHITE, TFT_RED);        
            }
            else{
                sprite.setTextColor(TFT_WHITE, TFT_BLACK); 
            }
            
            sprite.setCursor(x_, sprite.getCursorY());      
            sprite.println(widgets_.at(i)->name_.c_str());
        }         
    }
    // When an option is selected, run the corresponding widget.
    else if(state_ == State::InWidget && widgets_.at(selected_widget_)->update(&sprite, event)){
        state_ = State::Idle;
    }

}