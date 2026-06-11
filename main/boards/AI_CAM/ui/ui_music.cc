
#include "ui_music.h"
#include "ui_main.h"
#include "services/system_switch.h"
#include "esp_log.h"
#include <esp_lvgl_port.h>

static const char *TAG = "UI_MUSIC";

static lv_obj_t *g_music_scr = nullptr;
static lv_obj_t *g_music_list = nullptr;   // 音乐下拉列表
static lv_obj_t *g_label_title = nullptr;  // 当前歌曲名

// 播放/暂停状态
static bool g_is_playing = false;

// ==================== 按钮回调 ====================

static void music_back_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    ui_set_mode(UI_MODE_MAIN);
    system_switch_set_mode(MODE_UI_MAIN);
    ui_music_screen_hide();
    ui_set_visible(true);
}

static void music_play_pause_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    lv_obj_t *btn = (lv_obj_t *)lv_event_get_target(e);
    lv_obj_t *label = (lv_obj_t *)lv_obj_get_user_data(btn);

    g_is_playing = !g_is_playing;
    if (g_is_playing) {
        lv_label_set_text_static(label, LV_SYMBOL_PAUSE);
        ESP_LOGI(TAG, "▶ 播放");
    } else {
        lv_label_set_text_static(label, LV_SYMBOL_PLAY);
        ESP_LOGI(TAG, "⏸ 暂停");
    }
}

static void music_prev_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    ESP_LOGI(TAG, "⏮ 上一首");
    // TODO: 接入 file_iterator_prev() + play_index()
}

static void music_next_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    ESP_LOGI(TAG, "⏭ 下一首");
    // TODO: 接入 file_iterator_next() + play_index()
}

static void music_vol_slider_cb(lv_event_t *e)
{
    lv_obj_t *slider = (lv_obj_t *)lv_event_get_target(e);
    int volume = lv_slider_get_value(slider);
    ESP_LOGI(TAG, "音量: %d", volume);
    // TODO: 接入 bsp_codec_volume_set(volume, NULL)
}

static void music_list_cb(lv_event_t *e)
{
    if (!g_music_list || !g_label_title) return;

    uint16_t index = lv_dropdown_get_selected(g_music_list);
    ESP_LOGI(TAG, "切换到第 %d 首", index);
    // TODO: 接入 file_iterator_set_index() + play_index()
}

// ==================== 创建界面 ====================

static void create_music_screen(void)
{
    g_music_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_music_scr, lv_color_hex(0x1A1A2E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_music_scr, LV_OPA_COVER, LV_PART_MAIN);

    // ── 返回按钮 ──
    lv_obj_t *btn_back = lv_btn_create(g_music_scr);
    lv_obj_set_size(btn_back, 64, 40);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 8, 8);
    lv_obj_set_style_radius(btn_back, 6, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x333333), 0);
    lv_obj_set_style_bg_opa(btn_back, LV_OPA_70, 0);
    lv_obj_add_event_cb(btn_back, music_back_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text_static(label_back, LV_SYMBOL_LEFT);
    lv_obj_center(label_back);
    lv_obj_set_style_text_color(label_back, lv_color_white(), 0);

    // ── 歌曲标题（大字，顶部居中）──
    g_label_title = lv_label_create(g_music_scr);
    lv_label_set_text_static(g_label_title, "Scanning Files...");
    lv_obj_set_style_text_color(g_label_title, lv_color_white(), 0);
    lv_obj_set_style_text_font(g_label_title, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(g_label_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(g_label_title, lv_pct(80));
    lv_obj_align(g_label_title, LV_ALIGN_TOP_MID, 0, 20);

    // ── 音乐下拉列表（标题下方）──
    g_music_list = lv_dropdown_create(g_music_scr);
    lv_dropdown_clear_options(g_music_list);
    lv_dropdown_set_options_static(g_music_list, "Scanning...");
    lv_obj_set_style_text_font(g_music_list, &lv_font_montserrat_14, LV_STATE_ANY);
    lv_obj_set_style_text_color(g_music_list, lv_color_white(), LV_STATE_ANY);
    lv_obj_set_style_bg_color(g_music_list, lv_color_hex(0x2A2A3E), LV_STATE_ANY);
    lv_obj_set_style_border_color(g_music_list, lv_color_hex(0x555577), LV_STATE_ANY);
    lv_obj_set_width(g_music_list, 200);
    lv_obj_align_to(g_music_list, g_label_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_obj_set_user_data(g_music_list, (void *)g_label_title);
    lv_obj_add_event_cb(g_music_list, music_list_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ── 播放/暂停按钮（居中）──
    lv_obj_t *btn_play = lv_btn_create(g_music_scr);
    lv_obj_set_size(btn_play, 50, 50);
    lv_obj_align(btn_play, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_radius(btn_play, 25, 0);
    lv_obj_add_flag(btn_play, LV_OBJ_FLAG_CHECKABLE);

    lv_obj_t *label_play = lv_label_create(btn_play);
    lv_label_set_text_static(label_play, LV_SYMBOL_PLAY);
    lv_obj_center(label_play);
    lv_obj_set_user_data(btn_play, (void *)label_play);
    lv_obj_add_event_cb(btn_play, music_play_pause_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ── 上一首按钮 ──
    lv_obj_t *btn_prev = lv_btn_create(g_music_scr);
    lv_obj_set_size(btn_prev, 50, 50);
    lv_obj_set_style_radius(btn_prev, 25, 0);
    lv_obj_clear_flag(btn_prev, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_align_to(btn_prev, btn_play, LV_ALIGN_OUT_LEFT_MID, -40, 0);
    lv_obj_set_style_bg_color(btn_prev, lv_color_hex(0x333333), LV_STATE_DEFAULT);

    lv_obj_t *label_prev = lv_label_create(btn_prev);
    lv_label_set_text_static(label_prev, LV_SYMBOL_PREV);
    lv_obj_set_style_text_font(label_prev, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label_prev, lv_color_white(), 0);
    lv_obj_center(label_prev);
    lv_obj_add_event_cb(btn_prev, music_prev_cb, LV_EVENT_CLICKED, NULL);

    // ── 下一首按钮 ──
    lv_obj_t *btn_next = lv_btn_create(g_music_scr);
    lv_obj_set_size(btn_next, 50, 50);
    lv_obj_set_style_radius(btn_next, 25, 0);
    lv_obj_clear_flag(btn_next, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_align_to(btn_next, btn_play, LV_ALIGN_OUT_RIGHT_MID, 40, 0);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x333333), LV_STATE_DEFAULT);

    lv_obj_t *label_next = lv_label_create(btn_next);
    lv_label_set_text_static(label_next, LV_SYMBOL_NEXT);
    lv_obj_set_style_text_font(label_next, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label_next, lv_color_white(), 0);
    lv_obj_center(label_next);
    lv_obj_add_event_cb(btn_next, music_next_cb, LV_EVENT_CLICKED, NULL);

    // ── 音量滑动条（底部）──
    lv_obj_t *volume_slider = lv_slider_create(g_music_scr);
    lv_obj_set_size(volume_slider, 200, 10);
    lv_obj_set_ext_click_area(volume_slider, 15);
    lv_obj_align(volume_slider, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_slider_set_range(volume_slider, 0, 100);
    lv_slider_set_value(volume_slider, 70, LV_ANIM_ON);
    lv_obj_add_event_cb(volume_slider, music_vol_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // 音量图标：小
    lv_obj_t *lab_vol_min = lv_label_create(g_music_scr);
    lv_label_set_text_static(lab_vol_min, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(lab_vol_min, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lab_vol_min, lv_color_white(), 0);
    lv_obj_align_to(lab_vol_min, volume_slider, LV_ALIGN_OUT_LEFT_MID, -10, 0);

    // 音量图标：大
    lv_obj_t *lab_vol_max = lv_label_create(g_music_scr);
    lv_label_set_text_static(lab_vol_max, LV_SYMBOL_VOLUME_MAX);
    lv_obj_set_style_text_font(lab_vol_max, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lab_vol_max, lv_color_white(), 0);
    lv_obj_align_to(lab_vol_max, volume_slider, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
}

// ==================== 对外 API ====================

void ui_music_screen_show(void)
{
    lvgl_port_lock(0);

    if (!g_music_scr) {
        create_music_screen();
    }

    lv_scr_load(g_music_scr);

    lvgl_port_unlock();
}

void ui_music_screen_hide(void)
{
    // 状态保留，无需清理
}

