#include "I2SAudio.h"
#include "driver/gpio.h"
#include "soc/system_reg.h"    
#include <Arduino.h>  

esp_err_t I2SAudio::init() {
    i2s_config_t i2s_config = {
        .sample_rate = Config::Audio::freqHz,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT, 
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = Config::Audio::bufCount,
        .dma_buf_len = Config::Audio::samples,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    // I2S0 runs as master.
    i2s_config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    esp_err_t error = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    if(error){
        return error; 
    }

    i2s_pin_config_t pins0 = {
        .bck_io_num = Config::Audio::sckPin,        
        .ws_io_num = Config::Audio::wsPin,          
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = Config::Audio::sd1Pin        
    };

    error = i2s_set_pin(I2S_NUM_0, &pins0);
    if(error){
        return error;
    }

    // I2S1 runs as slave.
    i2s_config.mode = (i2s_mode_t)(I2S_MODE_SLAVE | I2S_MODE_RX);
    error = i2s_driver_install(I2S_NUM_1, &i2s_config, 0, NULL);
    if(error){
        return error;
    }

    i2s_pin_config_t pins1 = {
        .bck_io_num = I2S_PIN_NO_CHANGE, 
        .ws_io_num = I2S_PIN_NO_CHANGE,  
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = Config::Audio::sd2Pin         
    };
    error = i2s_set_pin(I2S_NUM_1, &pins1);
    if(error){
        return error;
    }

    // Route I2S0's BCK and WS pins internally into I2S1's slave clock inputs.
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[Config::Audio::sckPin]);
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[Config::Audio::wsPin]);
    gpio_matrix_in((uint32_t)Config::Audio::sckPin, (uint32_t)I2S1I_BCK_IN_IDX, false);
    gpio_matrix_in((uint32_t)Config::Audio::wsPin,  (uint32_t)I2S1I_WS_IN_IDX,  false);

    // Reset FIFOs and DMA buffers to sync.
    i2s_stop(I2S_NUM_0);
    i2s_stop(I2S_NUM_1);

    I2S0.rx_conf.rx_fifo_reset = 1;
    I2S0.rx_conf.rx_fifo_reset = 0;

    I2S1.rx_conf.rx_fifo_reset = 1;
    I2S1.rx_conf.rx_fifo_reset = 0;

    i2s_zero_dma_buffer(I2S_NUM_0);
    i2s_zero_dma_buffer(I2S_NUM_1);

    // Start slave before master.
    i2s_start(I2S_NUM_1); 
    i2s_start(I2S_NUM_0);

    return ESP_OK;
}

Utility::_2D<std::int32_t, 4, Config::Audio::samples>& I2SAudio::get_data() {
    size_t bytes_read0, bytes_read1;

    i2s_read(I2S_NUM_0, buf_i2s0_.data(), sizeof(buf_i2s0_), &bytes_read0, portMAX_DELAY);
    i2s_read(I2S_NUM_1, buf_i2s1_.data(), sizeof(buf_i2s1_), &bytes_read1, portMAX_DELAY);

    for (size_t i = 0; i < Config::Audio::samples; i++) {
        samples_[0][i] = buf_i2s0_[i * 2] >> 8;      // Mic 1 (I2S0 Left)
        samples_[1][i] = buf_i2s0_[i * 2 + 1] >> 8;  // Mic 2 (I2S0 Right)
        samples_[2][i] = buf_i2s1_[i * 2] >> 8;      // Mic 3 (I2S1 Left)
        samples_[3][i] = buf_i2s1_[i * 2 + 1] >> 8;  // Mic 4 (I2S1 Right)
    }

    return samples_;

}