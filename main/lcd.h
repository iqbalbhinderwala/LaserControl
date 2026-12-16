#pragma once
#ifdef __cplusplus
extern "C"
{
#endif

int lcd_printf(const char* format, ...);
void display_init();
extern const char charMap[96][8];
    
#ifdef __cplusplus
}
#endif
