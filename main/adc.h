#pragma once

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "sdkconfig.h"
#include "driver/i2c.h"
#include "driver/dac_oneshot.h"

#ifdef __cplusplus
extern "C" {
#endif
    
#define ENABLE_ADC 1
#define DATA_LENGTH 512                  /*!< Data buffer length of test buffer */
#define RW_TEST_LENGTH 128               /*!< Data length for r/w test, [0,DATA_LENGTH] */
#define DELAY_TIME_BETWEEN_ITEMS_MS 1000 /*!< delay time between different test items */

#define SCL_IO GPIO_NUM_19               /*!< gpio number for I2C master clock */
#define SDA_IO GPIO_NUM_18               /*!< gpio number for I2C master data  */
#define I2C_MASTER_FREQ_HZ 100000        /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE 0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE 0                           /*!< I2C master doesn't need buffer */

#define WRITE_BIT I2C_MASTER_WRITE              /*!< I2C master write */
#define READ_BIT I2C_MASTER_READ                /*!< I2C master read */
#define ACK_CHECK_EN 0x1                        /*!< I2C master will check ack from slave*/
#define ACK_CHECK_DIS 0x0                       /*!< I2C master will not check ack from slave */
#define ACK_VAL I2C_MASTER_ACK                             /*!< I2C ack value */
#define NACK_VAL I2C_MASTER_NACK                            /*!< I2C nack value */

#define SLAVE_ADDRESS 0x48
#define SET_INP_0 0xc2ff // gain set bits 11:9 +-4.096 volts, LSB is 2 mv
#define SET_INP_1 0xd2ff
#define SET_INP_2 0xe2ff
#define SET_INP_3 0xf2ff

void initADC(void);
void sampleADC(uint32_t inpNumber);

#ifdef __cplusplus
}
#endif
