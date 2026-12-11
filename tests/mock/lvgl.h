#pragma once
#include <stdint.h>
struct lv_obj_t{};struct lv_event_t{};typedef int lv_event_code_t;typedef uint32_t lv_color_t;typedef void(*lv_event_cb_t)(lv_event_t*);
enum{LV_EVENT_CLICKED,LV_EVENT_PRESSED,LV_EVENT_LONG_PRESSED_REPEAT,LV_EVENT_SHORT_CLICKED,LV_EVENT_LONG_PRESSED,LV_EVENT_READY,LV_EVENT_CANCEL,LV_OPA_COVER,LV_OBJ_FLAG_SCROLLABLE,LV_OBJ_FLAG_HIDDEN,LV_LABEL_LONG_DOT,LV_ALIGN_TOP_LEFT};
#define OBJFN(x) lv_obj_t* x(lv_obj_t*);
OBJFN(lv_obj_create) OBJFN(lv_btn_create) OBJFN(lv_label_create) OBJFN(lv_textarea_create) OBJFN(lv_keyboard_create)
#undef OBJFN
lv_obj_t*lv_obj_get_child(lv_obj_t*,int32_t);lv_event_code_t lv_event_get_code(lv_event_t*);void*lv_event_get_user_data(lv_event_t*);const char*lv_textarea_get_text(lv_obj_t*);lv_color_t lv_color_hex(uint32_t);lv_color_t lv_color_white();
void lv_obj_set_pos(lv_obj_t*,int,int);void lv_obj_set_size(lv_obj_t*,int,int);void lv_obj_set_width(lv_obj_t*,int);void lv_obj_set_align(lv_obj_t*,int);void lv_obj_clear_flag(lv_obj_t*,int);void lv_obj_add_flag(lv_obj_t*,int);void lv_obj_del_async(lv_obj_t*);void lv_obj_center(lv_obj_t*);void lv_obj_add_event_cb(lv_obj_t*,lv_event_cb_t,lv_event_code_t,void*);
void lv_label_set_long_mode(lv_obj_t*,int);void lv_label_set_text(lv_obj_t*,const char*);void lv_textarea_set_one_line(lv_obj_t*,bool);void lv_textarea_set_max_length(lv_obj_t*,uint32_t);void lv_textarea_set_text(lv_obj_t*,const char*);void lv_keyboard_set_textarea(lv_obj_t*,lv_obj_t*);
#define STYLE(x) void lv_obj_set_style_##x(lv_obj_t*,int,int);
STYLE(pad_all) STYLE(border_width) STYLE(radius) STYLE(bg_color) STYLE(bg_opa) STYLE(text_color) STYLE(shadow_width) STYLE(border_color)
#undef STYLE

enum{LV_PART_MAIN,LV_PART_INDICATOR,LV_ANIM_OFF,LV_EVENT_VALUE_CHANGED};
lv_obj_t* lv_slider_create(lv_obj_t*);void lv_slider_set_range(lv_obj_t*,int,int);int lv_slider_get_value(lv_obj_t*);void lv_slider_set_value(lv_obj_t*,int,int);

enum{LV_EVENT_PRESSING,LV_OBJ_FLAG_CLICKABLE};

const char* lv_label_get_text(const lv_obj_t*);

enum{LV_TEXT_ALIGN_CENTER};
void lv_obj_set_style_text_align(lv_obj_t*,int,int);
// MAIN syntax mock declarations (not implementations or a target LVGL build).
struct lv_font_t{};
#define LV_FONT_DEFAULT ((const lv_font_t*)nullptr)
enum{LV_STATE_DEFAULT=0,LV_STATE_PRESSED=1,LV_STATE_FOCUSED=2,LV_LABEL_LONG_CLIP=100,LV_OPA_TRANSP=0,LV_PART_KNOB=101,LV_TEXT_ALIGN_LEFT=102,LV_TEXT_ALIGN_RIGHT=103};
void lv_obj_del(lv_obj_t*);void lv_scr_load(lv_obj_t*);void lv_obj_move_foreground(lv_obj_t*);void lv_obj_set_style_text_font(lv_obj_t*,const lv_font_t*,int);void lv_obj_set_style_text_opa(lv_obj_t*,int,int);
