#pragma once

#include "httpd.h"

#ifdef __cplusplus
extern "C" {
#endif
CgiStatus cgiLed( HttpdConnData *connData );
CgiStatus tplLed( HttpdConnData *connData, char *token, void **arg );
CgiStatus tplCounter( HttpdConnData *connData, char *token, void **arg );

#ifdef __cplusplus
}
#endif
