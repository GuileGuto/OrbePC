/* lv_conf.h -- OrbePC (LVGL 8.3.x). So' o necessario; o resto usa o padrao. */
#ifndef LV_CONF_H
#define LV_CONF_H
#include <stdint.h>

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0          /* o LovyanGFX recebe RGB565 nativo */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (48U * 1024U)
#define LV_DISP_DEF_REFR_PERIOD 33  /* ~30 Hz */

#ifdef ARDUINO
  #define LV_TICK_CUSTOM 1
  #define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
  #define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())
#else
  #define LV_TICK_CUSTOM 1
  #define LV_TICK_CUSTOM_INCLUDE "sim_tick.h"
  #define LV_TICK_CUSTOM_SYS_TIME_EXPR (sim_millis())
#endif

#define LV_USE_LOG 0
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_BASIC 0
#define LV_USE_THEME_MONO 0
#define LV_DRAW_COMPLEX 1
#define LV_SHADOW_CACHE_SIZE 0

/* fontes proprias (Barlow Condensed); nenhuma Montserrat */
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_DEFAULT &fnt_lbl16
#define LV_FONT_CUSTOM_DECLARE LV_FONT_DECLARE(fnt_lbl16) LV_FONT_DECLARE(fnt_lbl20) \
                               LV_FONT_DECLARE(fnt_num64) LV_FONT_DECLARE(fnt_num80)

/* widgets usados */
#define LV_USE_ARC 1
#define LV_USE_LABEL 1
#define LV_USE_IMG 1
#define LV_USE_BAR 0
#define LV_USE_BTN 0
#define LV_USE_BTNMATRIX 0
#define LV_USE_CANVAS 0
#define LV_USE_CHECKBOX 0
#define LV_USE_DROPDOWN 0
#define LV_USE_LINE 0
#define LV_USE_ROLLER 0
#define LV_USE_SLIDER 0
#define LV_USE_SWITCH 0
#define LV_USE_TEXTAREA 0
#define LV_USE_TABLE 0
#define LV_USE_CALENDAR 0
#define LV_USE_CHART 0
#define LV_USE_COLORWHEEL 0
#define LV_USE_IMGBTN 0
#define LV_USE_KEYBOARD 0
#define LV_USE_LED 0
#define LV_USE_LIST 0
#define LV_USE_MENU 0
#define LV_USE_METER 0
#define LV_USE_MSGBOX 0
#define LV_USE_SPAN 0
#define LV_USE_SPINBOX 0
#define LV_USE_SPINNER 0
#define LV_USE_TABVIEW 0
#define LV_USE_TILEVIEW 0
#define LV_USE_WIN 0
#define LV_USE_ANIMIMG 0
#define LV_USE_FLEX 1
#define LV_USE_GRID 0
#endif
