#pragma once

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/periph_ctrl.h"
#include "driver/timer.h"

#define GPIO_OUTPUT_BUZZER  gpio_num_t::GPIO_NUM_12
#define GPIO_INPUT_IO_R     gpio_num_t::GPIO_NUM_37
#define GPIO_INPUT_IO_S     gpio_num_t::GPIO_NUM_36
#define ESP_INTR_FLAG_DEFAULT 0
#define GPIO_OUTPUT_PULSE   gpio_num_t::GPIO_NUM_27
#define GPIO_OUTPUT_INTERLOCK   gpio_num_t::GPIO_NUM_23
#define GPIO_BOARD_LED       gpio_num_t::GPIO_NUM_25
#define GPIO_OUTPUT_ENABLE   gpio_num_t::GPIO_NUM_21
#define GPIO_OUTPUT_IO_LED   gpio_num_t::GPIO_NUM_22
#define GPIO_INPUT_ENABLE    gpio_num_t::GPIO_NUM_38
#define GPIO_OUTPUT_PIN_SEL  ((1ULL<<GPIO_OUTPUT_IO_ENB) | (1ULL<<GPIO_OUTPUT_IO_LED))
#define GPIO_INPUT_PIN_SEL  ((1ULL<<GPIO_INPUT_IO_R) | (1ULL<<GPIO_INPUT_IO_S) | (1ULL<<GPIO_INPUT_ENABLE))

#define TIMER_DIVIDER 65535
#define TIMER_MULTIPLIER 1218
#define TIMER_DIVISOR 1000

struct tMessage
{
    uint32_t message;
    void* packet;
};
enum
{
    START_REPEAT_TIMER=0,
    STOP_REPEAT_TIMER
};

enum
{
    MANUAL=0,
    EXTERNAL,
    CLOCKED,
    PULSED,
    PULSE_TRAIN,
    OFF
};
void initSwitchPulse(void);
void startOneShotTimer(void);
void startRepeatTimer(void);
void stopRepeatTimer(void);
void ledON(void);
void ledOFF(void);
