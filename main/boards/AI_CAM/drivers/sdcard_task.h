#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 启动SD卡写入任务（在sdcard_init成功后调用）
void sdcard_task_start(void);

// 异步保存JPEG到SD卡（内部memcpy数据，调用方可立即释放原缓冲区）
void sdcard_task_save_jpeg(const char *filepath, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif
