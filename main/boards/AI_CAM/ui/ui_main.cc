#include "ui_main.h"
#include "ui_photo.h"
#include "ui_gallery.h"
#include "ui_sensors.h"
#include "services/system_switch.h"
#include "esp_log.h"
#include <esp_lvgl_port.h>

static const char *TAG = "UI_MAIN";

// 全局UI对象
static lv_obj_t *g_main_scr = nullptr;
static lv_obj_t *g_native_scr = nullptr;  // 原生小智UI所在的屏幕
static AppUIMode g_curr_mode = UI_MODE_MAIN;
static bool g_ui_visible = true;
static bool g_ui_inited = false;

// ==================== 按钮回调 ====================

static void btn_photo_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "点击拍照按钮");
        ui_set_mode(UI_MODE_PHOTO);
        system_switch_set_mode(MODE_PHOTO);
        ui_photo_screen_show();
    }
}

static void btn_gallery_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "点击相册按钮");
        ui_set_mode(UI_MODE_GALLERY);
        system_switch_set_mode(MODE_GALLERY);
        ui_gallery_screen_show();
    }
}

static void btn_xiaozhi_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "进入小智模式");
        ui_set_mode(UI_MODE_XIAOZHI);
        system_switch_set_mode(MODE_XIAOZHI);
        ui_set_visible(false);
    }
}

static void btn_sensors_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "进入传感器界面");
        ui_set_mode(UI_MODE_SENSORS);
        system_switch_set_mode(MODE_SENSORS);
        ui_sensors_screen_show();
    }
}

// ==================== 创建主菜单界面 ====================

static void create_main_screen(void)
{
    g_main_scr = lv_obj_create(NULL);
    lv_scr_load(g_main_scr);

    lv_obj_set_style_bg_color(g_main_scr, lv_color_hex(0x102030), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_main_scr, LV_OPA_COVER, LV_PART_MAIN);

    // 1. 拍照按钮
    lv_obj_t *btn_photo = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_photo, 120, 60);
    lv_obj_align(btn_photo, LV_ALIGN_TOP_LEFT, 20, 30);
    lv_obj_add_event_cb(btn_photo, btn_photo_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_photo = lv_label_create(btn_photo);
    lv_label_set_text(label_photo, "camera");
    lv_obj_center(label_photo);

    // 2. 相册按钮
    lv_obj_t *btn_gallery = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_gallery, 120, 60);
    lv_obj_align(btn_gallery, LV_ALIGN_TOP_RIGHT, -20, 30);
    lv_obj_add_event_cb(btn_gallery, btn_gallery_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_gallery = lv_label_create(btn_gallery);
    lv_label_set_text(label_gallery, "photos");
    lv_obj_center(label_gallery);

    // 3. 小智语音按钮
    lv_obj_t *btn_xiaozhi = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_xiaozhi, 120, 60);
    lv_obj_align(btn_xiaozhi, LV_ALIGN_BOTTOM_LEFT, 20, -30);
    lv_obj_add_event_cb(btn_xiaozhi, btn_xiaozhi_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_xiaozhi = lv_label_create(btn_xiaozhi);
    lv_label_set_text(label_xiaozhi, "xiaozhi");
    lv_obj_center(label_xiaozhi);

    // 4. 传感器入口按钮
    lv_obj_t *btn_sensors = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_sensors, 120, 60);
    lv_obj_align(btn_sensors, LV_ALIGN_BOTTOM_RIGHT, -20, -30);
    lv_obj_add_event_cb(btn_sensors, btn_sensors_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_sensors = lv_label_create(btn_sensors);
    lv_label_set_text(label_sensors, "sensors");
    lv_obj_center(label_sensors);

    g_main_scr = lv_scr_act();
}

// ==================== 对外 API ====================

void ui_main_init(void)
{
    system_switch_init();

    lvgl_port_lock(0);

    if (g_ui_inited) {
        lvgl_port_unlock();
        return;
    }
    g_ui_inited = true;

    g_curr_mode = UI_MODE_MAIN;
    g_ui_visible = true;

    create_main_screen();

    ESP_LOGI(TAG, "Main UI init ok, loaded as default screen");

    lvgl_port_unlock();
}

void enter_ui_main(void)
{
    lvgl_port_lock(0);
    lv_scr_load_anim(g_main_scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
    lvgl_port_unlock();
}

void ui_main_loop(void)
{
    if (!g_ui_visible) return;
    lv_timer_handler();
}

void ui_set_mode(AppUIMode mode)
{
    g_curr_mode = mode;
}

AppUIMode ui_get_mode(void)
{
    return g_curr_mode;
}

void ui_set_visible(bool en)
{
    g_ui_visible = en;
    if (en) {
        if (g_main_scr) {
            lv_scr_load_anim(g_main_scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
        }
    } else {
        if (g_native_scr) {
            lv_scr_load(g_native_scr);
        }
    }
}

bool ui_is_visible(void)
{
    return g_ui_visible;
}

void ui_load_main_screen(void)
{
    if (g_main_scr != nullptr) {
        lv_scr_load(g_main_scr);
    }
}

void ui_set_native_screen(lv_obj_t *scr)
{
    g_native_scr = scr;
}
