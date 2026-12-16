#include <string>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "lwip/ip_addr.h"
#include "lwip/api.h"
#include "lwip/sys.h"
#include "lwip/udp.h"
#include "lwip/inet.h"
#include "lwip/igmp.h"


#include "esp.h"
#include "httpd-freertos.h"
#include "httpd.h"
#include "httpd-platform.h"
#include "cgiwebsocket.h"
#include "cJSON.h"
#include "switchpulse.h"
#include "lcd.h"
#include "globals.h"
#define LOG_LOCAL_LEVEL    ESP_LOG_DEBUG

extern QueueHandle_t background_queue;
struct graphRxPacket
{
    char* data;
    int len;
};

struct graphConnectInstance
{
    QueueHandle_t graphQueue;
    volatile bool shutdown;
};

extern "C" CgiStatus ICACHE_FLASH_ATTR cgiServeGraphHtmConnect(Websock *ws);
extern "C" HttpdFreertosInstance httpdFreertosInstance;

static void graphWorkerTask(void* parameter)
{
    Websock *ws = (Websock*)parameter;
    graphConnectInstance* inst = (graphConnectInstance*)ws->connData->connectionPrivateData ;
    printf("START: graphWorkerTask\r\n");
    cJSON* rootJson = cJSON_CreateObject();
    double dInput[8];
    while (inst->shutdown == false)
    {
        dInput[0] = adc_channel[0];
        dInput[1] = adc_channel[1];
        dInput[2] = adc_channel[2];
        dInput[3] = adc_channel[3];
        dInput[4] = current;
        dInput[5] = temperature;
        dInput[6] = adc_channel[3] / 31.81f;
        dInput[7] = adc_channel[1] / 11.815;
        cJSON* adc = cJSON_CreateDoubleArray(dInput, 8);
        cJSON_AddItemToObject(rootJson,"INPUT", adc);
        
        char* jsonString = cJSON_Print(rootJson);
        int len = strlen(jsonString);
        httpdConnSendStart(&httpdFreertosInstance.httpdInstance, ws->connData);
        cgiWebsocketSend(&httpdFreertosInstance.httpdInstance, ws, jsonString, len, WEBSOCK_FLAG_NONE);
        httpdConnSendFinish(&httpdFreertosInstance.httpdInstance, ws->connData);
        cJSON_DeleteItemFromObject(rootJson, "INPUT");
        free(jsonString);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    printf("exit graphWorkerTask \r\n");
    free(inst);
    vTaskDelete(NULL);
}

static void closeGraphTask(Websock *ws)
{
    printf("Websocket close\r\n");
    graphConnectInstance* inst = (graphConnectInstance*)ws->connData->connectionPrivateData;
    inst->shutdown = true;
}

static void ICACHE_FLASH_ATTR cgiServeGraphHtmRecv(Websock *ws, char *data, int len, int flags)
{
    data[len] = '\0';
    //printf("RECD: %s\r\n", data);
    cJSON *root = cJSON_Parse(data);
    cJSON* jPower = cJSON_GetObjectItem(root, "POWER");
    cJSON* jCurrent = cJSON_GetObjectItem(root, "CURRENT");
    cJSON* jMPulseWidth = cJSON_GetObjectItem(root, "PULSEWIDTH");
    cJSON* jMPulseCount = cJSON_GetObjectItem(root, "PULSECOUNT");
    cJSON* jCClockRate = cJSON_GetObjectItem(root, "CONTINUOUSCLOCKRATE");  //CONTINUOUSCLOCKRATE
    cJSON* jPacketNumber = cJSON_GetObjectItem(root, "PACKET");
    cJSON* jMode = cJSON_GetObjectItem(root, "MODE");
    
    if (strcmp(jPower->valuestring, "ON") == 0)
        power_state = true;
    else
        power_state = false;
        
    std::string mode = (jMode->valuestring);
    if (mode == "MANUAL")
    {
        pulse_mode = MANUAL;
        tMessage evt;
        evt.message = STOP_REPEAT_TIMER;
        evt.packet = NULL;
        xQueueSendToBack(background_queue, &evt, NULL);
    }
    else if (mode == "EXTERNAL")
    {
        pulse_mode = EXTERNAL;
        tMessage evt;
        evt.message = STOP_REPEAT_TIMER;
        evt.packet = NULL;
        xQueueSendToBack(background_queue, &evt, NULL);
    }
    else if (mode == "PULSE_TRAIN")
    {
        pulse_mode = PULSE_TRAIN;
    }
    else if (mode == "PULSED")
    {
        pulse_mode = PULSED;
    }
    else if (mode == "CLOCKED")
    {
        pulse_mode = CLOCKED;
        tMessage evt;
        evt.message = START_REPEAT_TIMER;
        evt.packet = NULL;
        xQueueSendToBack(background_queue, &evt, NULL);
    }
        
    packet_number = jPacketNumber->valueint;
    current_set = atoi(jCurrent->valuestring);
    timer_pulse = atoi(jMPulseWidth->valuestring);
    pulse_count = atoi(jMPulseCount->valuestring);
    timer_rate = atoi(jCClockRate->valuestring);
    printf("I:%d,TR:%ld, PW:%ld, PM:%ld, PC:%ld, PN:%ld,N:%ld,PWR:%s,T0:%ld,T1:%ld,GI:%ld,SP:%ld,RP:%ld\n",
           current_set, timer_rate, timer_pulse, pulse_mode, pulse_count,pulse_number,
           packet_number, jPower->valuestring,t0Isr,t1Isr,gpioIsr,set_pulse,reset_pulse);
    cJSON_Delete(root);
}

CgiStatus ICACHE_FLASH_ATTR cgiServeGraphHtmConnect(Websock *ws)
{
    printf("cgiServeGraphHtmConnect\r\n");
    packet_number = 0;
    ws->recvCb = (WsRecvCb) cgiServeGraphHtmRecv;
    ws->closeCb = (WsCloseCb)closeGraphTask;
    ws->connData->connectionPrivateData = malloc(sizeof(graphConnectInstance));
    graphConnectInstance* inst = (graphConnectInstance*)ws->connData->connectionPrivateData;
    memset(inst, 0, sizeof(graphConnectInstance));
//    inst->graphQueue = xQueueCreate(10, sizeof(void*));
    inst->shutdown = false;
    xTaskCreatePinnedToCore(&graphWorkerTask, "graphWorkerTask", 4096, ws, 6,NULL, 1);
    return HTTPD_CGI_DONE;
}