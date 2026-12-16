// --------------------------------------------------------------------------
//
// Project       IoT - Internet of Things - Wifi Camera -Webserver
//
// File          app_httpd.c
//
// Author        Axel Werner
//
// --------------------------------------------------------------------------
// Changelog
//
// 2017-12-17  AWe   remove support for 2nd websocket
// 2017-09-20  AWe   functions in esp_heap_alloc_caps.h are deprecated; use functions from esp_heap_caps.h
// 2017-10-02  AWe   take souces from
//                     https://github.com/chmorgan/libesphttpd_linux_example/blob/master/httpd/main.c
//
// --------------------------------------------------------------------------

// --------------------------------------------------------------------------
// debug support
// --------------------------------------------------------------------------

#define LOG_LOCAL_LEVEL    ESP_LOG_DEBUG
static const char* TAG = "app_httpd";
#include "esp_log.h"
#define S( str ) ( str == NULL ? "<null>": str )

// --------------------------------------------------------------------------
//
// --------------------------------------------------------------------------

#include <string.h>
#include <stdio.h>
#include <pthread.h>

#include "esp.h"
#include "httpd.h"
#include "httpdespfs.h"
#include "espfs.h"
#include "auth.h"
#include "captdns.h"

#include "linux.h"
#include "httpd-freertos.h"
#include "cgiredirect.h"
#include "route.h"

#include "leds.h"
#include "cgi.h"
#include "espfs_image.h"
#include "user_config.h"
#include "cgiDevices.h"


HttpdFreertosInstance httpdFreertosInstance;
const HttpdBuiltInUrl builtInUrls[] STORE_ATTR =
{
// url                     | SendCallback                   | Arguments
// const char *url;        | cgiSendCallback cgiCb;         | const void *cgiArg, cgiArg2;
// ------------------------|--------------------------------|----------------------
// {"*",                      cgiRedirectApClientToHostname,   "esp8266.nonet", NULL,0 },
   {"/",                        cgiRedirect,                    "/index.tpl", NULL, 0},
   {"/graph",              cgiRedirect,                         "/graph.html", NULL, 0},
   {"/draw",               cgiRedirect,                         "/draw.html", NULL, 0},
   {"/led.tpl",                 cgiEspFsTemplate,               (const void*)tplLed, NULL,0 },
   {"/index.tpl",               cgiEspFsTemplate,               (const void*)tplCounter, NULL, 0 },
   {"/led.cgi",                 cgiLed,                         NULL, NULL,0 },
   {"/devices",                 cgiRedirect,                    "/devices/description.xml", NULL, 0 },
   {"/devices/description.xml", cgiServeDeviceDescription,      NULL, NULL, 0 },
   {"/websocket/ws.cgi", cgiWebsocket, (const void*)cgiServeGraphHtmConnect, NULL, 0 }, //appWebsocketConnect
   {"/websocket/echo.cgi", cgiWebsocket, (const void*)appEchoWebsocketConnect, NULL, 0 },   // not used
   {"/websocket/graph.cgi", cgiWebsocket, (const void*)cgiServeGraphHtmConnect, NULL, 0 },
   // Routines to make the /wifi URL and everything beneath it work.
   // Enable the line below to protect the WiFi configuration with an username/password combo.
   //{"/wifi/*",                authBasic,                       appPassFn, NULL },
#if 0
   {"/wifi",                  cgiRedirect,                     "/wifi/wifi.tpl", NULL,0 },
   {"/wifi/",                 cgiRedirect,                     "/wifi/wifi.tpl", NULL,0 },
   {"/wifi/wifiscan.cgi",     cgiWiFiScan,                     NULL, NULL,0 },     // called from WifiSetup.tpl.html
   {"/wifi/wifi.tpl",         cgiEspFsTemplate,                 (const void*)tplWlan, NULL, 0 },
   {"/wifi/connect.cgi",      cgiWiFiConnect,                  NULL, NULL,0 },     // called from WifiSetup.tpl.html
   {"/wifi/connstatus.cgi",   cgiWiFiConnStatus,               NULL, NULL,0 },     // called from wifi/connecting.html
   {"/wifi/setmode.cgi",      cgiWiFiSetMode,                  NULL, NULL,0 },     // not used



   {"/httptest",                  cgiRedirect,                     "/httptest/index.html", NULL,0 },
   {"/httptest/",                 cgiRedirect,                     "/httptest/index.html", NULL,0 },
   {"/httptest/test.cgi",         cgiTestbed,                      NULL, NULL,0 },

#ifdef INCLUDE_FLASH_FNS
   {"/flash/next",            cgiGetFirmwareNext,              &uploadParams, NULL,0 },
   {"/flash/upload",          cgiUploadFirmware,               &uploadParams, NULL,0 },
#endif
   {"/flash/reboot",          cgiRebootFirmware,               NULL, NULL,0 },
#endif
   {"*",                      cgiEspFsHook,                    NULL, NULL,0 },     // Catch-all cgi function for the filesystem
   {NULL, NULL, NULL, NULL,0}
};

static int ICACHE_FLASH_ATTR appPassFn( HttpdConnData *connData, int no, char *user, int userLen, char *pass, int passLen )
{
   if( no == 0 )
   {
      strcpy( user, "admin" );
      strcpy( pass, "welc0me" );
      return 1;
// Add more users this way. Check against incrementing no for each user added.
// } else if ( no==1 ) {
//    os_strcpy( user, "user1" );
//    os_strcpy( pass, "something" );
//    return 1;
   }
    cgiServeDeviceDescription(connData);
   return 0;
}

static void* ICACHE_FLASH_ATTR appWebsocketBcast( void *arg )
{
   char buf[256];
   static int count = 0;

   while( 1 )
   {
      count++;
      int buflen = snprintf( buf, sizeof( buf ), "Up for %d minutes %d seconds!\n", count / 60, count % 60 );

      if( buflen < sizeof( buf ) )
         cgiWebsockBroadcast( &httpdFreertosInstance.httpdInstance, "/websocket/ws.cgi", buf, buflen, WEBSOCK_FLAG_NONE );

      sleep( 1 );
   }

   return NULL;
}


static void ICACHE_FLASH_ATTR appWebsocketRecv( Websock *ws, char *data, int len, int flags )
{
   char buf[256];

   int buflen = snprintf( buf, sizeof( buf ), "You sent: " );

   for( int i = 0; i < len; i++ )
      buf[ buflen++ ] = data[ i ];
   buf[ buflen++ ] = 0;

   cgiWebsocketSend( &httpdFreertosInstance.httpdInstance, ws, buf, buflen, WEBSOCK_FLAG_NONE );
}

void ICACHE_FLASH_ATTR appWebsocketConnect( Websock *ws )
{
   ESP_LOGD( TAG, "Websocket: connect" );

   ws->recvCb = ( WsRecvCb ) appWebsocketRecv;
   cgiWebsocketSend( &httpdFreertosInstance.httpdInstance, ws, "Hi, Websocket!", 14, WEBSOCK_FLAG_NONE );
}

static void ICACHE_FLASH_ATTR appEchoWebsocketRecv( Websock *ws, char *data, int len, int flags )
{
   ESP_LOGD( TAG, "EchoWs: echo, len=%d", len );
   cgiWebsocketSend( &httpdFreertosInstance.httpdInstance, ws, data, len, flags );
}

void ICACHE_FLASH_ATTR appEchoWebsocketConnect( Websock *ws )
{
   ESP_LOGD( TAG, "EchoWs: connect" );
   ws->recvCb = ( WsRecvCb ) appEchoWebsocketRecv;
}

void appHttpServer( void* parameter )
{

   ESP_LOGD( TAG, "espFsInit");
   espFsInit( ( void* ) out_espfs_start );
   const int maxConnections = 8;
   int connectionMemorySize = sizeof( RtosConnType ) * maxConnections;
   char *connectionMemory = (char*)malloc( connectionMemorySize );
   ESP_LOGD( TAG, "Allocate %d bytes of memory for %1d connections at 0x%08x", connectionMemorySize, maxConnections, ( uint32_t )connectionMemory );
   if( NULL == connectionMemory )
   {
      ESP_LOGE( TAG, "Cannot allocate %d bytes for connection memory", connectionMemorySize );
      return ;
   }
   // start the http daemon
#ifndef CONFIG_ESPHTTPD_SSL_SUPPORT
   int listenPort = 80;
   httpdFreertosInit( &httpdFreertosInstance, builtInUrls, listenPort,
                      connectionMemory, maxConnections, HTTPD_FLAG_NONE );
#else
   int listenPort = 443;
   httpdFreertosInit( &httpdFreertosInstance, builtInUrls, listenPort,
                      connectionMemory, maxConnections, HTTPD_FLAG_SSL );
#endif
   ESP_LOGD( TAG, "creating httpd on port %d", listenPort );
/*
   while( true )
   {
      // ESP_LOGD( TAG, "Running\r\n" );
      sleep( 10 );  // in seconds
   }
   free( connectionMemory );
   */
   vTaskDelete(NULL);
}
