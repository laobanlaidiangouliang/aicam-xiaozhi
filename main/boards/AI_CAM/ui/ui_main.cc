#include "ui_main.h"
#include "services/system_switch.h"
#include "esp_log.h"

static const char *TAG = "UI_MAIN";

// 全局UI对象
static lv_obj_t *g_main_scr = nullptr;
static AppUIMode g_curr_mode = UI_MODE_MAIN;
static bool g_ui_visible = true;

// 按钮回调：拍照
static void btn_photo_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "Click Photo Button");
        ui_set_mode(UI_MODE_PHOTO);
        system_switch_set_mode(MODE_PHOTO);
    }
}

// 按钮回调：音乐播放
static void btn_music_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "Click Music Button");
        ui_set_mode(UI_MODE_MUSIC);
        system_switch_set_mode(MODE_MUSIC);
    }
}

// 按钮回调：进入小智模式
static void btn_xiaozhi_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "Enter XiaoZhi Mode");
        ui_set_mode(UI_MODE_XIAOZHI);
        system_switch_set_mode(MODE_XIAOZHI);
        ui_set_visible(false);  // 隐藏自定义UI，交还屏幕给原生小智
    }
}

// 按钮回调：返回主菜单
static void btn_back_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "Back to Main Menu");
        ui_set_mode(UI_MODE_MAIN);
        system_switch_set_mode(MODE_UI_MAIN);
        ui_set_visible(true);
    }
}

// 创建主菜单界面
static void create_main_screen(void)
{
    g_main_scr = lv_obj_create(NULL);
    lv_scr_load(g_main_scr);

    // 屏幕背景
    lv_obj_set_style_bg_color(g_main_scr, lv_color_hex(0x102030), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_main_scr, LV_OPA_COVER, LV_PART_MAIN);

    // ========== 四个功能按钮布局（适配 320*240 屏幕） ==========
    // 1. 拍照按钮
    lv_obj_t *btn_photo = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_photo, 120, 60);
    lv_obj_align(btn_photo, LV_ALIGN_TOP_LEFT, 20, 30);
    lv_obj_add_event_cb(btn_photo, btn_photo_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_photo = lv_label_create(btn_photo);
    lv_label_set_text(label_photo, "拍照");
    lv_obj_center(label_photo);

    // 2. 音乐按钮
    lv_obj_t *btn_music = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_music, 120, 60);
    lv_obj_align(btn_music, LV_ALIGN_TOP_RIGHT, -20, 30);
    lv_obj_add_event_cb(btn_music, btn_music_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_music = lv_label_create(btn_music);
    lv_label_set_text(label_music, "音乐播放");
    lv_obj_center(label_music);

    // 3. 小智语音按钮
    lv_obj_t *btn_xiaozhi = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_xiaozhi, 120, 60);
    lv_obj_align(btn_xiaozhi, LV_ALIGN_BOTTOM_LEFT, 20, -30);
    lv_obj_add_event_cb(btn_xiaozhi, btn_xiaozhi_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_xiaozhi = lv_label_create(btn_xiaozhi);
    lv_label_set_text(label_xiaozhi, "小智对话");
    lv_obj_center(label_xiaozhi);

    // 4. 返回按钮
    lv_obj_t *btn_back = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_back, 120, 60);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_RIGHT, -20, -30);
    lv_obj_add_event_cb(btn_back, btn_back_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back, "返回");
    lv_obj_center(label_back);
}

// 对外：UI初始化入口
void ui_main_init(LcdDisplay *disp)
{
    (void)disp;
    g_curr_mode = UI_MODE_MAIN;
    g_ui_visible = true;

    create_main_screen();
    // 强制设置你的界面为当前屏幕，覆盖原生界面
    lv_scr_load(g_main_scr);

    ESP_LOGI(TAG, "Main UI init ok, loaded as default screen");
}

// 对外：UI 轮询（必须周期性调用）
void ui_main_loop(void)
{
    if (!g_ui_visible) return;

    // LVGL 任务刷新（原生工程已有 lvgl_port 无需额外初始化）
    lv_timer_handler();
}

// 设置UI模式
void ui_set_mode(AppUIMode mode)
{
    g_curr_mode = mode;
}

// 获取当前UI模式
AppUIMode ui_get_mode(void)
{
    return g_curr_mode;
}

// 显示/隐藏自定义UI
void ui_set_visible(bool en)
{
    g_ui_visible = en;
    if (g_main_scr)
    {
        if(en) {
            lv_obj_clear_flag(g_main_scr, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(g_main_scr, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

bool ui_is_visible(void)
{
    return g_ui_visible;
}

