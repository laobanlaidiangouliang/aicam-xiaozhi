#pragma once
#include <lvgl.h>
#include "display/lcd_display.h"

// 功能模式枚举（和业务层统一）
typedef enum
{
    UI_MODE_MAIN,       // 主菜单
    UI_MODE_PHOTO,      // 拍照界面
    UI_MODE_MUSIC,      // 音乐播放
    UI_MODE_XIAOZHI,    // 进入小智语音
} AppUIMode;

// 初始化主界面
void ui_main_init(LcdDisplay *disp);

// UI 循环（放在板级 Run() 里轮询）
void ui_main_loop(void);

// 设置当前UI模式
void ui_set_mode(AppUIMode mode);

// 获取当前UI模式
AppUIMode ui_get_mode(void);

// 隐藏/显示整个自定义UI（切回小智时用）
void ui_set_visible(bool en);

bool ui_is_visible(void);
