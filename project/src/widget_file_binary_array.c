#pragma anon_unions
#include "widget_file_binary_array.h"
#include "widget_config_json.h"
#include "icon_switch_select_2_png.h"
#include "img/LED_ON_png.h"
#include "img/LED_OFF_png.h"
#include "img/red_png.h"
#include "img/green_png.h"
#include "img/blue_png.h"
#include "img/yello_png.h"
#include "img/purple_png.h"
#include "img/cyan_png.h"
#include "img/yello_png.h"
#include "img/white_png.h"
#include "img/orange_png.h"
#include "img/Light_png.h"
#include "img/mod_png.h"
#include "img/Steady_On_png.h"
#include "img/Blink_png.h"
#include "img/Breath_png.h"
#include "img/Flow_png.h"
#include "img/Warning_png.h"
#include "img/power_on_png.h"
#include "img/power_off_png.h"
#include "img/usart_on_png.h"
#include "img/usart_off_png.h"


static T_DjiWidgetFileBinaryArray s_widgetFileBinaryArrayList[] = {
    {widget_config_json_fileName, widget_config_json_fileSize, widget_config_json_fileBinaryArray},
    {icon_switch_select_2_png_fileName, icon_switch_select_2_png_fileSize, icon_switch_select_2_png_fileBinaryArray},
    {LED_ON_png_fileName, LED_ON_png_fileSize, LED_ON_png_fileBinaryArray},
    {LED_OFF_png_fileName, LED_OFF_png_fileSize, LED_OFF_png_fileBinaryArray},
    {red_png_fileName, red_png_fileSize, red_png_fileBinaryArray},
    {green_png_fileName, green_png_fileSize, green_png_fileBinaryArray},
    {blue_png_fileName, blue_png_fileSize, blue_png_fileBinaryArray},
    {yello_png_fileName, yello_png_fileSize, yello_png_fileBinaryArray},
    {purple_png_fileName, purple_png_fileSize, purple_png_fileBinaryArray},
    {cyan_png_fileName, cyan_png_fileSize, cyan_png_fileBinaryArray},
    {white_png_fileName, white_png_fileSize, white_png_fileBinaryArray},
    {orange_png_fileName, orange_png_fileSize, orange_png_fileBinaryArray},
    {Light_png_fileName, Light_png_fileSize, Light_png_fileBinaryArray},
    {mod_png_fileName, mod_png_fileSize, mod_png_fileBinaryArray},
    {Steady_On_png_fileName, Steady_On_png_fileSize, Steady_On_png_fileBinaryArray},
    {Blink_png_fileName, Blink_png_fileSize, Blink_png_fileBinaryArray},
    {Breath_png_fileName, Breath_png_fileSize, Breath_png_fileBinaryArray},
    {Flow_png_fileName, Flow_png_fileSize, Flow_png_fileBinaryArray},
    {Warning_png_fileName, Warning_png_fileSize, Warning_png_fileBinaryArray},
    {power_on_png_fileName, power_on_png_fileSize, power_on_png_fileBinaryArray},
    {power_off_png_fileName, power_off_png_fileSize, power_off_png_fileBinaryArray},
    {usart_on_png_fileName, usart_on_png_fileSize, usart_on_png_fileBinaryArray},
    {usart_off_png_fileName, usart_off_png_fileSize, usart_off_png_fileBinaryArray},
};

uint32_t g_WidgetBinaryArrayCount = sizeof(s_widgetFileBinaryArrayList) / sizeof(T_DjiWidgetFileBinaryArray);
T_DjiWidgetFileBinaryArray *g_WidgetFileBinaryArrayList = s_widgetFileBinaryArrayList;
