#include "stdint.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

uint8_t current_set;
uint8_t dac_channel_1;
int16_t adc_channel[4];
bool toggle_state;

bool power_state;
uint8_t pulseR;
uint8_t pulseS;
uint8_t pulseT;
uint8_t pulseL;
uint32_t interruptCount;
uint32_t timer_rate;
uint32_t timer_pulse;
uint32_t pulse_count;
uint32_t pulse_number;
uint32_t manual_timer_pulse;
uint32_t pulse_mode;

uint32_t gpioIsr;
uint32_t t1Isr;
uint32_t t0Isr;
uint32_t set_pulse;
uint32_t reset_pulse;

uint32_t packet_number;
double temperature;
double current;

