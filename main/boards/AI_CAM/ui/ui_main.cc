#include "ui_main.h"
#include "ui_photo.h"
#include "ui_gallery.h"
#include "ui_sensors.h"
#include "services/system_switch.h"
#include "esp_log.h"
#include <esp_lvgl_port.h>

static const char *TAG = "UI_MAIN";

static lv_obj_t *g_main_scr   = nullptr;
static lv_obj_t *g_native_scr = nullptr;
static AppUIMode  g_curr_mode  = UI_MODE_MAIN;
static bool       g_ui_visible = true;
static bool       g_ui_inited  = false;

// ==================== 图标样式 ====================

static lv_style_t g_icon_style;
static lv_style_t g_icon_pressed_style;

static void icon_style_init(void)
{
    // 默认状态
    lv_style_init(&g_icon_style);
    lv_style_set_radius(&g_icon_style, 20);
    lv_style_set_bg_opa(&g_icon_style, LV_OPA_COVER);
    lv_style_set_border_width(&g_icon_style, 0);
    lv_style_set_pad_all(&g_icon_style, 0);
    lv_style_set_shadow_width(&g_icon_style, 12);
    lv_style_set_shadow_opa(&g_icon_style, LV_OPA_30);
    lv_style_set_shadow_color(&g_icon_style, lv_color_hex(0x000000));
    lv_style_set_shadow_ofs_y(&g_icon_style, 4);

    // 按下状态：略微缩小+加深阴影
    lv_style_init(&g_icon_pressed_style);
    lv_style_set_transform_zoom(&g_icon_pressed_style, 240); // 240/256 ≈ 94%
    lv_style_set_shadow_opa(&g_icon_pressed_style, LV_OPA_60);
}

/*
 * 创建一个图标：
 *   parent     — 父对象
 *   bg_color   — 图标背景色
 *   symbol     — LV_SYMBOL_* 字符串
 *   label_text — 图标下方说明文字
 *   cx, cy     — 图标按钮中心点坐标（相对 parent）
 *   cb         — 点击回调
 */
static void create_icon(lv_obj_t   *parent,
                         uint32_t    bg_color,
                         const char *symbol,
                         const char *label_text,
                         lv_coord_t  cx,
                         lv_coord_t  cy,
                         lv_event_cb_t cb)
{
    // 图标按钮  100×100
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_add_style(btn, &g_icon_style, LV_STATE_DEFAULT);
    lv_obj_add_style(btn, &g_icon_pressed_style, LV_STATE_PRESSED);
    lv_obj_set_size(btn, 80, 80);
    // 以中心点定位
    lv_obj_set_pos(btn, cx - 40, cy - 40);
    lv_obj_set_style_bg_color(btn, lv_color_hex(bg_color), LV_STATE_DEFAULT);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    // 符号（montserrat_28 让图标更大气）
    lv_obj_t *sym = lv_label_create(btn);
    lv_label_set_text(sym, symbol);
    lv_obj_set_style_text_font(sym, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(sym, lv_color_hex(0xffffff), 0);
    lv_obj_center(sym);

    // 文字标签：紧贴按钮下方 8px，独立挂在 parent 上，不受按钮裁剪影响
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, label_text);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xd0e4ff), 0);
    // 水平居中对齐到按钮，垂直在按钮底边下方 8px
    lv_obj_set_pos(lbl, cx - 50, cy + 40 + 3);
    lv_obj_set_width(lbl, 100);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
}

// ==================== 按钮回调 ====================

static void btn_photo_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Camera");
        ui_set_mode(UI_MODE_PHOTO);
        system_switch_set_mode(MODE_PHOTO);
        ui_photo_screen_show();
    }
}

static void btn_gallery_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Gallery");
        ui_set_mode(UI_MODE_GALLERY);
        system_switch_set_mode(MODE_GALLERY);
        ui_gallery_screen_show();
    }
}

static void btn_xiaozhi_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Xiaozhi");
        ui_set_mode(UI_MODE_XIAOZHI);
        system_switch_set_mode(MODE_XIAOZHI);
        ui_set_visible(false);
    }
}

static void btn_sensors_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Sensors");
        ui_set_mode(UI_MODE_SENSORS);
        system_switch_set_mode(MODE_SENSORS);
        ui_sensors_screen_show();
    }
}

// ==================== 创建主菜单界面 ====================
/*
 * 320×240 布局草图（单位 px）
 *
 *  ┌──────────────────────────────────┐  y=0
 *  │  ●  Main Menu        ⌘  ❯        │  顶栏 h=32
 *  ├──────────────────────────────────┤  y=32
 *  │                                  │
 *  │   [Camera]        [Photos]       │  图标中心 y=105
 *  │   camera          photos         │
 *  │                                  │
 *  │   [Xiaozhi]       [Sensors]      │  图标中心 y=210  ← 注意230-100/2=180?
 *  │   xiaozhi         sensors        │     实际底边: 210+50=260 > 240 → 调到195
 *  └──────────────────────────────────┘  y=240
 *
 *  两列中心 x:  左列=80, 右列=240
 *  两行中心 y:  上行=105, 下行=193
 *  图标 100×100, 标签 ~16px, 总高= 50+8+16=74, 底边=193+74=267>240
 *  → 压缩: 上行=98, 下行=182; 底边=182+50+8+16=256 仍超
 *  → 图标改 90×90: 上行=95, 下行=178; 底边=178+45+8+14=245 ≈ ok
 *    最终: 图标90×90, 上行cy=95, 下行cy=178
 */

static void create_main_screen(void)
{
    icon_style_init();

    g_main_scr = lv_obj_create(NULL);
    lv_scr_load(g_main_scr);
    lv_obj_clear_flag(g_main_scr, LV_OBJ_FLAG_SCROLLABLE);

    // 背景：深蓝→深灰 科技感渐变
    lv_obj_set_style_bg_color(g_main_scr, lv_color_hex(0x0d1b2a), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(g_main_scr, lv_color_hex(0x1c2e40), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(g_main_scr, LV_GRAD_DIR_VER, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_main_scr, LV_OPA_COVER, LV_PART_MAIN);

    // ---------- 顶部状态栏（h=32）----------
    lv_obj_t *bar = lv_obj_create(g_main_scr);
    lv_obj_set_size(bar, 320, 32);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x0a1520), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    // 顶栏左侧：标题
    lv_obj_t *title = lv_label_create(bar);
    lv_label_set_text(title, "AI CAM   XIAO");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x7eb8e8), 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 10, 0);

    // 顶栏右侧：状态图标
    lv_obj_t *icons = lv_label_create(bar);
    lv_label_set_text(icons, LV_SYMBOL_WIFI "  " LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_font(icons, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(icons, lv_color_hex(0x7eb8e8), 0);
    lv_obj_align(icons, LV_ALIGN_RIGHT_MID, -10, 0);

    // 顶栏底部分隔线
    lv_obj_t *sep = lv_obj_create(g_main_scr);
    lv_obj_set_size(sep, 320, 1);
    lv_obj_set_pos(sep, 0, 32);
    lv_obj_set_style_bg_color(sep, lv_color_hex(0x2a4a6a), 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sep, 0, 0);
    lv_obj_set_style_radius(sep, 0, 0);
    lv_obj_set_style_pad_all(sep, 0, 0);

    // ---------- 2×2 图标网格 ----------
    // 图标 90×90, 两列中心 x=80/240, 两行中心 y=95/178
    // 标签在图标底边下方 8px，高约 16px → 最低点 178+45+8+16=247 px, 恰好贴底

    // [0,0] Camera — 蓝色
    create_icon(g_main_scr, 0x1565c0,
                LV_SYMBOL_IMAGE, "Camera",
                80, 80, btn_photo_cb);

    // [0,1] Photos — 青色
    create_icon(g_main_scr, 0x00838f,
                LV_SYMBOL_DIRECTORY, "Photos",
                240, 80, btn_gallery_cb);

    // [1,0] Xiaozhi — 紫色
    create_icon(g_main_scr, 0x6a1b9a,
                LV_SYMBOL_AUDIO, "Xiaozhi",
                80, 178, btn_xiaozhi_cb);

    // [1,1] Sensors — 绿色
    create_icon(g_main_scr, 0x2e7d32,
                LV_SYMBOL_LIST, "Sensors",
                240, 178, btn_sensors_cb);

    g_main_scr = lv_scr_act();
}

// ==================== 对外 API ====================

void ui_main_init(void)
{
    system_switch_init();
    lvgl_port_lock(0);
    if (g_ui_inited) { lvgl_port_unlock(); return; }
    g_ui_inited  = true;
    g_curr_mode  = UI_MODE_MAIN;
    g_ui_visible = true;
    create_main_screen();
    ESP_LOGI(TAG, "Main UI init ok");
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

void ui_set_mode(AppUIMode mode) { g_curr_mode = mode; }
AppUIMode ui_get_mode(void)      { return g_curr_mode; }

void ui_set_visible(bool en)
{
    g_ui_visible = en;
    if (en) {
        if (g_main_scr)   lv_scr_load_anim(g_main_scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
    } else {
        if (g_native_scr) lv_scr_load(g_native_scr);
    }
}

bool ui_is_visible(void) { return g_ui_visible; }

void ui_load_main_screen(void)
{
    if (g_main_scr != nullptr) lv_scr_load(g_main_scr);
}

void ui_set_native_screen(lv_obj_t *scr) { g_native_scr = scr; }

