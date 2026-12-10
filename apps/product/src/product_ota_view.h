#ifndef WF_PRODUCT_OTA_VIEW_H
#define WF_PRODUCT_OTA_VIEW_H

#include "lvgl.h"

typedef enum {
    WF_OTA_NOTICE_PREPARING,
    WF_OTA_NOTICE_FINISHING,
    WF_OTA_NOTICE_SUCCESS,
    WF_OTA_NOTICE_ROLLBACK,
} wf_ota_notice_t;

lv_obj_t *wf_product_ota_notice_create(lv_obj_t *parent, wf_ota_notice_t kind, uint32_t version);

#endif
