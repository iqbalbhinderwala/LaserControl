#pragma once
#include "httpd.h"
#include "cgi.h"
#include "cgiwebsocket.h"

#ifdef __cplusplus
extern "C" {
#endif
    
void appHttpServer(void *pvParameter);
void leds_init(void);
void wifiIinitialize(void);
void httpd_init(void);
void setup();
void ICACHE_FLASH_ATTR appWebsocketConnect(Websock *ws);
void ICACHE_FLASH_ATTR appEchoWebsocketConnect(Websock *ws);
    /*
static int  ICACHE_FLASH_ATTR appPassFn(HttpdConnData *connData, int no, char *user, int userLen, char *pass, int passLen);
static void ICACHE_FLASH_ATTR appWebsocketRecv(Websock *ws, char *data, int len, int flags);
static 
static void ICACHE_FLASH_ATTR appEchoWebsocketRecv(Websock *ws, char *data, int len, int flags);
static void ICACHE_FLASH_ATTR appEchoWebsocketConnect(Websock *ws);
static void* ICACHE_FLASH_ATTR appWebsocketBcast(void *arg);
*/

CgiStatus ICACHE_FLASH_ATTR cgiServeGraphHtmConnect(HttpdConnData *connData);
    
#ifdef __cplusplus
}
#endif
