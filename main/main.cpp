/* Blink Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "math.h"

#include "driver/gpio.h"
#include "sdkconfig.h"
#include "user_config.h"
#include <functional>
#include "ssd1306_lcd.h"
#include "adc.h"
#include "switchpulse.h"
#include "soc\timer_group_struct.h"

#include "globals.h"
QueueHandle_t background_queue;
/* Can run 'make menuconfig' to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/
#define BLINK_GPIO CONFIG_BLINK_GPIO
extern "C" void app_main(void);

    
void blink_task(void *pvParameter)
{
    uint32_t inp = 0;
    //startRepeatTimer();
    while(1) {
        char temp[18];
        tMessage evt;
        if (xQueueReceive(background_queue, &evt, 500 / portTICK_PERIOD_MS) == pdTRUE)
        {
            switch (evt.message)
           {
           case START_REPEAT_TIMER:
               startRepeatTimer();
               break;
           case STOP_REPEAT_TIMER:
                stopRepeatTimer();
               break;
           case 2:
               break;
           }
        }
        sampleADC(inp++);
#if 1        
        //double ohms = 14.475*(adc_channel[2] * (1)) - 110.1;
        double voltageRef = 690.0 / adc_channel[1];
        double ohms = 14.475*(adc_channel[2] * voltageRef) - 110.1;
        double ratio = 11030.0 / (ohms + 0.001);
        ratio = log(ratio);
        ratio = (4942 * 0.003386) - ratio;
        ratio = 4942 / ratio;
        temperature = ratio - 273.15;
        current = adc_channel[0] * 0.045;
        memset(temp, 0, 16);
        sprintf(temp, "RxP:%ld ",packet_number);
        drawCharacters(0, 8, temp, 16,false);
        
        memset(temp, 0, 16);
        sprintf(temp, "R:%d S%d T%d", pulseR,pulseS,pulseT);
        drawCharacters(0, 16, temp, 16, false);
        
        memset(temp, 0, 16);
        sprintf(temp, "R:%ld,P:%ld,M%01ld,L%01d", timer_rate,timer_pulse,pulse_mode,pulseL);
        drawCharacters(0, 24, temp, 16, false);
        
        memset(temp, 0, 16);
        sprintf(temp, "I:%03.2f,C:%04d", current,adc_channel[0]);
        drawCharacters(0, 32, temp, 16, false);
        
        memset(temp, 0, 16);
        sprintf(temp, "T:%03.2f,R:%05.1f", temperature, ohms);
        drawCharacters(0, 40, temp, 16, false);
        
        memset(temp, 0, 16);
        sprintf(temp, "15Vcc:%03.1f,C:%03u", adc_channel[1] / 11.815, adc_channel[1]);
        drawCharacters(0, 48, temp, 16, false);
        
        memset(temp, 0, 16);
        sprintf(temp, "5Vdd:%03.1f,C:%03u", adc_channel[3] / 31.81, adc_channel[3]);
        drawCharacters(0, 56, temp, 16, false);
        
        updateDisplay(0, 1,127, 7,(128*7));
        
        if (power_state)
        {
            gpio_set_level(GPIO_OUTPUT_INTERLOCK, 0);
            gpio_set_level(GPIO_BOARD_LED, 1);
        }
        else
        {
            gpio_set_level(GPIO_OUTPUT_INTERLOCK, 1);
            gpio_set_level(GPIO_BOARD_LED, 0);
        }
        
#else
        
        //printf("I:%03d T:%03d", current_set, adc_channel[1]);
        printf("0:%03d 1:%03d 2:%03d 3:%03d\n", adc_channel[0], adc_channel[1], adc_channel[2], adc_channel[3]);
        printf("RxP:%d\n ", packetNumber);
        printf("R:%d S%d T%d\n", pulseR, pulseS, pulseT);
        printf("R:%d,P:%d,M%01d,L%01d\n", timer_rate, timer_pulse, pulse_mode, pulseL);
#endif
    }
}

void app_main()
{
    background_queue = xQueueCreate(10, sizeof(tMessage));
    initDisplay();
    initADC();
    initSwitchPulse();
    drawCharacters(0, 0, "Starting WIFI", 13, true);
    httpd_init();
    xTaskCreate(&blink_task, "blink_task", 2048, NULL, 5, NULL);
}
