#pragma once

extern uint8_t PeakCurrentDAC;
extern uint8_t DACChannel1;
extern uint8_t ADCChannel[4];
extern uint32_t timer_rate;
extern uint32_t timer_pulse;
extern uint32_t pulse_count;
uint32_t packetNumber;
extern uint32_t pulse_mode;
extern double temperature;
extern double current;
extern xQueueHandle background_queue;
