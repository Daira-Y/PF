#include "theme_ui.h"

#include "lvgl.h"
#include "screens.h"

/* Modo nocturno: solo color; no posicion, tamano, padding, eventos ni fuentes. */
static lv_color_t screen_bg(bool n){return lv_color_hex(n?0x0b1220:0xfbfcff);}
static lv_color_t card_bg(bool n){return lv_color_hex(n?0x1e293b:0xffffff);}
static lv_color_t pressed_bg(bool n){return lv_color_hex(n?0x273549:0xf1f1f1);}
static lv_color_t border_c(bool n){return lv_color_hex(n?0x475569:0xd1d5db);}
static lv_color_t nav_bg(bool n){return lv_color_hex(n?0x020617:0x0f2d4a);}
static lv_color_t fg_c(bool n){return lv_color_hex(n?0xf8fafc:0x0f2d4a);}
static lv_color_t icon_c(bool n){return lv_color_hex(n?0x93c5fd:0x00457b);}
static lv_color_t white_c(void){return lv_color_hex(0xffffff);}

static bool is_navbar(lv_obj_t *o){return o==objects.nav_bar||o==objects.nav_bar_1||o==objects.nav_bar_3||o==objects.nav_bar_6||o==objects.nav_bar_5||o==objects.nav_bar_4||o==objects.nav_bar_7||o==objects.nav_bar_2||o==objects.nav_bar_8;}
static bool is_label(lv_obj_t *o){return lv_obj_check_type(o,&lv_label_class);}
static bool keep_label(lv_obj_t *o){return o==objects.card_state_text||o==objects.card_state_text_1||o==objects.card_state_text_2||o==objects.card_state_text_3||o==objects.card_state_text_4||o==objects.card_state_text_5||o==objects.card_state_text_6;}

static uint32_t c32(lv_color_t c){return lv_color_to32(c);}
static int chan(uint32_t v,int s){return (int)((v>>s)&0xff);}
static bool contrast_ok(lv_color_t a,lv_color_t b)
{
    uint32_t x=c32(a),y=c32(b);
    int dr=chan(x,16)-chan(y,16), dg=chan(x,8)-chan(y,8), db=chan(x,0)-chan(y,0);
    return (dr*dr+dg*dg+db*db) > 60*60;
}
static bool light(lv_color_t c){int r=chan(c32(c),16),g=chan(c32(c),8),b=chan(c32(c),0);return (r*30+g*59+b*11)/100>150;}

static lv_color_t parent_bg(lv_obj_t *o)
{
    lv_obj_t *p=lv_obj_get_parent(o); while(p){ if(lv_obj_get_style_bg_opa(p,LV_PART_MAIN)>=LV_OPA_50) return lv_obj_get_style_bg_color(p,LV_PART_MAIN); p=lv_obj_get_parent(p); }
    return screen_bg(true);
}

static void set_text(lv_obj_t *o,lv_color_t c,lv_part_t part,lv_state_t st){lv_obj_set_style_text_color(o,c,part|st);}
static void set_text_all(lv_obj_t *o,lv_color_t c,lv_part_t part)
{
    const uint32_t st[]={LV_STATE_DEFAULT,LV_STATE_PRESSED,LV_STATE_HOVERED,LV_STATE_FOCUSED,LV_STATE_FOCUS_KEY,LV_STATE_EDITED,LV_STATE_CHECKED,LV_STATE_DISABLED};
    for(size_t i=0;i<sizeof(st)/sizeof(st[0]);i++) set_text(o,c,part,(lv_state_t)st[i]);
}

static void surface(lv_obj_t *o,bool night)
{
    if(!o||!lv_obj_is_valid(o)||is_label(o)) return;
    /* solo recolorea fondos blancos/claros problematicos; no toca diseno */
    lv_color_t cur=lv_obj_get_style_bg_color(o,LV_PART_MAIN);
    bool white_bg=lv_obj_get_style_bg_opa(o,LV_PART_MAIN)>=LV_OPA_COVER && light(cur);
    if(!white_bg) return;

    const uint32_t st[]={LV_STATE_DEFAULT,LV_STATE_PRESSED,LV_STATE_HOVERED,LV_STATE_FOCUSED,LV_STATE_CHECKED};
    for(size_t i=0;i<sizeof(st)/sizeof(st[0]);i++){
        lv_obj_set_style_bg_color(o,card_bg(night),LV_PART_MAIN|st[i]);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_MAIN|st[i]);
        lv_obj_set_style_border_color(o,border_c(night),LV_PART_MAIN|st[i]);
    }
}

static void force_surface(lv_obj_t *o,bool night)
{
    if(!o||!lv_obj_is_valid(o)||is_label(o)) return;
    const uint32_t st[]={LV_STATE_DEFAULT,LV_STATE_PRESSED,LV_STATE_HOVERED,LV_STATE_FOCUSED,LV_STATE_CHECKED};
    for(size_t i=0;i<sizeof(st)/sizeof(st[0]);i++){
        lv_obj_set_style_bg_color(o,card_bg(night),LV_PART_MAIN|st[i]);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_MAIN|st[i]);
        lv_obj_set_style_border_color(o,border_c(night),LV_PART_MAIN|st[i]);
    }
}
static void editable(lv_obj_t *o,bool night)
{
    if(!o||!lv_obj_is_valid(o)) return;
    surface(o,night);
    lv_color_t f=light(parent_bg(o))?lv_color_hex(0x0f2d4a):lv_color_hex(0xf8fafc); if(!night) f=fg_c(false);
    set_text_all(o,night?lv_color_hex(0xf8fafc):f,LV_PART_MAIN); set_text_all(o,night?lv_color_hex(0xf8fafc):f,LV_PART_SELECTED);
    set_text_all(o,night?lv_color_hex(0xf8fafc):f,LV_PART_ITEMS); set_text_all(o,night?lv_color_hex(0xf8fafc):f,LV_PART_INDICATOR); set_text_all(o,night?lv_color_hex(0xf8fafc):f,LV_PART_CURSOR);
    const uint32_t st[]={LV_STATE_DEFAULT,LV_STATE_PRESSED,LV_STATE_HOVERED,LV_STATE_FOCUSED,LV_STATE_EDITED,LV_STATE_CHECKED};
    for(size_t i=0;i<sizeof(st)/sizeof(st[0]);i++){
        lv_obj_set_style_bg_color(o,card_bg(night),LV_PART_MAIN|st[i]);
        lv_obj_set_style_bg_color(o,pressed_bg(night),LV_PART_SELECTED|st[i]);
        lv_obj_set_style_bg_color(o,pressed_bg(night),LV_PART_ITEMS|st[i]);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_MAIN|st[i]);
    }
}

static void dropdown_list(lv_obj_t *dd,bool night)
{
    lv_obj_t *list=lv_dropdown_get_list(dd); if(!list||!lv_obj_is_valid(list)) return; surface(list,night);
    set_text_all(list,fg_c(night),LV_PART_MAIN); set_text_all(list,fg_c(night),LV_PART_SELECTED); set_text_all(list,fg_c(night),LV_PART_ITEMS);
    uint32_t cnt=lv_obj_get_child_cnt(list);
    for(uint32_t i=0;i<cnt;i++){
        lv_obj_t *c=lv_obj_get_child(list,i); if(!c) continue; set_text_all(c,fg_c(night),LV_PART_MAIN);
        if(lv_obj_check_type(c,&lv_btn_class)){
            lv_obj_set_style_bg_color(c,card_bg(night),LV_PART_MAIN|LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(c,pressed_bg(night),LV_PART_MAIN|LV_STATE_PRESSED);
            lv_obj_set_style_bg_color(c,pressed_bg(night),LV_PART_MAIN|LV_STATE_CHECKED);
            lv_obj_set_style_bg_opa(c,LV_OPA_COVER,LV_PART_MAIN|LV_STATE_DEFAULT);
        }
    }
}

static void tree(lv_obj_t *o,bool night)
{
    if(!o||!lv_obj_is_valid(o)) return;
    if(is_navbar(o)||o==objects.footer) return;

    if(!night) return;

    if(is_label(o)&&!keep_label(o)){
        lv_color_t cur=lv_obj_get_style_text_color(o,LV_PART_MAIN);
        if(!contrast_ok(cur,parent_bg(o))) set_text_all(o,light(parent_bg(o))?lv_color_hex(0x0f2d4a):lv_color_hex(0xf8fafc),LV_PART_MAIN);
    }

    bool ed=lv_obj_check_type(o,&lv_textarea_class)||lv_obj_check_type(o,&lv_roller_class)||lv_obj_check_type(o,&lv_list_class)||lv_obj_check_type(o,&lv_dropdown_class);
    if(ed){ editable(o,night); if(lv_obj_check_type(o,&lv_dropdown_class)) dropdown_list(o,night); }

    uint32_t c=lv_obj_get_child_cnt(o); for(uint32_t i=0;i<c;i++) tree(lv_obj_get_child(o,i),night);
}

static void cards(bool night)
{
    lv_obj_t *a[]={objects.card,objects.card_1,objects.card_2,objects.card_3,objects.card_4,objects.card_5,objects.card_sensors,
        objects.sensor_selection,objects.sensor_calibration,objects.sensor1,objects.sensor2,objects.sensor3,objects.sensor4,objects.sensor5,objects.top_calibration,objects.cont_instr_calib,
        objects.sensor_selection_1,objects.sensor_calibration_1,objects.list_alarms_limits,objects.sensor1_1,objects.sensor2_1,objects.sensor3_1,objects.sensor4_1,objects.sensor5_1,objects.sensor6_1,
        objects.sw_active_limits_alarms,objects.txtarea_limits_alarms,objects.txtarea_limits_alarms1,objects.txtarea_limits_alarms2,objects.dpdwn_limits_alarms,objects.dpdwn_limits_alarms1,objects.btn_cancel_limits_alarms,objects.btn_limitsalarms2,
        objects.card_8,objects.card_9,objects.card_10,objects.card_11,objects.card_12,objects.selection_sensor_1,objects.tabview_history,objects.dpdwn_filter_history1,objects.dpdwn_filter_history,
        objects.card_13,objects.card_14,objects.card_16,objects.card_17,objects.card_18,objects.dpdwn_main,objects.wi_fi_details,objects.wifi_list,objects.input_wifi_details_pass};
    for(size_t i=0;i<sizeof(a)/sizeof(a[0]);i++) if(a[i]) force_surface(a[i],night);
}

static void dropdowns(bool night)
{
    lv_obj_t *d[]={objects.dpdwn_main,objects.dpdwn_filter_history1,objects.dpdwn_filter_history,objects.dropdown_details_parameters,objects.dpdwn_limits_alarms,objects.dpdwn_limits_alarms1};
    for(size_t i=0;i<sizeof(d)/sizeof(d[0]);i++) if(d[i]){editable(d[i],night);dropdown_list(d[i],night);}
}

static void icons(bool night)
{
    lv_obj_t *a[]={objects.card_parameter_15,objects.card_parameter_13,objects.card_parameter_14,objects.card_parameter_16,objects.card_parameter_17,objects.card_unit_2};
    for(size_t i=0;i<sizeof(a)/sizeof(a[0]);i++) if(a[i]) lv_obj_set_style_text_color(a[i],icon_c(night),LV_PART_MAIN|LV_STATE_DEFAULT);
}

static void nav_footer(bool night)
{
    lv_obj_t *n[]={objects.nav_bar,objects.nav_bar_1,objects.nav_bar_3,objects.nav_bar_6,objects.nav_bar_5,objects.nav_bar_4,objects.nav_bar_7,objects.nav_bar_2,objects.nav_bar_8};
    for(size_t i=0;i<sizeof(n)/sizeof(n[0]);i++) if(n[i]) lv_obj_set_style_bg_color(n[i],nav_bg(night),LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_t *w[]={objects.navbar_title,objects.navbar_time,objects.navbar_title_1,objects.navbar_time_1,objects.navbar_title_3,objects.navbar_time_3,objects.navbar_title_6,objects.navbar_time_6,
        objects.navbar_title_5,objects.navbar_time_5,objects.navbar_title_4,objects.navbar_time_4,objects.navbar_title_7,objects.navbar_time_7,objects.navbar_title_2,objects.navbar_time_2,objects.navbar_title_8,objects.navbar_time_8,
        objects.navbar_state_text,objects.navbar_state_text_2,objects.navbar_state_text_6,objects.navbar_state_text_4,objects.navbar_state_text_13,objects.btn_home_main,objects.btn_calibration_main,objects.btn_wifi_main,objects.dpdwn_main};
    for(size_t i=0;i<sizeof(w)/sizeof(w[0]);i++) if(w[i]) set_text(w[i],white_c(),LV_PART_MAIN,LV_STATE_DEFAULT);
}

static void overlays(bool night)
{
    lv_obj_t *top=lv_layer_top(); if(!top) return; uint32_t c=lv_obj_get_child_cnt(top);
    for(uint32_t i=0;i<c;i++){
        lv_obj_t *r=lv_obj_get_child(top,i); if(!r||!lv_obj_is_valid(r)) continue;
        bool full=lv_obj_get_width(r)>=lv_disp_get_hor_res(NULL)&&lv_obj_get_height(r)>=lv_disp_get_ver_res(NULL);
        if(!full) force_surface(r,night);
        tree(r,night);
    }
}
void theme_apply(bool night)
{
    lv_obj_t *scr[]={objects.main,objects.calibration,objects.details_parameters,objects.diagnostic,objects.history,objects.limites_alarmas,objects.limites_alarmas2,objects.settings,objects.wi_fi_config};
    for(size_t i=0;i<sizeof(scr)/sizeof(scr[0]);i++) if(scr[i]) lv_obj_set_style_bg_color(scr[i],screen_bg(night),LV_PART_MAIN|LV_STATE_DEFAULT);
    if(night){cards(true);dropdowns(true);}
    for(size_t i=0;i<sizeof(scr)/sizeof(scr[0]);i++) if(scr[i]) tree(scr[i],night);
    if(night){cards(true);dropdowns(true);icons(true);overlays(true);}
    nav_footer(night);
}
