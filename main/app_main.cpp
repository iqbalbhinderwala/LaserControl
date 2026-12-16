#define LOG_LOCAL_LEVEL    ESP_LOG_DEBUG
static const char* TAG = "WebServer";
#include "esp_log.h"
#define S( str ) ( str == NULL ? "<null>": str )

#include <string.h>
#include <stdio.h>
#include <sys/time.h>               // struct timeval
#include <byteswap.h>

#include "freertos/FreeRTOS.h"      // xPortGetFreeHeapSize()
#include "freertos/event_groups.h"

#include "esp_heap_caps.h"          // heap_caps_get_largest_free_block(), heap_caps_get_minimum_free_size()
#include "esp_chip_info.h"
#include "esp_rom_sys.h"
#include "nvs_flash.h"              // nvs_flash_init()
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "lwip/api.h"
#include "driver/spi_master.h"

#include "leds.h"
#include "app_config.h"
#include "user_config.h"


#ifdef CONFIG_HEAP_TRACING
   #define TRACE_ENABLE

   #ifdef TRACE_ENABLE
      #include "esp_heap_trace.h"

      #define NUM_RECORDS 64
      static heap_trace_record_t trace_record[NUM_RECORDS]; // This buffer must be in internal RAM
   #endif
#endif


// ESP32 Memory Map
// +-----------------+-------------+-------------+--------+--------------------+
// | Target          |Start Address| End Address | Size   |Target              |
// +-----------------+-------------+-------------+--------+--------------------+
// | Internal SRAM 0 | 0x4007_0000 | 0x4009_FFFF | 192 kB | Instruction, Cache |
// +-----------------+-------------+-------------+--------+--------------------+
// | Internal SRAM 1 | 0x3FFE_0000 | 0x3FFF_FFFF | 128 kB | Data, DAM          |
// |                 | 0x400A_0000 | 0x400B_FFFF |        | Instruction        |
// +-----------------+-------------+-------------+--------+--------------------+
// | Internal SRAM 2 | 0x3FFA_E000 | 0x3FFD_FFFF | 200 kB | Data, DMA          |
// +-----------------+-------------+-------------+--------+---------------------+

static void printSystemInfo()
{
   esp_chip_info_t chip_info;
   uint32_t flash_size;
   struct timeval tv;
   /* Print chip information */
   esp_chip_info( &chip_info );
   gettimeofday( &tv, NULL );
   printf( "\r\n\r\n" );
   printf( "-------------------------------------------\r\n" );
   printf( "BOOTUP...\r\n" );
   printf( "\r\n" );
   printf( "ESP32 platform starting...\r\n" );
   printf( "==== System info: ====\r\n" );
   printf( "IDF version:   %s\r\n", esp_get_idf_version() );
   printf( "Project:       ESP32/Firmware/WebServer\r\n" );
   printf( "Build time:    " __DATE__ " " __TIME__ "\r\n" );
   printf( "Time           = %ld\r\n", ( long int )tv.tv_sec );
   printf( "silicon rev.   = %d\r\n", chip_info.revision );
   printf( "Num cores      = %d\r\n",  chip_info.cores );
   printf( "Features       = WiFi%s%s\r\n", ( chip_info.features & CHIP_FEATURE_BT ) ? "/BT"   : "",
                                            ( chip_info.features & CHIP_FEATURE_BLE ) ? "/BLE" : "" );
   ESP_ERROR_CHECK( esp_flash_get_size( NULL, &flash_size ) );
   printf( "CPU freq       = %" PRIu32 " MHz\r\n", esp_rom_get_cpu_ticks_per_us() );
   printf( "Flash size     = %" PRIu32 "MB %s\r\n", flash_size / ( 1024 * 1024 ),
                                           ( chip_info.features & CHIP_FEATURE_EMB_FLASH ) ? "embedded" : "external" );
   printf( "Free heap size = %" PRIu32 " bytes\r\n", esp_get_minimum_free_heap_size() );
   printf( " ==== End System info ====\r\n" );
   printf( " -------------------------------------------\r\n\r\n" );
}

void httpd_init(void)
{
   // esp_log_level_set( "*", ESP_LOG_VERBOSE );
   // esp_log_level_set( TAG, ESP_LOG_DEBUG );
   printSystemInfo();
   ESP_LOGD( TAG, "Starting nvs_flash_init" );
   nvs_flash_init();
   ESP_LOGI( TAG, "Setup leds and buttons ... " );
   //leds_init();
   //SysLed_On();
   //InfoLed_On();
   ESP_LOGD( TAG, "Setup Wifi ..." );
   wifiIinitialize();
   ESP_LOGD( TAG, "Wifi Initialized..." );
   //Led_Flash_Slow( SYS_LED );

#ifdef TRACE_ENABLE
   ESP_LOGI( TAG, "Starting tracing appHttpServer task..." );
   ESP_ERROR_CHECK( heap_trace_init_standalone( trace_record, NUM_RECORDS ) );
#endif
   xTaskCreatePinnedToCore( &appHttpServer, "appHttpServer", 8048, NULL, 6, NULL, 1 );
   ESP_LOGI( TAG, "ready ..." );
}

