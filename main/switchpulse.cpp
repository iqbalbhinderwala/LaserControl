#include "switchpulse.h"
#include "esp_log.h"
#include "esp_rom_gpio.h"
#include "globals.h"

static gptimer_handle_t one_shot_timer;
static gptimer_handle_t repeat_timer;
static portMUX_TYPE timer_lock = portMUX_INITIALIZER_UNLOCKED;

static uint64_t IRAM_ATTR legacy_timer_count(uint32_t value)
{
    // The old timer used the 80 MHz APB clock divided by 65535.
    return ((uint64_t)value * TIMER_DIVIDER + 1) / 2;
}

static bool IRAM_ATTR timer_error(esp_err_t err)
{
    if (err == ESP_OK)
        return false;
    ESP_DRAM_LOGE(DRAM_STR("pulse"), "Timer error: %d", (int)err);
    return true;
}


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
            bool timer_started = startOneShotTimer();
            
            if (pulse_number == 0 && pulse_mode == PULSE_TRAIN)
            {
                if (timer_started)
                {
                    ledON();
                    gpio_set_level(GPIO_OUTPUT_BUZZER, 1);
                    startRepeatTimer();
                }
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
                if (timer_started) ledON();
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

static bool IRAM_ATTR oneShotTimerISR(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event, void* arg)
{
    t0Isr++;
    ledOFF();
    return false;
}

static bool IRAM_ATTR repeatTimerIsr(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event, void* arg)
{
    gptimer_alarm_config_t alarm = {};
    alarm.alarm_count = legacy_timer_count(timer_rate);
    alarm.flags.auto_reload_on_alarm = true;
    if (timer_error(gptimer_set_alarm_action(timer, &alarm)))
    {
        stopRepeatTimer();
        ledOFF();
        gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
        return false;
    }
    t1Isr++;
    if (pulse_mode == PULSE_TRAIN && pulse_number < pulse_count)
    {
        pulse_number++;
        if (startOneShotTimer()) ledON();
    }
    else if (pulse_mode == CLOCKED)
    {
        if (startOneShotTimer()) ledON();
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
    return false;
}

void timer_init_group()
{
    gptimer_config_t config = {};
    config.clk_src = GPTIMER_CLK_SRC_APB;
    config.direction = GPTIMER_COUNT_UP;
    config.resolution_hz = 40000000;
    gptimer_event_callbacks_t callbacks = {};
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &one_shot_timer));
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &repeat_timer));
    callbacks.on_alarm = oneShotTimerISR;
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(one_shot_timer, &callbacks, NULL));
    callbacks.on_alarm = repeatTimerIsr;
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(repeat_timer, &callbacks, NULL));
    ESP_ERROR_CHECK(gptimer_enable(one_shot_timer));
    ESP_ERROR_CHECK(gptimer_enable(repeat_timer));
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
    
    gpio_config_t io_conf = {};
    io_conf.intr_type = gpio_int_type_t::GPIO_INTR_NEGEDGE;
    //bit mask of the pins, use GPIO4/5 here
    io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    //set as input mode    
    io_conf.mode = GPIO_MODE_INPUT;
    //enable pull-up mode
    io_conf.pull_up_en = gpio_pullup_t::GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&io_conf));
    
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
    
    esp_rom_gpio_pad_select_gpio(GPIO_OUTPUT_IO_LED);
    esp_rom_gpio_pad_select_gpio(GPIO_BOARD_LED);
    esp_rom_gpio_pad_select_gpio(GPIO_OUTPUT_PULSE);
    esp_rom_gpio_pad_select_gpio(GPIO_OUTPUT_INTERLOCK);
    esp_rom_gpio_pad_select_gpio(GPIO_OUTPUT_BUZZER);
    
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


bool IRAM_ATTR startOneShotTimer(void)
{
    gptimer_alarm_config_t alarm = {};
    alarm.alarm_count = legacy_timer_count(timer_pulse);
    if (alarm.alarm_count == 0)
    {
        timer_error(ESP_ERR_INVALID_ARG);
        ledOFF();
        return false;
    }
    portENTER_CRITICAL_SAFE(&timer_lock);
    esp_err_t err = gptimer_stop(one_shot_timer);
    if (err == ESP_OK) err = gptimer_set_raw_count(one_shot_timer, 0);
    if (err == ESP_OK) err = gptimer_set_alarm_action(one_shot_timer, &alarm);
    if (err == ESP_OK) err = gptimer_start(one_shot_timer);
    portEXIT_CRITICAL_SAFE(&timer_lock);
    if (timer_error(err))
    {
        ledOFF();
        return false;
    }
    return true;
}

void IRAM_ATTR startRepeatTimer(void)
{
    gptimer_alarm_config_t alarm = {};
    alarm.alarm_count = legacy_timer_count(timer_rate);
    alarm.flags.auto_reload_on_alarm = true;
    portENTER_CRITICAL_SAFE(&timer_lock);
    esp_err_t err = gptimer_set_alarm_action(repeat_timer, &alarm);
    if (err == ESP_OK) err = gptimer_start(repeat_timer);
    portEXIT_CRITICAL_SAFE(&timer_lock);
    if (timer_error(err))
    {
        stopRepeatTimer();
        ledOFF();
        gpio_set_level(GPIO_OUTPUT_BUZZER, 0);
    }
    else
        gpio_set_level(GPIO_OUTPUT_BUZZER, 1);
}

void IRAM_ATTR stopRepeatTimer(void)
{
    portENTER_CRITICAL_SAFE(&timer_lock);
    esp_err_t err = gptimer_stop(repeat_timer);
    portEXIT_CRITICAL_SAFE(&timer_lock);
    if (timer_error(err)) ledOFF();
}

void IRAM_ATTR ledON(void)
{
    pulseS++;
    gpio_set_level(GPIO_OUTPUT_IO_LED, 1);
    gpio_set_level(GPIO_OUTPUT_PULSE, 0);


}
void IRAM_ATTR ledOFF(void)
{
    gpio_set_level(GPIO_OUTPUT_IO_LED, 0);
    gpio_set_level(GPIO_OUTPUT_PULSE, 1);
}


