#pragma once

#include "libs_app.h"
#include <zephyr/drivers/adc.h>

#define SOIL_PRIORITY   5
#define SAMPLE_COUNT    16
#define SOIL_STACK_SIZE 1024

class SoilMoistureSensor {
public:
    int percent;

    int init();
    void start();
    int readRaw(int16_t& raw);
    int readHumidityPercent(int& percent);
    void setCalibration(int16_t dry, int16_t wet);
    void soil_thread_entry();

private:
    adc_sequence sequence{};
    struct k_thread soil_thread_data;

    int16_t sample_buffer[1]{};
    int16_t dry_raw_ = 4100;
    int16_t wet_raw_ = 1500;
};