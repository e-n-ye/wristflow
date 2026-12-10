#include "product_ui.h"
#include "aod_view.h"
#include "watchface.h"
#include "weather.h"
#include "wristflow_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t ticks, requests;
static uint8_t pixels[390*40*4];
static lv_indev_data_t pointer;
static wristflow_ui_shell_t *shell;
static wristflow_settings_t submitted;
static const char *renders;
static uint32_t tick(void) { return ticks; }
static void flush(lv_display_t *d,const lv_area_t *a,uint8_t *p)
{ (void)a;(void)p;lv_display_flush_ready(d); }
static void light(uint8_t value,void *context) { (void)value;(void)context; }
static void read_pointer(lv_indev_t *input,lv_indev_data_t *data)
{ (void)input;*data=pointer; }
static uint32_t save(const wristflow_settings_t *settings,void *context)
{ (void)context;submitted=*settings;return ++requests; }
static wristflow_save_state_t status(uint32_t id,void *context)
{ (void)context;assert(id<=requests);return WRISTFLOW_SAVE_DONE; }
static void advance(unsigned ms)
{
    for(unsigned i=0;i<ms;i+=16) { ticks+=16;lv_timer_handler();if(shell) wristflow_ui_shell_sync_settings_save(shell); }
    lv_obj_update_layout(lv_screen_active());
}
static lv_obj_t *named(lv_obj_t *root,const char *name)
{ lv_obj_t *obj=lv_obj_find_by_name(root,name);if(!obj)fprintf(stderr,"missing %s\n",name);assert(obj);return obj; }
static wristflow_settings_t settings(void)
{ wristflow_settings_t result;assert(wristflow_ui_shell_get_settings(shell,&result));return result; }
static void press(const char *name)
{
    lv_obj_t *obj=named(lv_screen_active(),name);
    lv_obj_scroll_to_view(obj,LV_ANIM_OFF);advance(32);
    lv_area_t area;lv_obj_get_coords(obj,&area);
    pointer.point=(lv_point_t){(area.x1+area.x2)/2,(area.y1+area.y2)/2};
    assert(pointer.point.x>=0 && pointer.point.x<390 && pointer.point.y>=0 && pointer.point.y<450);
    pointer.state=LV_INDEV_STATE_PRESSED;advance(32);
    pointer.state=LV_INDEV_STATE_RELEASED;advance(240);
}
static void back(void) { assert(wristflow_ui_shell_back(shell));advance(240); }
static void open(wristflow_surface_t surface) { assert(wristflow_ui_shell_open(shell,surface));advance(240); }
static void glyphs(lv_obj_t *obj)
{
    if(lv_obj_has_flag(obj,LV_OBJ_FLAG_HIDDEN)) return;
    if(lv_obj_check_type(obj,&lv_label_class)) {
        const unsigned char *p=(const unsigned char *)lv_label_get_text(obj);
        const lv_font_t *font=lv_obj_get_style_text_font(obj,0);
        while(*p) {
            uint32_t cp=*p++;
            if(cp>=0xe0){cp=((cp&15)<<12)|((p[0]&63)<<6)|(p[1]&63);p+=2;}
            else if(cp>=0xc0)cp=((cp&31)<<6)|(*p++&63);
            if(cp=='\n')continue;
            lv_font_glyph_dsc_t glyph;
            if(!lv_font_get_glyph_dsc(font,&glyph,cp,0)||glyph.is_placeholder) {
                fprintf(stderr,"missing glyph U+%04x in %s\n",cp,lv_label_get_text(obj));assert(false);
            }
        }
    }
    for(unsigned i=0;i<lv_obj_get_child_count(obj);++i)glyphs(lv_obj_get_child(obj,i));
}
static void snapshot(const char *name)
{
    glyphs(lv_screen_active());
    lv_draw_buf_t *b=lv_snapshot_take(lv_screen_active(),LV_COLOR_FORMAT_RGB888);assert(b);
    char path[1024];snprintf(path,sizeof path,"%s/aod_%s.ppm",renders,name);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n390 450\n255\n");
    for(unsigned y=0;y<450;++y)for(unsigned x=0;x<390;++x){
        const uint8_t *p=b->data+y*b->header.stride+x*3;uint8_t rgb[]={p[2],p[1],p[0]};assert(fwrite(rgb,1,3,f)==3);
    }
    fclose(f);lv_draw_buf_destroy(b);
}
int main(int argc,char **argv)
{
    assert(argc==2);renders=argv[1];lv_init();lv_tick_set_cb(tick);
    lv_display_t *d=lv_display_create(390,450);lv_display_set_buffers(d,pixels,NULL,sizeof pixels,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(d,flush);
    lv_indev_t *input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_display(input,d);
    lv_indev_set_read_cb(input,read_pointer);lv_timer_set_period(lv_indev_get_read_timer(input),16);
    wristflow_ui_init("");
    wristflow_settings_t prefs=wristflow_settings_default();prefs.wrist_wake=true;
    wristflow_watch_snapshot_t clock=wristflow_product_snapshot(true,1792718880U);
    shell=wristflow_product_ui_create(&clock,&prefs,light,NULL);assert(shell);advance(240);
    wristflow_ui_shell_bind_settings_store(shell,save,status,NULL);
    assert(wristflow_ui_shell_key(shell));advance(240);open(WRISTFLOW_SURFACE_SETTINGS);
    press("settings_display");press("display_aod");snapshot("off");
    assert(lv_obj_has_state(named(lv_screen_active(),"aod_smart"),LV_STATE_DISABLED));
    unsigned before=requests;
    press("aod_scheduled");snapshot("power_confirmation");
    assert(settings().aod_mode==WRISTFLOW_AOD_OFF && settings().wrist_wake && requests==before);
    press("confirm_cancel");assert(requests==before);
    press("aod_scheduled");press("confirm_accept");snapshot("wrist_confirmation");
    assert(settings().aod_mode==WRISTFLOW_AOD_OFF && settings().wrist_wake && requests==before);
    press("choice_back");assert(settings().aod_mode==WRISTFLOW_AOD_OFF && requests==before);
    press("aod_scheduled");press("confirm_accept");press("choice_first");
    assert(settings().aod_mode==WRISTFLOW_AOD_SCHEDULED && !settings().wrist_wake);
    assert(submitted.aod_mode==WRISTFLOW_AOD_SCHEDULED && !submitted.wrist_wake && requests==before+1);
    snapshot("scheduled");
    press("aod_start");lv_roller_set_selected(named(lv_screen_active(),"time_hours"),22,LV_ANIM_OFF);
    press("time_accept");snapshot("same_time_rejected");
    assert(wristflow_ui_shell_navigation(shell)->surface==WRISTFLOW_SURFACE_AOD_START);
    assert(!lv_obj_has_flag(named(lv_screen_active(),"aod_time_error"),LV_OBJ_FLAG_HIDDEN));
    assert(settings().aod_start_minute==480);back();
    press("aod_start");lv_roller_set_selected(named(lv_screen_active(),"time_hours"),23,LV_ANIM_OFF);press("time_accept");
    assert(settings().aod_start_minute==1380);snapshot("overnight");
    press("aod_end");lv_roller_set_selected(named(lv_screen_active(),"time_hours"),7,LV_ANIM_OFF);back();
    assert(settings().aod_end_minute==1320);
    press("aod_info");snapshot("info");back();
    press("aod_off");prefs=settings();prefs.wrist_wake=true;assert(wristflow_ui_shell_configure(shell,&prefs));advance(32);
    press("aod_scheduled");press("confirm_accept");press("choice_second");
    assert(settings().aod_mode==WRISTFLOW_AOD_SCHEDULED && settings().wrist_wake);
    back();assert(!strcmp(lv_label_get_text(named(named(lv_screen_active(),"display_aod_styles"),"row_detail")),"跟随表盘"));
    press("display_aod_styles");snapshot("styles_follow");
    /* 12/10 UI-8b: fresh settings follow the face; 「大字」 previews its outline AOD. */
    assert(settings().aod_style==WRISTFLOW_AOD_FOLLOW);
    assert(lv_obj_get_scroll_x(named(lv_screen_active(),"aod_carousel"))==0);
    assert(!lv_obj_has_flag(named(named(lv_screen_active(),"aod_style_0"),"aod_thumb_large"),LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_has_flag(named(named(lv_screen_active(),"aod_style_0"),"aod_thumb_center"),LV_OBJ_FLAG_HIDDEN));
    assert(!strcmp(lv_label_get_text(named(lv_screen_active(),"aod_style_name")),"跟随表盘 · 已选"));
    /* Actual pointer drag must browse without applying the unselected style. */
    lv_area_t card;
    for(unsigned slot=1;slot<=2;++slot){
        pointer.point=(lv_point_t){300,230};pointer.state=LV_INDEV_STATE_PRESSED;advance(32);
        for(int x=280;x>=50;x-=20){pointer.point.x=x;advance(32);}
        pointer.state=LV_INDEV_STATE_RELEASED;advance(480);
        assert(lv_obj_get_scroll_x(named(lv_screen_active(),"aod_carousel"))==(int32_t)slot*266);
        lv_obj_get_coords(named(lv_screen_active(),slot==1?"aod_style_1":"aod_style_2"),&card);
        assert(card.x1==78 && card.x2==311);
        assert(settings().aod_style==WRISTFLOW_AOD_FOLLOW);snapshot(slot==1?"styles_center":"styles_corner");
    }
    assert(!strcmp(lv_label_get_text(named(lv_screen_active(),"aod_style_name")),"左上数字 · 点击应用"));
    press("aod_style_2");assert(settings().aod_style==WRISTFLOW_AOD_CORNER);
    assert(submitted.aod_style==WRISTFLOW_AOD_CORNER);
    assert(wristflow_ui_shell_navigation(shell)->surface==WRISTFLOW_SURFACE_DISPLAY_SETTINGS);
    assert(!strcmp(lv_label_get_text(named(named(lv_screen_active(),"display_aod_styles"),"row_detail")),"左上数字"));
    press("display_aod_styles");assert(lv_obj_get_scroll_x(named(lv_screen_active(),"aod_carousel"))==532);
    assert(strstr(lv_label_get_text(named(lv_screen_active(),"aod_style_name")),"已选"));
    /* Re-selecting the current card also leaves. An interrupted snap never
     * turns its release into a selection or outlives its picker screen. */
    press("aod_style_2");assert(wristflow_ui_shell_navigation(shell)->surface==WRISTFLOW_SURFACE_DISPLAY_SETTINGS);
    press("display_aod_styles");
    pointer.point=(lv_point_t){100,230};pointer.state=LV_INDEV_STATE_PRESSED;advance(32);
    pointer.point.x=270;advance(32);pointer.state=LV_INDEV_STATE_RELEASED;advance(32);
    back();assert(settings().aod_style==WRISTFLOW_AOD_CORNER);
    /* 12/10 UI-8d: with 「刻」 chosen, 「跟随表盘」 previews its outlined-hand AOD. */
    assert(!strcmp(wristflow_ui_shell_watchface_id(shell),"large"));
    assert(wristflow_ui_shell_set_watchface(shell,&wristflow_mark_watchface));advance(32);
    press("display_aod_styles");
    for(unsigned drag=0;drag<2;++drag){
        pointer.point=(lv_point_t){100,230};pointer.state=LV_INDEV_STATE_PRESSED;advance(32);
        for(int x=120;x<=340;x+=20){pointer.point.x=x;advance(32);}
        pointer.state=LV_INDEV_STATE_RELEASED;advance(480);
    }
    assert(lv_obj_get_scroll_x(named(lv_screen_active(),"aod_carousel"))==0);
    assert(!lv_obj_has_flag(named(named(lv_screen_active(),"aod_style_0"),"aod_thumb_mark"),LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_has_flag(named(named(lv_screen_active(),"aod_style_0"),"aod_thumb_large"),LV_OBJ_FLAG_HIDDEN));
    snapshot("styles_mark");back();
    assert(wristflow_ui_shell_set_watchface(shell,&wristflow_default_watchface));advance(32);
    uint8_t bytes[WRISTFLOW_SETTINGS_BYTES];prefs=settings();assert(wristflow_settings_encode(&prefs,bytes));
    wristflow_settings_t restored=wristflow_settings_default();assert(wristflow_settings_decode(&restored,bytes,sizeof bytes));
    assert(wristflow_settings_equal(&prefs,&restored));
    wristflow_ui_shell_destroy(shell);shell=NULL;
    lv_obj_t *root=screen_aod_create();lv_screen_load(root);
    lv_obj_t *content=named(root,"aod_display_content");
    clock.battery_unavailable=false;clock.battery_percent=83;clock.power.estimate_valid=true;
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_CENTER,0);advance(32);snapshot("resident_center");
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_CORNER,1);advance(32);snapshot("resident_corner");
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_LARGE,0);advance(32);snapshot("resident_large");
    assert(lv_obj_has_flag(named(content,"aod_center"),LV_OBJ_FLAG_HIDDEN) && lv_obj_has_flag(named(content,"aod_corner"),LV_OBJ_FLAG_HIDDEN));
    char expected[16];snprintf(expected,sizeof expected,"%02u",clock.hour_24);
    assert(!strcmp(lv_label_get_text(named(content,"aod_large_hour")),expected));
    snprintf(expected,sizeof expected,"%02u",clock.minute);
    assert(!strcmp(lv_label_get_text(named(content,"aod_large_minute")),expected));
    assert(!lv_obj_has_flag(named(content,"aod_large_date"),LV_OBJ_FLAG_HIDDEN));
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_STACK,0);advance(32);snapshot("resident_stack");
    assert(lv_obj_has_flag(named(content,"aod_large"),LV_OBJ_FLAG_HIDDEN) && !lv_obj_has_flag(named(content,"aod_stack"),LV_OBJ_FLAG_HIDDEN));
    snprintf(expected,sizeof expected,"%02u:%02u",clock.hour_24,clock.minute);
    assert(!strcmp(lv_label_get_text(named(content,"aod_stack_time")),expected));
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_MARK,0);advance(32);snapshot("resident_mark");
    assert(lv_obj_has_flag(named(content,"aod_stack"),LV_OBJ_FLAG_HIDDEN) && !lv_obj_has_flag(named(content,"aod_mark"),LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_user_data(named(content,"aod_mark_dial"))==(void *)(uintptr_t)(clock.hour_24*60U+clock.minute+1U));
    clock=wristflow_product_snapshot(true,WRISTFLOW_TIME_MAX);
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_CORNER,2);advance(32);snapshot("resident_2099");
    assert(!strcmp(lv_label_get_text(named(content,"aod_corner_date")),"1/1"));
    clock.time_unavailable=true;clock.battery_unavailable=true;
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_CENTER,3);advance(32);snapshot("resident_unknown");
    assert(!strcmp(lv_label_get_text(named(content,"aod_center_time")),"--:--"));
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_CORNER,0);advance(32);snapshot("corner_unknown");
    assert(!strcmp(lv_label_get_text(named(content,"aod_corner_battery")),"--%"));
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_LARGE,1);advance(32);snapshot("large_unknown");
    assert(!strcmp(lv_label_get_text(named(content,"aod_large_hour")),"--") &&
        !strcmp(lv_label_get_text(named(content,"aod_large_minute")),"--") &&
        lv_obj_has_flag(named(content,"aod_large_date"),LV_OBJ_FLAG_HIDDEN));
    wristflow_aod_render(content,&clock,WRISTFLOW_AOD_LAYOUT_MARK,2);advance(32);snapshot("mark_unknown");
    assert(lv_obj_get_user_data(named(content,"aod_mark_dial"))==NULL);
    /* 12/10 UI-8c: a fully populated 「栈」 face for appearance review. */
    lv_obj_t *face_screen=lv_obj_create(NULL);lv_screen_load(face_screen);
    lv_obj_t *face=wristflow_stack_watchface.create(face_screen);assert(face);
    wristflow_phone_weather_t weather={.temp=12,.code=803};strcpy(weather.condition,"多云");
    wristflow_weather_update(&weather,0);
    clock=wristflow_product_snapshot(true,1796263680U); /* 2026-12-03 10:08 +08:00 */
    clock.battery_unavailable=false;clock.battery_percent=76;clock.power.estimate_valid=true;
    wristflow_activity_metric_t *steps=&clock.activity.metrics[WRISTFLOW_ACTIVITY_STEPS];
    static const uint32_t hourly[24]={0,0,0,0,0,0,40,210,380,520,880,1240,960,640,420,180};
    memcpy(steps->hourly,hourly,sizeof hourly);steps->hours_valid=0xffffU;steps->total=6248;steps->total_valid=true;
    wristflow_stack_watchface.update(face,&clock);
    wristflow_face_status_t face_state={.phone_connected=true,.notifications=3,.alarm_valid=true,.alarm_hour=7,.alarm_minute=0};
    wristflow_stack_watchface.status(face,&face_state);advance(32);snapshot("stack_full");
    assert(!strcmp(lv_label_get_text(named(face,"stack_time")),"10:08"));
    assert(!strcmp(lv_label_get_text(named(face,"stack_date")),"12月3日 周四"));
    assert(!strcmp(lv_label_get_text(named(face,"stack_steps")),"6,248"));
    assert(!strcmp(lv_label_get_text(named(face,"stack_temp")),"12°"));
    assert(!strcmp(lv_label_get_text(named(face,"stack_alarm_time")),"07:00"));
    assert(!lv_obj_has_flag(named(face,"stack_notice_dot"),LV_OBJ_FLAG_HIDDEN));
    assert(lv_obj_get_height(named(face,"stack_bar_11"))==36 && lv_obj_get_height(named(face,"stack_bar_20"))==2);
    face_state=(wristflow_face_status_t){0};wristflow_stack_watchface.status(face,&face_state);advance(32);
    assert(lv_obj_has_flag(named(face,"stack_bluetooth"),LV_OBJ_FLAG_HIDDEN) &&
        !strcmp(lv_label_get_text(named(face,"stack_alarm_time")),"--:--"));
    /* 12/10 UI-8d: the 「刻」 face with the same sample data. */
    lv_obj_t *mark_screen=lv_obj_create(NULL);lv_screen_load(mark_screen);
    lv_obj_t *mark=wristflow_mark_watchface.create(mark_screen);assert(mark);
    wristflow_mark_watchface.update(mark,&clock);advance(32);snapshot("mark_full");
    assert(!strcmp(lv_label_get_text(named(mark,"mark_date")),"3"));
    assert(!strcmp(lv_label_get_text(named(mark,"mark_steps")),"6248 步"));
    assert(lv_obj_get_user_data(named(mark,"mark_dial"))==(void *)(uintptr_t)(10U*60U+8U+1U));
    clock.time_unavailable=true;steps->total_valid=false;
    wristflow_mark_watchface.update(mark,&clock);advance(32);snapshot("mark_unknown_face");
    assert(lv_obj_has_flag(named(mark,"mark_date_box"),LV_OBJ_FLAG_HIDDEN) &&
        lv_obj_get_user_data(named(mark,"mark_dial"))==NULL &&
        !strcmp(lv_label_get_text(named(mark,"mark_steps")),"-- 步"));
    lv_deinit();return 0;
}
