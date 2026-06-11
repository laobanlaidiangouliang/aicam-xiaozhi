#pragma once
#include <esp_err.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t sdcard_init(void);
esp_err_t sdcard_deinit(void);
esp_err_t sdcard_save_file(const char* path, const uint8_t* data, size_t len);
bool      sdcard_is_mounted(void);

// 启动SD卡写入任务（在sdcard_init成功后调用，避免跨任务FatFS冲突）
void sdcard_task_start(void);

// 异步保存JPEG到SD卡（内部memcpy数据，调用方可立即释放原缓冲区）
void sdcard_task_save_jpeg(const char *filepath, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif
