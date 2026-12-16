/* Blink Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include "adc.h"
#include "globals.h"

// NTC R ohms  = 14.475(ADC[2] * (690/ADC[1]) - 110.1
// NTC beta = 4942.
// NTC R0 = 11030
// ADC[0] = Peak current
// ADC[1] = 15 Vcc
// ADC[2] = NTC ohms
// ADC[3] = 05 Vcc


bool adcInitialized = false;
static dac_oneshot_handle_t dac1;
static dac_oneshot_handle_t dac2;

void initADC(void)
{
    uint8_t data_wr[4];
    current_set = 0;
    dac_channel_1 = 0;
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = SDA_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_io_num = SCL_IO;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ;
    i2c_param_config(I2C_NUM_0, &conf);
    if (i2c_driver_install(I2C_NUM_0,
        conf.mode,
        I2C_MASTER_RX_BUF_DISABLE,
        I2C_MASTER_TX_BUF_DISABLE,
        0) != ESP_OK)
    {
        printf("i2c_driver_install failure\r\n");
        return ;
    }
    
    data_wr[0] = 0x1;
    data_wr[1] = (SET_INP_0 >> 8) & 0xff;
    data_wr[2] = (SET_INP_0 & 0xff);
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write(cmd, data_wr, 3, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    volatile esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    
    if (ESP_OK != ret)
    {
        printf("i2c_master_cmd_begin failure %d\r\n", ret);
        return;
    }
    else
    {
        printf("I2C success\r\n");
    }
    dac_oneshot_config_t dac1_config = { .chan_id = DAC_CHAN_0 };
    dac_oneshot_config_t dac2_config = { .chan_id = DAC_CHAN_1 };
    ESP_ERROR_CHECK(dac_oneshot_new_channel(&dac1_config, &dac1));
    ESP_ERROR_CHECK(dac_oneshot_new_channel(&dac2_config, &dac2));
    ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac1, 0xff));
    ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac2, 0));
    adcInitialized = true;
}

void sampleADC(uint32_t inp)
{
    if (!adcInitialized)
    return;
    uint8_t data_wr[4];
    uint8_t data_rd[4];
    uint16_t inpChannel[4];
    inpChannel[0] = SET_INP_0;
    inpChannel[1] = SET_INP_1;
    inpChannel[2] = SET_INP_2;
    inpChannel[3] = SET_INP_3;
    
    ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac1, dac_channel_1));
    ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac2, current_set));
    //set coversion register address
    data_wr[0] = 0x0;
    data_rd[0] = 1;
    data_rd[1] = 2;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write(cmd, data_wr, 1, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    volatile esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    
    //read the conversion register
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | READ_BIT, ACK_CHECK_EN);
    i2c_master_read(cmd, data_rd, 2, ACK_VAL);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);

    adc_channel[inp & 3] = ((int16_t)(data_rd[0] << 8 | data_rd[1])) / 16;
    inp++;
    //printf("1:%d,2:%d,3:%d,4:%d\r\n", inpValues[0], inpValues[1], inpValues[2], inpValues[3]);
    // change the input channel and trigger a new conversion
    data_wr[0] = 0x1;  // point to config register
    data_wr[1] = (inpChannel[inp & 0x3] >> 8) & 0xff;
    data_wr[2] = (inpChannel[inp & 0x3] & 0xff);
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write(cmd, data_wr, 3, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
}
