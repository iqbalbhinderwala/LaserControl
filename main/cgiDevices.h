#pragma once
#include "stdio.h"
#include "esp.h"
#include "httpd.h"
#include "cgi.h"
#include "espfs.h"
#include "httpd-platform.h"


#ifdef __cplusplus
extern "C" {
#endif
    
    
CgiStatus ICACHE_FLASH_ATTR cgiServeDeviceDescription(HttpdConnData *connData);

#ifdef __cplusplus
}
#endif
