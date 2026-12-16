#include "switchpulse.h"
#include "soc\timer_group_struct.h"
#include "globals.h"


static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    bool set = gpio_get_level(GPIO_INPUT_IO_S);
    bool reset = gpio_get_level(GPIO_INPUT_IO_R);
    bool external_enable = gpio_get_level(GPIO_INPUT_ENABLE);
    gpioIsr++;
    switch (pulse_mode)
    {
    case  PULSED:
    case  PULSE_TRAIN:
        if (!set & reset & (toggle_state == false))
        {
            set_pulse++;
            toggle_state = true;
            startOneShotTimer();
            
            if (pulse_number == 0 && pulse_mode == PULSE_TRAIN)
            {
                ledON();
                gpio_set_level(GPIO_OUTPUT_BUZZER, 1);
                startRepeatTimer();
            }
            else if (pulse_number > 0 && pulse_mode == PULSE_TRAIN)
            {
                ledOFF();
                pulse_number = 0;
                stopRepeatTimer();
                gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
            }
            else
            {
                ledON();
            }
        }
        else if (set & !reset & (toggle_state == true))
        {
            reset_pulse++;
            toggle_state = false;
        }
        break;
    case EXTERNAL:
        if (!external_enable)
        {
            ledON();
            pulseL = 0;
        }else
        {
            ledOFF();
            pulseL = 1;
        }
        break;
    }
}

static void IRAM_ATTR oneShotTimerISR(void* arg)
{
    TIMERG1.int_clr_timers.t0 = 1;
    t0Isr++;
    ledOFF();
}

static void IRAM_ATTR repeatTimerIsr(void* arg)
{
    TIMERG1.int_clr_timers.t1 = 1;
    TIMERG1.hw_timer[TIMER_1].alarm_high = (uint32_t)0;
    TIMERG1.hw_timer[TIMER_1].alarm_low = (uint32_t)(timer_rate*(TIMER_MULTIPLIER / TIMER_DIVISOR));
    TIMERG1.hw_timer[TIMER_1].config.alarm_en = TIMER_ALARM_EN;
    t1Isr++;
    if (pulse_mode == PULSE_TRAIN && pulse_number < pulse_count)
    {
        pulse_number++;
        startOneShotTimer();
        ledON();
    }
    else if (pulse_mode == CLOCKED)
    {
        startOneShotTimer();
        ledON();
    }
    else if (pulse_mode == PULSE_TRAIN && pulse_number >= pulse_count)
    {
        pulse_number = 0;
        stopRepeatTimer();
        gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
    }
    else
    {
        stopRepeatTimer();
        gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
    }
}

void timer_init_group()
{
    /* Select and initialize basic parameters of the timer */
    timer_config_t config;
    config.divider = TIMER_DIVIDER;
    config.counter_dir = TIMER_COUNT_UP;
    config.counter_en = TIMER_PAUSE;
    config.alarm_en = TIMER_ALARM_EN;
    config.intr_type = TIMER_INTR_LEVEL;
    config.auto_reload = TIMER_AUTORELOAD_EN;
    timer_init(TIMER_GROUP_1, TIMER_0, &config);

    /* Timer's counter will initially start from value below.
       Also, if auto_reload is set, this value will be automatically reload on alarm */
    timer_set_counter_value(TIMER_GROUP_1, TIMER_0, 0x00000000ULL);

    /* Configure the alarm value and the interrupt on alarm. */
    timer_set_alarm_value(TIMER_GROUP_1, TIMER_0, 300);
    timer_enable_intr(TIMER_GROUP_1, TIMER_0);
    timer_isr_register(TIMER_GROUP_1,
        TIMER_0,
        oneShotTimerISR, 
        (void *) TIMER_0,
        ESP_INTR_FLAG_IRAM,
        NULL);
    
    config.divider = TIMER_DIVIDER;
    config.counter_dir = TIMER_COUNT_UP;
    config.counter_en = TIMER_PAUSE;
    config.alarm_en = TIMER_ALARM_EN;
    config.intr_type = TIMER_INTR_LEVEL;
    config.auto_reload = TIMER_AUTORELOAD_EN;
    config.auto_reload = TIMER_AUTORELOAD_EN;
    timer_init(TIMER_GROUP_1, TIMER_1, &config);

    /* Timer's counter will initially start from value below.
       Also, if auto_reload is set, this value will be automatically reload on alarm */
    timer_set_counter_value(TIMER_GROUP_1, TIMER_1, 0x00000000ULL);
    /* Configure the alarm value and the interrupt on alarm. */
    timer_set_alarm_value(TIMER_GROUP_1, TIMER_1, 10);
    timer_enable_intr(TIMER_GROUP_1, TIMER_1);
    timer_isr_register(TIMER_GROUP_1,
        TIMER_1,
        repeatTimerIsr, 
        (void *) TIMER_1,
        ESP_INTR_FLAG_IRAM,
        NULL);
}


void initSwitchPulse(void)
{
    toggle_state = 0;
    timer_init_group();
    current = 0.0f;
    temperature = 27.0f;
    pulse_mode = PULSED;
    power_state = false;
    pulse_count = 5;
    timer_rate = 1;
    timer_pulse = 25;
    pulse_number = 0;
    adc_channel[0] = 1;
    adc_channel[1] = 2;
    adc_channel[2] = 3;
    adc_channel[3] = 4;
    
    gpio_config_t io_conf;
    io_conf.intr_type = gpio_int_type_t::GPIO_INTR_NEGEDGE;
    //bit mask of the pins, use GPIO4/5 here
    io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    //set as input mode    
    io_conf.mode = GPIO_MODE_INPUT;
    //enable pull-up mode
    io_conf.pull_up_en = gpio_pullup_t::GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);
    
    gpio_set_intr_type(GPIO_INPUT_IO_R, gpio_int_type_t::GPIO_INTR_NEGEDGE);
    gpio_set_intr_type(GPIO_INPUT_IO_S, gpio_int_type_t::GPIO_INTR_NEGEDGE);
    gpio_set_intr_type(GPIO_INPUT_ENABLE, gpio_int_type_t::GPIO_INTR_ANYEDGE);
    
    gpio_intr_enable(GPIO_INPUT_IO_R);
    gpio_intr_enable(GPIO_INPUT_IO_S);
    gpio_intr_enable(GPIO_INPUT_ENABLE);
    
    gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);//GPIO_INPUT_ENABLE
    //hook isr handler for specific gpio pin
    gpio_isr_handler_add(GPIO_INPUT_IO_S, gpio_isr_handler, (void*) GPIO_INPUT_IO_S);
    //hook isr handler for specific gpio pin
    gpio_isr_handler_add(GPIO_INPUT_IO_R, gpio_isr_handler, (void*) GPIO_INPUT_IO_R);
    gpio_isr_handler_add(GPIO_INPUT_ENABLE, gpio_isr_handler, (void*) GPIO_INPUT_ENABLE);
    
    gpio_pad_select_gpio(GPIO_OUTPUT_IO_LED);
    gpio_pad_select_gpio(GPIO_BOARD_LED);
    gpio_pad_select_gpio(GPIO_OUTPUT_PULSE);
    gpio_pad_select_gpio(GPIO_OUTPUT_INTERLOCK);
    gpio_pad_select_gpio(GPIO_OUTPUT_BUZZER);
    
    gpio_set_direction(GPIO_BOARD_LED, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_OUTPUT_IO_LED, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_OUTPUT_PULSE, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_OUTPUT_INTERLOCK, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_OUTPUT_BUZZER, GPIO_MODE_OUTPUT);
    
    gpio_set_level(GPIO_OUTPUT_INTERLOCK, 1);
    gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
    gpio_set_level(GPIO_BOARD_LED, 0);
    ledOFF();
}


void startOneShotTimer(void)
{
    TIMERG1.hw_timer[TIMER_0].config.enable = 0;
    TIMERG1.hw_timer[TIMER_0].load_high = 0;
    TIMERG1.hw_timer[TIMER_0].load_low = 0;
    TIMERG1.hw_timer[TIMER_0].reload = 1;
    TIMERG1.hw_timer[TIMER_0].alarm_high = (uint32_t)0;
    TIMERG1.hw_timer[TIMER_0].alarm_low = (uint32_t) (timer_pulse*(TIMER_MULTIPLIER / TIMER_DIVISOR));
    TIMERG1.hw_timer[TIMER_0].config.alarm_en = TIMER_ALARM_EN;
    TIMERG1.hw_timer[TIMER_0].config.level_int_en = 1;
    TIMERG1.hw_timer[TIMER_0].config.enable = 1;

}

void startRepeatTimer(void)
{
    TIMERG1.hw_timer[TIMER_1].alarm_high = (uint32_t)0;
    TIMERG1.hw_timer[TIMER_1].alarm_low = (uint32_t)(timer_rate*(TIMER_MULTIPLIER / TIMER_DIVISOR));
    TIMERG1.hw_timer[TIMER_1].config.alarm_en = TIMER_ALARM_EN;
    TIMERG1.hw_timer[TIMER_1].config.level_int_en = 1;
    TIMERG1.hw_timer[TIMER_1].config.enable = 1;
    gpio_set_level(GPIO_OUTPUT_BUZZER, 1);
}

void stopRepeatTimer(void)
{
    TIMERG1.hw_timer[TIMER_1].config.enable = 0;
}

void ledON(void)
{
    pulseS++;
    gpio_set_level(GPIO_OUTPUT_IO_LED, 1);
    gpio_set_level(GPIO_OUTPUT_PULSE, 0);


}
void ledOFF(void)
{
    gpio_set_level(GPIO_OUTPUT_IO_LED, 0);
    gpio_set_level(GPIO_OUTPUT_PULSE, 1);
}


