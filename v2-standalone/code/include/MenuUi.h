#pragma once

#include <cstddef>
#include <optional>
#include <cstdint>
#include <string>
#include <variant>
#include <LovyanGFX.hpp>
#include <Arduino.h>
#include "RotaryEncoder.h"
#include "Utility.h"

class MenuUi{
    public:
        class Widget {
            public:
                const std::string name_;
                const size_t x_, y_;
                const float size_;

                Widget(std::string name, float size, size_t x, size_t y)
                    : name_(std::move(name)), size_(size), x_(x), y_(y) {}

                virtual ~Widget() = default;
                
                virtual bool update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event = std::nullopt) = 0;
        };

        class Slider : public Widget {
            private:
                using CallbackT = void (*)(float);

                CallbackT callback_;
                const float lower_, upper_, step_;
                float val_;
                size_t rounded_;

            public:
                Slider(CallbackT callback, std::string name, float size, size_t x, size_t y,
                    float default_val, float lower, float upper, float step, size_t rounded = 2)
                    : Widget(std::move(name), size, x, y),
                    callback_(callback),
                    lower_(lower),
                    upper_(upper),
                    step_(step),
                    val_(default_val), 
                    rounded_(rounded){}

                bool update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event) override;
        };

        class Range : public Widget{
            private:
                using CallbackT = void (*)(float, float);

                CallbackT callback_;
                float lower_, upper_, step_;
                float val_left_, val_right_;
                size_t rounded_;
                bool is_changing_left_ = true;

            public:
                Range(CallbackT callback, std::string name, float size, size_t x, size_t y,
                    float val_left, float val_right, float lower, float upper, float step, size_t rounded = 2)
                    : Widget(std::move(name), size, x, y),
                    callback_(callback),
                    lower_(lower),
                    upper_(upper),
                    step_(step),
                    val_left_(val_left),
                    val_right_(val_right),
                    rounded_(rounded){}

                bool update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event) override;
                
        };

        class Enable : public Widget{
            private:
                using CallbackT = void (*)(bool);

                CallbackT callback_;
                bool val_;

            public:

                Enable(CallbackT callback, std::string name, float size, size_t x, size_t y,
                    bool default_val)
                    : Widget(std::move(name), size, x, y),
                    callback_(callback),
                    val_(default_val) {}

                bool update(LGFX_Sprite* sprite, std::optional<RotaryEncoder::Event> event) override;
        };

    private: 
        enum class State : uint8_t{
            Idle,
            Scrolling,
            InWidget
        };

        const size_t x_, y_;
        const float size_;
        State state_ = State::Idle;
        Utility::PointerWrapper1D<Widget*> widgets_;

        unsigned long last_frame_ms_ = 0;
        unsigned long since_active_;
        int selected_widget_ = 0;
    
    public:
    
        template <size_t N>
        MenuUi(size_t x, size_t y, float size, Widget* (&widgets)[N]) : x_(x), y_(y), size_(size) {
            widgets_.init(widgets, N);
        }

        void update(Utility::PointerWrapper2D<uint16_t> img, std::optional<RotaryEncoder::Event> event = std::nullopt);
};