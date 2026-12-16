#include "cgiDevices.h"


ICACHE_RODATA_ATTR const char FAUXMO_TCP_HEADERS[] =
    "HTTP/1.1 %s\r\n"
    "Content-Type: %s\r\n"
    "Content-Length: %d\r\n"
    "Connection: close\r\n\r\n";

ICACHE_RODATA_ATTR const char FAUXMO_TCP_STATE_RESPONSE[] = "["
    "{\"success\":{\"/lights/%d/state/on\":%s}},"
    "{\"success\":{\"/lights/%d/state/bri\":%d}}"   // not needed?
"]";

// Working with gen1 and gen3, ON/OFF/%, gen3 requires TCP port 80
ICACHE_RODATA_ATTR const char FAUXMO_DEVICE_JSON_TEMPLATE[] = "{"
    "\"type\":\"Extended Color Light\","
    "\"name\":\"%s\","
    "\"uniqueid\":\"%s-%d\","
    "\"modelid\":\"LCT007\","
    "\"state\":{"
        "\"on\":%s,\"bri\":%d,\"xy\":[0,0],\"reachable\": true"
    "},"
    "\"capabilities\":{"
        "\"certified\":false,"
        "\"streaming\":{\"renderer\":true,\"proxy\":false}"
    "},"
    "\"swversion\":\"5.105.0.21169\""
"}";
    
char FAUXMO_DESCRIPTION_TEMPLATE[] =
"<?xml version=\"1.0\" ?>"
"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
    "<specVersion><major>1</major><minor>0</minor></specVersion>"
    "<URLBase>http://192.168.0.188:80/</URLBase>"
    "<device>"
        "<deviceType>urn:schemas-upnp-org:device:Basic:1</deviceType>"
        "<friendlyName>Philips hue (A.B.C.D.E)</friendlyName>"
        "<manufacturer>Royal Philips Electronics</manufacturer>"
        "<manufacturerURL>http://www.philips.com</manufacturerURL>"
        "<modelDescription>Philips hue Personal Wireless Lighting</modelDescription>"
        "<modelName>Philips hue bridge 2012</modelName>"
        "<modelNumber>929000226503</modelNumber>"
        "<modelURL>http://www.meethue.com</modelURL>"
        "<serialNumber>12345678</serialNumber>"
        "<UDN>uuid:2f402f80-da50-11e1-9b23-ABCDEFG</UDN>"
        "<presentationURL>index.html</presentationURL>"
    "</device>"
"</root>";
    
char FAUXMO_UDP_RESPONSE_TEMPLATE[] =
    "HTTP/1.1 200 OK\r\n"
    "EXT:\r\n"
    "CACHE-CONTROL: max-age=100\r\n" // SSDP_INTERVAL
    "LOCATION: http://%d.%d.%d.%d:%d/description.xml\r\n"
    "SERVER: FreeRTOS/6.0.5, UPnP/1.0, IpBridge/1.17.0\r\n" // _modelName, _modelNumber
    "hue-bridgeid: %s\r\n"
    "ST: urn:schemas-upnp-org:device:basic:1\r\n"  // _deviceType
    "USN: uuid:2f402f80-da50-11e1-9b23-%s::upnp:rootdevice\r\n" // _uuid::_deviceType
    "\r\n";


CgiStatus ICACHE_FLASH_ATTR cgiDevices(HttpdConnData *connData)
{
    
    return HTTPD_CGI_DONE;
}

#if 0
void udp_raw_recv(void *arg,
    struct udp_pcb *pcb,
    struct pbuf *p,
    const ip_addr_t *addr,
    u16_t port)
{
    LWIP_UNUSED_ARG(arg);
    if (p == NULL)
        return;
    char* buf = (char*)p->payload;
    buf[p->len] = 0;
    std::string inPayload(buf);
    if ((inPayload.find("M-SEARCH") != std::string::npos) &&
        (inPayload.find("upnp:rootdevice") != std::string::npos ||
         inPayload.find("device:basic:1") != std::string::npos))
    {
        ESP_LOGI("app_udp", "M-SEARCH found, UDP packet:\r\n");
    }
    pbuf_free(p);
}
#endif

CgiStatus ICACHE_FLASH_ATTR cgiServeDeviceDescription(HttpdConnData *connData)
{

    if (connData->isConnectionClosed) {
        return HTTPD_CGI_DONE;
    }
    //httpdSetTransferMode(connData, HTTPD_TRANSFER_NONE);
    httpdStartResponse(connData, 200);
    httpdHeader(connData, "Content-Type", "text/xml");
    //httpdHeader(connData,"Content-Length", "765");
    httpdEndHeaders(connData);

    httpdSend(connData, FAUXMO_DESCRIPTION_TEMPLATE, -1);

    return HTTPD_CGI_DONE;
}