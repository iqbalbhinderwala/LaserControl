set(COMPONENT_SRCS app_wifi.c auth.c base64.c captdns.c cgi.c cgiredirect.c cgiwebsocket.c espfs.c httpd.c httpdespfs.c httpd-freertos.c keys.c leds.c main.cpp sha1.c cgiDevices.cpp app_graph.cpp characters.c ili9341_lcd.c a2d.cpp app_main.cpp app_httpd.cpp ../html/graph.html ../html/js/websocket.js ssd1306_lcd.cpp switchpulse.cpp globals.cpp)
set(COMPONENT_ADD_INCLUDEDIRS ".")

register_component()
component_compile_definitions(CONFIG_WPS_BTN_GPIO=3 CONFIG_ESPHTTPD_MAX_CONNECTIONS=4 CONFIG_USE_WPS_BTN=1)
#target_compile_definitions(main PUBLIC CONFIG_ESPHTTPD_MAX_CONNECTIONS=4 CONFIG_USE_WPS_BTN=1)
target_add_binary_data(${COMPONENT_TARGET} "./out.espfs" EMBEDDED)
