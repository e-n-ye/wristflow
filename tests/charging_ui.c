#include "product_ui.h"
#include "wristflow_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static wristflow_ui_shell_t *shell;
static wristflow_watch_snapshot_t state;
static uint32_t ticks;
static unsigned brightness;
static uint8_t draw[390*40*3], frame[390*450*3];
static lv_indev_data_t pointer;
static const char *renders;
static uint32_t tick(void) { return ticks; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p)
{
    unsigned width = a->x2-a->x1+1;
    for (int y=a->y1;y<=a->y2;++y) memcpy(frame+(y*390+a->x1)*3,p+(y-a->y1)*width*3,width*3);
    lv_display_flush_ready(d);
}
static void read_pointer(lv_indev_t *i, lv_indev_data_t *d)
{ (void)i; *d=pointer; if (!wristflow_ui_shell_filter_touch(shell,d->state==LV_INDEV_STATE_PRESSED)) d->state=LV_INDEV_STATE_RELEASED; }
static void set_brightness(uint8_t b, void *c) { (void)c; brightness=b; }
static void advance(unsigned ms)
{ for (unsigned i=0;i<ms;i+=16) { ticks+=16; lv_timer_handler(); } lv_obj_update_layout(lv_screen_active()); }
static void jump(unsigned ms) { ticks+=ms; lv_timer_handler(); lv_obj_update_layout(lv_screen_active()); }
static lv_obj_t *named(lv_obj_t *root, const char *name)
{ lv_obj_t *o=lv_obj_find_by_name(root,name); assert(o); return o; }
static bool visible(void)
{ lv_obj_t *o=lv_obj_find_by_name(lv_layer_top(),"charging_panel"); return o&&!lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN); }
static void sample(bool down)
{ pointer.point=(lv_point_t){195,360}; pointer.state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED; advance(32); }
static void tap(void) { sample(true); sample(false); advance(240); }
static bool sync(void)
{ bool opened=wristflow_ui_shell_charging_event(shell,&state); assert(wristflow_ui_shell_update(shell,&state)); advance(32); return opened; }
static void capture(const char *name)
{
    lv_obj_invalidate(lv_screen_active()); lv_obj_invalidate(lv_layer_top()); lv_refr_now(NULL);
    char path[1024]; snprintf(path,sizeof path,"%s/charging_%s.ppm",renders,name);
    FILE *f=fopen(path,"wb"); assert(f); fprintf(f,"P6\n390 450\n255\n");
    for (unsigned i=0;i<390*450;++i) { uint8_t rgb[]={frame[i*3+2],frame[i*3+1],frame[i*3]}; assert(fwrite(rgb,1,3,f)==3); }
    fclose(f);
}
static unsigned cyan_ring_pixels(void)
{
    unsigned count=0;
    for (unsigned y=20;y<430;++y) for (unsigned x=20;x<370;++x) {
        if (x>48&&x<342&&y>40&&y<405) continue; /* Bolt and text are not progress. */
        const uint8_t *p=frame+(y*390+x)*3;
        if (p[2]<60&&p[1]>180&&p[0]>140) ++count;
    }
    return count;
}
static unsigned lit_segments(void)
{
    unsigned lit=0;
    for (unsigned i=0;i<24;++i) {
        char name[20]; snprintf(name,sizeof name,"charging_seg_%u",i);
        lv_color_t c=lv_obj_get_style_bg_color(named(lv_layer_top(),name),0);
        if (lv_color_eq(c,lv_color_hex(0x22d3a6))) { assert(lit==i); ++lit; } /* Lit run starts at segment 0. */
        else assert(lv_color_eq(c,lv_color_hex(0x3f3f3f)));
    }
    return lit;
}
static void segment_at(unsigned index,int x,int y,int w,int h)
{
    char name[20]; snprintf(name,sizeof name,"charging_seg_%u",index);
    lv_area_t a; lv_obj_get_coords(named(lv_layer_top(),name),&a);
    assert(a.x1==x&&a.y1==y&&lv_area_get_width(&a)==w&&lv_area_get_height(&a)==h);
}
int main(int argc,char **argv)
{
    assert(argc==2); renders=argv[1]; lv_init(); lv_tick_set_cb(tick);
    lv_display_t *d=lv_display_create(390,450); lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB888);
    lv_display_set_buffers(d,draw,NULL,sizeof draw,LV_DISPLAY_RENDER_MODE_PARTIAL); lv_display_set_flush_cb(d,flush);
    lv_indev_t *input=lv_indev_create(); lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(input,d); lv_indev_set_read_cb(input,read_pointer); lv_timer_set_period(lv_indev_get_read_timer(input),16);
    wristflow_ui_init(""); wristflow_settings_t settings=wristflow_settings_default();
    settings.wrist_wake=true;
    state=wristflow_product_snapshot(false,0); state.time_unavailable=false; state.hour_24=21; state.minute=10;
    shell=wristflow_product_ui_create(&state,&settings,set_brightness,NULL);
    wristflow_ui_shell_enable_display_policy(shell); advance(240);
    assert(wristflow_ui_shell_key(shell)); advance(240);
    assert(wristflow_ui_shell_open(shell,WRISTFLOW_SURFACE_STOPWATCH)); advance(240);
    lv_obj_t *original=lv_screen_active();
    state.power.charge=WF_POWER_CHARGE_ACTIVE; state.power.charge_cycle=1;
    sample(true); /* Insertion while held cannot turn the eventual release into a click. */
    assert(sync()&&visible()); assert(lv_screen_active()==original);
    sample(false); assert(visible());
    /* R5 C: clockwise from the top-left, six segments per edge. */
    segment_at(0,52,31,38,5); segment_at(5,292,31,38,5); segment_at(6,348,69,5,41); segment_at(11,348,344,5,41);
    segment_at(12,292,411,38,5); segment_at(17,52,411,38,5); segment_at(18,37,344,5,41); segment_at(23,37,69,5,41);
    assert(lit_segments()==0);
    lv_obj_t *bolt=named(lv_layer_top(),"charging_bolt");
    assert(lv_image_get_src(bolt)==charging_bolt);
    assert(lv_obj_get_style_text_font(named(lv_layer_top(),"charging_percent"),0)==metric_56);
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_clock")),"21:10"));
    lv_font_glyph_dsc_t glyph;
    const uint32_t words[]={0x5145,0x7535,0x4e2d,0x5df2,0x6ee1,0x5f02,0x5e38,0x672a,0x77e5};
    for (unsigned i=0;i<sizeof words/sizeof *words;++i) assert(lv_font_get_glyph_dsc(notification_22,&glyph,words[i],0));
    capture("unknown_soc"); assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_percent")),"--%"));
    const unsigned percentages[]={0,1,25,50,59,99}, segments[]={0,1,6,12,14,24}; unsigned previous_pixels=0;
    state.power.charge=WF_POWER_CHARGE_IDLE;
    state.power.estimate_valid=true;
    for (unsigned i=0;i<sizeof percentages/sizeof *percentages;++i) {
        state.power.estimated_percent=(uint8_t)percentages[i]; assert(!sync());
        char expected[20]; snprintf(expected,sizeof expected,"~%u%%",percentages[i]);
        assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_percent")),expected));
        assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_hint")),"估算电量"));
        char name[24]; snprintf(name,sizeof name,"percent_%u",percentages[i]); capture(name);
        assert(lit_segments()==segments[i]);
        unsigned pixels=cyan_ring_pixels();
        assert(pixels>=previous_pixels);
        if (percentages[i]>=25) assert(pixels>previous_pixels);
        previous_pixels=pixels;
    }
    state.power.charge=WF_POWER_CHARGE_ACTIVE; state.power.estimated_percent=25;
    assert(!wristflow_ui_shell_charging_event(shell,&state)&&lit_segments()==0);
    lv_obj_t *lead=named(lv_layer_top(),"charging_seg_0");
    jump(20);
    lv_color_t first=lv_obj_get_style_bg_color(lead,0);
    assert(!lv_color_eq(first,CONTROL_OFF)&&!lv_color_eq(first,STATUS_SUCCESS));
    jump(20);
    assert(!lv_color_eq(first,lv_obj_get_style_bg_color(lead,0)));
    for (unsigned i=0;i<3;++i) jump(20);
    assert(lit_segments()==1);
    for (unsigned i=2;i<=6;++i) {
        for (unsigned frame=0;frame<5;++frame) jump(20);
        assert(lit_segments()==i);
    }
    jump(2900); assert(lit_segments()==6);
    jump(100); assert(lit_segments()==0);
    for (unsigned i=0;i<5;++i) jump(20);
    assert(lit_segments()==1);
    jump(11000);
    assert(brightness==0&&lit_segments()==6);
    jump(500); assert(lit_segments()==6);
    wristflow_ui_shell_display_retry(shell);
    assert(brightness==60&&lit_segments()==0);
    state.power.estimate_valid=false; state.power.estimated_percent=0; assert(!sync());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_percent")),"--%"));
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_hint")),"电量未知"));
    state.minute=11; assert(!sync());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_clock")),"21:11"));
    tap(); assert(!visible()&&!wristflow_ui_shell_charging_active(shell));
    assert(lv_screen_active()==original&&!strcmp(lv_label_get_text(named(original,"stopwatch_time")),"00:00"));
    assert(!sync()&&!visible()); /* No re-presentation after exit, even on wake. */
    jump(11000); assert(wristflow_ui_shell_display_phase(shell)==WRISTFLOW_DISPLAY_OFF);
    assert(wristflow_ui_shell_key(shell)); advance(32); assert(!sync()&&!visible());
    state.power.charge_cycle=2; assert(sync()&&visible());
    jump(6500); assert(wristflow_ui_shell_display_phase(shell)==WRISTFLOW_DISPLAY_DIM);
    assert(wristflow_ui_shell_wrist_wake(shell) && visible() && lv_screen_active()==original);
    jump(6500);
    tap(); assert(visible()&&brightness==60); /* First DIM touch only brightens. */
    tap(); assert(!visible()&&lv_screen_active()==original);
    state.power.charge_cycle=3; assert(sync()); jump(6500);
    assert(wristflow_ui_shell_key(shell)&&visible()&&brightness==60);
    assert(wristflow_ui_shell_key(shell)&&!visible()&&lv_screen_active()==original);
    state.power.charge_cycle=4; assert(sync());
    state.power.charge=WF_POWER_CHARGE_FULL; assert(!sync()&&visible());
    state.power.estimate_valid=true; state.power.estimated_percent=100; assert(!sync());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_percent")),"~100%"));
    assert(lit_segments()==24);
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_state")),"已充满")); capture("full");
    state.power.estimate_valid=false; state.power.estimated_percent=0; assert(!sync());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_percent")),"--%"));
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_state")),"已充满"));
    assert(lit_segments()==0);
    capture("full_expired"); assert(cyan_ring_pixels()==0);
    jump(11000); assert(wristflow_ui_shell_display_phase(shell)==WRISTFLOW_DISPLAY_OFF&&brightness==0);
    assert(!sync()&&brightness==0); /* FULL must not wake. */
    jump(125000); assert(wristflow_ui_shell_wrist_wake(shell)); assert(visible()&&lv_screen_active()==original);
    assert(wristflow_ui_shell_key(shell)&&!visible()&&lv_screen_active()==original);
    assert(!sync()&&!visible());
    state.power.charge_cycle=5; state.power.charge=WF_POWER_CHARGE_ACTIVE; assert(sync());
    state.power.estimate_valid=false; state.power.estimated_percent=0; assert(!sync());
    state.power.charge=WF_POWER_CHARGE_UNKNOWN; assert(!sync()&&visible());
    state.time_unavailable=true; assert(!sync());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(),"charging_clock")),"")); capture("unknown_time"); /* R5 C leaves it blank. */
    state.power.charge_cycle=0; state.power.charge=WF_POWER_CHARGE_STOPPED; assert(!sync()&&!visible());
    /* New charge cannot cover a reminder; latest authoritative cycle is retried. */
    lv_obj_t *reminder=lv_obj_create(lv_layer_top()); lv_obj_set_size(reminder,390,450);
    assert(wristflow_ui_shell_present_reminder(shell,reminder));
    state.power.charge_cycle=6; state.power.charge=WF_POWER_CHARGE_ACTIVE;
    assert(!sync()&&!visible()); wristflow_ui_shell_close_reminder(shell);
    assert(sync()&&visible()&&lv_screen_active()==original);
    assert(wristflow_ui_shell_present_reminder(shell,reminder)); assert(!visible());
    assert(wristflow_ui_shell_key(shell)&&wristflow_ui_shell_reminder_active(shell));
    wristflow_ui_shell_close_reminder(shell); assert(visible());
    state.power.charge=WF_POWER_CHARGE_FAULT; assert(!sync()&&visible()); capture("fault");
    assert(lv_image_get_src(bolt)==charging_bolt_fault && lit_segments()==0);
    assert(lv_color_eq(lv_obj_get_style_text_color(named(lv_layer_top(),"charging_state"),0),lv_color_hex(0xff4d4f)));
    assert(wristflow_ui_shell_key(shell)&&!visible());
    state.power.charge=WF_POWER_CHARGE_FULL; assert(!sync()&&!visible());
    /* A request withdrawn before consumption must never open an old cycle. */
    state.power.charge_cycle=0; assert(!sync());
    state.power.charge_cycle=7; state.power.charge=WF_POWER_CHARGE_ACTIVE; assert(sync());
    wristflow_notifications_snapshot_t phone={.connected=true,.subscribed=true,.count=1,
        .revision=1,.alert_sequence=1,.alert_id=1};
    phone.messages[0].id=1; strcpy(phone.messages[0].title,"消息"); strcpy(phone.messages[0].body,"充电期间");
    assert(!wristflow_ui_shell_notifications(shell,&phone)); advance(32);
    assert(!visible()&&wristflow_ui_shell_charging_active(shell));
    advance(3100); assert(visible()); /* Banner expiration restores charge, not a new cycle. */
    assert(wristflow_ui_shell_key(shell)&&!visible());
    assert(wristflow_ui_shell_home(shell)); advance(240);
    assert(wristflow_ui_shell_key(shell)); advance(240);
    assert(wristflow_ui_shell_open(shell,WRISTFLOW_SURFACE_BREATHING)); advance(240);
    lv_obj_t *breathing=lv_screen_active();
    lv_obj_send_event(named(breathing,"breathing_start"),LV_EVENT_SHORT_CLICKED,NULL); advance(1000);
    state.power.charge_cycle=8; assert(sync());
    lv_obj_t *breathing_ring=named(breathing,"breathing_training_ring");
    int size=lv_obj_get_width(breathing_ring); advance(2200);
    assert(lv_obj_get_width(breathing_ring)==size); /* Covered training is paused. */
    assert(wristflow_ui_shell_key(shell)&&!visible()&&lv_screen_active()==breathing);
    advance(1000); assert(lv_obj_get_width(breathing_ring)>140);
    assert(wristflow_ui_shell_key(shell)); /* Pending exit confirmation is part of the original session. */
    lv_obj_t *dialog=named(breathing,"breathing_exit_confirm");
    state.power.charge_cycle=9; assert(sync()&&lv_obj_has_flag(dialog,LV_OBJ_FLAG_HIDDEN));
    jump(125000); assert(wristflow_ui_shell_key(shell)&&visible());
    assert(wristflow_ui_shell_key(shell)&&!visible()&&lv_screen_active()==breathing);
    assert(!lv_obj_has_flag(dialog,LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(named(breathing,"confirm_cancel"),LV_EVENT_SHORT_CLICKED,NULL); advance(32);
    state.power.charge_cycle = WF_CHARGE_CYCLE_USB_WAKE;
    state.power.charge = WF_POWER_CHARGE_FULL;
    state.power.input_observation.valid = false;
    assert(!sync() && !visible());
    state.power.input_observation = (wristflow_input_observation_t){.valid = true, .good = true};
    assert(sync() && visible());
    assert(!strcmp(lv_label_get_text(named(lv_layer_top(), "charging_state")), "已充满"));
    assert(wristflow_ui_shell_key(shell) && !visible());
    assert(!sync() && !visible());
    wristflow_ui_shell_destroy(shell); lv_deinit();
    puts("charging presentation, pointer consumption, cycle, sleep and reminder checks passed");
    return 0;
}
