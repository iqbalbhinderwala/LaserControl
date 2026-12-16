#pragma once

extern uint8_t current_set;
extern uint8_t dac_channel_1;
extern uint8_t adc_channel[4];
extern uint32_t timer_rate;
extern uint32_t timer_pulse;
extern uint32_t pulse_count;
extern uint32_t pulse_number;
extern uint32_t packet_number;
extern uint32_t pulse_mode;
extern double temperature;
extern double current;
extern QueueHandle_t background_queue;
extern uint8_t pulseR;
extern uint8_t pulseS;
extern uint8_t pulseT;
extern uint32_t interruptCount;
extern uint8_t pulseL;
extern bool toggle_state;
extern bool power_state;

extern uint32_t gpioIsr;
extern uint32_t t1Isr;
extern uint32_t t0Isr;
extern uint32_t set_pulse;
extern uint32_t reset_pulse;
