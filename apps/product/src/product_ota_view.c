#ifdef WF_OTA_PRODUCT
#include "product_ota_view.h"
#include "wristflow_ui.h"

static lv_obj_t *notice_label(lv_obj_t *parent, int y, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_set_pos(label, 24, y);
    lv_obj_set_width(label, 342);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    return label;
}

static void dismiss(lv_event_t *event)
{
    lv_obj_delete_async(lv_event_get_current_target(event));
}

lv_obj_t *wf_product_ota_notice_create(lv_obj_t *parent, wf_ota_notice_t kind, uint32_t version)
{
    static const char *const titles[] = {
        [WF_OTA_NOTICE_PREPARING] = "正在准备更新",
        [WF_OTA_NOTICE_FINISHING] = "正在完成更新",
        [WF_OTA_NOTICE_SUCCESS] = "更新成功",
        [WF_OTA_NOTICE_ROLLBACK] = "已回退",
    };
    lv_obj_t *notice = lv_obj_create(parent);
    if (!notice) return NULL;
    lv_obj_remove_style_all(notice);
    /* The notice covers the face, so it takes taps and swipes instead of the hidden page. */
    lv_obj_add_flag(notice, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(notice, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_size(notice, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(notice, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(notice, LV_OPA_COVER, 0);

    if (kind == WF_OTA_NOTICE_SUCCESS) {
        lv_label_set_text_static(notice_label(notice, 146, icons_34, 0x22d3a6), LV_SYMBOL_OK);
    } else {
        lv_obj_t *accent = lv_obj_create(notice);
        lv_obj_remove_style_all(accent);
        lv_obj_remove_flag(accent, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(accent, 181, 161);
        lv_obj_set_size(accent, 28, 4);
        lv_obj_set_style_radius(accent, 2, 0);
        lv_obj_set_style_bg_color(accent, lv_color_hex(kind == WF_OTA_NOTICE_ROLLBACK ? 0xff9f1a : 0x008cff), 0);
        lv_obj_set_style_bg_opa(accent, LV_OPA_COVER, 0);
    }
    lv_label_set_text_static(notice_label(notice, 201, notification_22, 0xffffff), titles[kind]);
    if (kind == WF_OTA_NOTICE_SUCCESS || kind == WF_OTA_NOTICE_ROLLBACK) {
        lv_label_set_text_fmt(notice_label(notice, 245, notification_22, 0xa3a3a3), "版本 %u", (unsigned)version);
        lv_obj_add_event_cb(notice, dismiss, LV_EVENT_SHORT_CLICKED, NULL);
    }
    return notice;
}
#endif
