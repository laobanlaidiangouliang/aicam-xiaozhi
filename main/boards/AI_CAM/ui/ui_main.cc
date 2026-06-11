#include "ui_main.h"
#include "services/system_switch.h"
#include "esp_log.h"
#include <esp_lvgl_port.h>
#include <esp_camera.h>
#include "jpg/image_to_jpeg.h"
#include "../drivers/sdcard.h"
#include <cstdio>

static const char *TAG = "UI_MAIN";

// 全局UI对象

static lv_obj_t *g_main_scr = nullptr;
static lv_obj_t *g_native_scr = nullptr;  // 原生小智UI所在的屏幕
static AppUIMode g_curr_mode = UI_MODE_MAIN;
static bool g_ui_visible = true;
static bool g_ui_inited = false;

// 按钮回调：拍照
static void btn_photo_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "点击拍照按钮");
        ui_set_mode(UI_MODE_PHOTO);
        system_switch_set_mode(MODE_PHOTO);
        ui_photo_screen_show();
    }
}

// 按钮回调：音乐播放
static void btn_music_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        ESP_LOGI(TAG, "点击音乐按钮");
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
        ESP_LOGI(TAG, "进入小智模式");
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
        ESP_LOGI(TAG, "返回主菜单");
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
    lv_label_set_text(label_photo, "photo");
    lv_obj_center(label_photo);

    // 2. 音乐按钮
    lv_obj_t *btn_music = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_music, 120, 60);
    lv_obj_align(btn_music, LV_ALIGN_TOP_RIGHT, -20, 30);
    lv_obj_add_event_cb(btn_music, btn_music_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_music = lv_label_create(btn_music);
    lv_label_set_text(label_music, "music");
    lv_obj_center(label_music);

    // 3. 小智语音按钮
    lv_obj_t *btn_xiaozhi = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_xiaozhi, 120, 60);
    lv_obj_align(btn_xiaozhi, LV_ALIGN_BOTTOM_LEFT, 20, -30);
    lv_obj_add_event_cb(btn_xiaozhi, btn_xiaozhi_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_xiaozhi = lv_label_create(btn_xiaozhi);
    lv_label_set_text(label_xiaozhi, "xiaozhi");
    lv_obj_center(label_xiaozhi);

    // 4. 返回按钮
    lv_obj_t *btn_back = lv_btn_create(g_main_scr);
    lv_obj_set_size(btn_back, 120, 60);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_RIGHT, -20, -30);
    lv_obj_add_event_cb(btn_back, btn_back_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back, "back");
    lv_obj_center(label_back);

    g_main_scr = lv_scr_act(); // 基于当前屏幕创建

}

// 对外：UI初始化入口
void ui_main_init(void)
{
    system_switch_init(); // 初始化模式切换服务
    
    lvgl_port_lock(0);   // 加锁，防止多线程冲突

    if(g_ui_inited) {    // 防重复初始化（你之前加的单例标记）
        lvgl_port_unlock();
        return;
    }
    g_ui_inited = true;

    g_curr_mode = UI_MODE_MAIN;
    g_ui_visible = true;

    create_main_screen();
    // lv_scr_load(g_main_scr);

    ESP_LOGI(TAG, "Main UI init ok, loaded as default screen");

    lvgl_port_unlock();  // 解锁
}

void enter_ui_main(void)
{
    lvgl_port_lock(0);
    // 动画切换到自定义主屏（和作者 fade 动画一致）
    lv_scr_load_anim(g_main_scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
    lvgl_port_unlock();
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

// 显示/隐藏自定义UI（通过切换LVGL屏幕实现）
void ui_set_visible(bool en)
{
    g_ui_visible = en;
    if (en) {
        // 切换到自定义主菜单（带动画）
        if (g_main_scr) {
            lv_scr_load_anim(g_main_scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
        }
    } else {
        // 切换到原生小智UI屏幕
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
    if(g_main_scr != nullptr)
    {
        lv_scr_load(g_main_scr);
    }
}

// 保存原生小智UI屏幕引用（由ai_cam_board在SetupUI中调用）
void ui_set_native_screen(lv_obj_t *scr)
{
    g_native_scr = scr;
}

// ==================== 拍照预览界面 ====================

#define PHOTO_WIDTH  320
#define PHOTO_HEIGHT 240

static lv_obj_t *g_photo_scr = nullptr;
static lv_obj_t *g_photo_img = nullptr;
static lv_timer_t *g_photo_timer = nullptr;
static uint8_t *g_preview_buf = nullptr;
static lv_image_dsc_t g_preview_dsc;

// 拍照预览定时器：周期性抓取摄像头帧并刷新屏幕
static void photo_timer_cb(lv_timer_t *timer)
{
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return;

    if (g_preview_buf && g_photo_img) {
        // 字节交换 RGB565（匹配 Esp32Camera 默认 swap_bytes 行为）
        size_t pixel_count = fb->width * fb->height;
        uint16_t *src = (uint16_t*)fb->buf;
        uint16_t *dst = (uint16_t*)g_preview_buf;
        for (size_t i = 0; i < pixel_count; i++) {
            dst[i] = __builtin_bswap16(src[i]);
        }
        // 刷新 LVGL 图像控件
        lv_obj_invalidate(g_photo_img);
    }

    esp_camera_fb_return(fb);
}

// 拍照按钮回调：保存当前帧为 JPEG 到 SD 卡
static void photo_capture_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "拍照失败：未获取到摄像头帧");
        return;
    }

    // 字节交换（与预览一致）
    size_t pixel_count = fb->width * fb->height;
    size_t data_size = pixel_count * 2;
    uint8_t *swapped = (uint8_t*)heap_caps_malloc(data_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!swapped) {
        esp_camera_fb_return(fb);
        ESP_LOGE(TAG, "拍照失败：内存不足");
        return;
    }

    uint16_t *src = (uint16_t*)fb->buf;
    uint16_t *dst_swapped = (uint16_t*)swapped;
    for (size_t i = 0; i < pixel_count; i++) {
        dst_swapped[i] = __builtin_bswap16(src[i]);
    }
    esp_camera_fb_return(fb);

    // RGB565 → JPEG 编码
    uint8_t *jpeg_out = nullptr;
    size_t jpeg_len = 0;
    bool ok = image_to_jpeg(swapped, data_size, PHOTO_WIDTH, PHOTO_HEIGHT,
                            V4L2_PIX_FMT_RGB565, 80, &jpeg_out, &jpeg_len);
    heap_caps_free(swapped);

    if (!ok || !jpeg_out) {
        ESP_LOGE(TAG, "JPEG 编码失败");
        return;
    }

    ESP_LOGI(TAG, "JPEG编码成功: ptr=%p len=%zu", jpeg_out, jpeg_len);


    // 生成文件名：/sdcard/photo_序号.jpg
    static int photo_idx = 0;
    photo_idx++;
    char filepath[64];
    snprintf(filepath, sizeof(filepath), "/sdcard/photo_%04d.jpg", photo_idx);

    ESP_LOGI(TAG, "保存路径: [%s] 长度=%d", filepath, (int)strlen(filepath));

    ESP_LOGI(TAG, "调用前验证: jpeg_out=%p jpeg_len=%zu", jpeg_out, jpeg_len);
    if (jpeg_len == 0) {
        ESP_LOGE(TAG, "jpeg_len为0！image_to_jpeg返回了空数据");
        heap_caps_free(jpeg_out);
        return;
}


    // 写入 SD 卡
    esp_err_t ret = sdcard_save_file(filepath, jpeg_out, jpeg_len);
    if (ret != ESP_OK) {
        // 保存失败，尝试重新初始化SD卡后再次保存
        ESP_LOGW(TAG, "首次保存失败,尝试重新初始化SD卡...");
        sdcard_init();
        ret = sdcard_save_file(filepath, jpeg_out, jpeg_len);
    }
    heap_caps_free(jpeg_out);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "照片已保存: %s (%zu bytes)", filepath, jpeg_len);
    } else {
        ESP_LOGE(TAG, "保存失败: %s (err=%d)", filepath, ret);
    }
}

// 拍照界面返回按钮回调
static void photo_back_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    ui_set_mode(UI_MODE_MAIN);
    system_switch_set_mode(MODE_UI_MAIN);
    ui_photo_screen_hide();
    ui_set_visible(true);
}

// 创建拍照预览界面
static void create_photo_screen(void)
{
    g_photo_scr = lv_obj_create(NULL);

    // 黑色背景
    lv_obj_set_style_bg_color(g_photo_scr, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(g_photo_scr, LV_OPA_COVER, LV_PART_MAIN);

    // 全屏预览图像
    g_photo_img = lv_image_create(g_photo_scr);
    lv_obj_set_size(g_photo_img, PHOTO_WIDTH, PHOTO_HEIGHT);
    lv_obj_align(g_photo_img, LV_ALIGN_CENTER, 0, 0);

    // 分配预览缓冲区（SPIRAM）
    g_preview_buf = (uint8_t*)heap_caps_malloc(PHOTO_WIDTH * PHOTO_HEIGHT * 2,
                                                MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    assert(g_preview_buf);

    // 初始化图像描述符（LVGL v9 格式）
    memset(&g_preview_dsc, 0, sizeof(g_preview_dsc));
    g_preview_dsc.header.w = PHOTO_WIDTH;
    g_preview_dsc.header.h = PHOTO_HEIGHT;
    g_preview_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    g_preview_dsc.header.stride = PHOTO_WIDTH * 2;
    g_preview_dsc.data = g_preview_buf;
    g_preview_dsc.data_size = PHOTO_WIDTH * PHOTO_HEIGHT * 2;
    lv_image_set_src(g_photo_img, &g_preview_dsc);

    // 拍照按钮（底部居中，圆形白色边框）
    lv_obj_t *btn_capture = lv_btn_create(g_photo_scr);
    lv_obj_set_size(btn_capture, 64, 64);
    lv_obj_align(btn_capture, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_radius(btn_capture, 32, 0);
    lv_obj_set_style_bg_color(btn_capture, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(btn_capture, LV_OPA_70, 0);
    lv_obj_set_style_border_width(btn_capture, 4, 0);
    lv_obj_set_style_border_color(btn_capture, lv_color_hex(0xAAAAAA), 0);
    lv_obj_add_event_cb(btn_capture, photo_capture_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_cap = lv_label_create(btn_capture);
    // lv_label_set_text(label_cap, "");
    lv_obj_center(label_cap);
    lv_obj_set_style_text_color(label_cap, lv_color_hex(0x333333), 0);

    // 返回按钮（左上角，半透明，加大尺寸便于点击）
    lv_obj_t *btn_back = lv_btn_create(g_photo_scr);
    lv_obj_set_size(btn_back, 64, 40);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 8, 8);
    lv_obj_set_style_radius(btn_back, 6, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x333333), 0);
    lv_obj_set_style_bg_opa(btn_back, LV_OPA_70, 0);
    lv_obj_add_event_cb(btn_back, photo_back_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back, "<");
    lv_obj_center(label_back);
    lv_obj_set_style_text_color(label_back, lv_color_white(), 0);
}

void ui_photo_screen_show(void)
{
    lvgl_port_lock(0);

    if (!g_photo_scr) {
        create_photo_screen();
    }

    // 加载拍照预览屏幕
    lv_scr_load(g_photo_scr);

    // 启动预览定时器（~15fps = 66ms）
    if (!g_photo_timer) {
        g_photo_timer = lv_timer_create(photo_timer_cb, 66, NULL);
    } else {
        lv_timer_resume(g_photo_timer);
    }

    lvgl_port_unlock();
}

void ui_photo_screen_hide(void)
{
    lvgl_port_lock(0);

    // 暂停预览定时器
    if (g_photo_timer) {
        lv_timer_pause(g_photo_timer);
    }

    lvgl_port_unlock();
}
