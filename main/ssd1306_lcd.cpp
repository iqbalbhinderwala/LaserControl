#include "ssd1306_lcd.h"
#include "esp_rom_gpio.h"

#define LCD_SCL_IO GPIO_NUM_15               /*!< gpio number for I2C master clock */
#define LCD_SDA_IO GPIO_NUM_4               /*!< gpio number for I2C master data  */
#define I2C_MASTER_FREQ_HZ 100000        /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE 0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE 0                           /*!< I2C master doesn't need buffer */

#define WRITE_BIT I2C_MASTER_WRITE              /*!< I2C master write */
#define READ_BIT I2C_MASTER_READ                /*!< I2C master read */
#define ACK_CHECK_EN 0x1                        /*!< I2C master will check ack from slave*/
#define ACK_CHECK_DIS 0x0                       /*!< I2C master will not check ack from slave */
#define ACK_VAL I2C_MASTER_ACK                             /*!< I2C ack value */
#define NACK_VAL I2C_MASTER_NACK                            /*!< I2C nack value */

#define SLAVE_ADDRESS 0x3C
extern const char charMap[96][8];
uint8_t displayBuffer[8][128];

#define SET_PIXEL(x,y)  displayBuffer[y >> 3][x] |= (1 << (x %8))
#define CLEAR_PIXEL(x,y)  displayBuffer[y >> 3][x] &= ~(1 << (x %8))

void sendCommand(uint8_t command)
{
    
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write(cmd, &command, 1, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    i2c_master_cmd_begin(I2C_NUM_1, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    
    
}
void updateDisplay(uint8_t xStart,uint8_t yStart, uint8_t xEnd,  uint8_t yEnd, uint16_t bytes)
{    
    uint8_t* buffer = &displayBuffer[yStart][xStart];
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | WRITE_BIT, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, COLUMNADDR, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, xStart, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, xEnd, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, PAGEADDR, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, yStart, ACK_CHECK_EN);
    
    i2c_master_write_byte(cmd, 0x80, ACK_CHECK_EN);
    i2c_master_write_byte(cmd, yEnd, ACK_CHECK_EN);
        
    i2c_master_write_byte(cmd, 0x40, ACK_CHECK_EN);
    i2c_master_write(cmd, buffer, bytes, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    i2c_master_cmd_begin(I2C_NUM_1, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
}
void drawCharacters( uint8_t x,uint8_t y, const char* str, int len,bool redraw)
{
    uint8_t row = y >> 3;
    uint8_t column = x;
    memset(&displayBuffer[row & (8 - 1)][column], 0, 128-column);
    for (int chars = 0; chars < len; chars++)
    {
        if (str[chars] == '\n')
            continue;
        if (str[chars] == '\r')
            continue;
        if (str[chars] < 0x020)
            continue;
        uint32_t charIndex = (str[chars] & 0x7f) - 0x20;
        memcpy(&displayBuffer[row & (8 - 1)][column], &charMap[charIndex][0], 8);
        column += 8;
        if (column > 128)
            break;
    }
    if(redraw)
    updateDisplay(x, row, x + (len*8) - 1, row, len*8);
}

void initDisplay(void)
{

    esp_rom_gpio_pad_select_gpio(GPIO_NUM_16);
    gpio_set_direction(GPIO_NUM_16, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_16, 0);
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = LCD_SDA_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_io_num = LCD_SCL_IO;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ * 10;
    i2c_param_config(I2C_NUM_1, &conf);
    if (i2c_driver_install(I2C_NUM_1,
        conf.mode,
        I2C_MASTER_RX_BUF_DISABLE,
        I2C_MASTER_TX_BUF_DISABLE,
        0) != ESP_OK)
    {
        printf("I2C failure\r\n");
        while (1) ;
    }
    gpio_set_level(GPIO_NUM_16, 1);
    
    sendCommand(DISPLAYOFF);
    sendCommand(SETDISPLAYCLOCKDIV);
    sendCommand(0xF0);   // Increase speed of the display max ~96Hz
    sendCommand(SETMULTIPLEX);
    sendCommand(64 - 1);
    sendCommand(SETDISPLAYOFFSET);
    sendCommand(0x00);
    sendCommand(SETSTARTLINE);
    sendCommand(CHARGEPUMP);
    sendCommand(0x14);
    sendCommand(MEMORYMODE);
    sendCommand(0x00);
    sendCommand(SEGREMAP);
    sendCommand(COMSCANINC);
    sendCommand(SETCOMPINS);
    sendCommand(0x12);
    sendCommand(SETCONTRAST);
    sendCommand(0xCF);
    sendCommand(SETPRECHARGE);
    sendCommand(0xF1);
    sendCommand(SETVCOMDETECT);   //0xDB, (additionally needed to lower the contrast)
    sendCommand(0x40);  	        //0x40 default, to lower the contrast, put 0
    sendCommand(DISPLAYALLON_RESUME);
    sendCommand(NORMALDISPLAY);
    sendCommand(0x2e);              // stop scroll
    sendCommand(ADDRMODE);
    sendCommand(0x0);
    sendCommand(DISPLAYON);
    memset(&displayBuffer[0][0], 0, sizeof(displayBuffer));
    drawCharacters(0, 0, "Starting", 8, false);
    updateDisplay(0, 0, 127, 7,1024);
}
