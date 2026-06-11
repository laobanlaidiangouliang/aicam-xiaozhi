#include "sdcard_task.h"
#include "sdcard.h"
#include "esp_log.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <cstring>
#include <cstdlib>
#include <errno.h>

static const char *TAG = "SDCARD_TASK";

// 队列消息：文件路径 + JPEG数据 + 长度
struct SdSaveMsg {
    char filepath[64];
    uint8_t *data;
    size_t len;
};

static QueueHandle_t g_sd_queue = nullptr;
static TaskHandle_t g_sd_task_handle = nullptr;

// SD卡写入任务主循环
static void sdcard_save_task(void *arg) {
    SdSaveMsg msg;
    while (true) {
        if (xQueueReceive(g_sd_queue, &msg, portMAX_DELAY) == pdTRUE) {
            esp_err_t ret = sdcard_save_file(msg.filepath, msg.data, msg.len);
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "写入成功: %s (%zu bytes)", msg.filepath, msg.len);
            } else {
                ESP_LOGE(TAG, "写入失败: %s (err=%d)", msg.filepath, ret);
            }
            free(msg.data);  // 释放拷贝的数据
        }
    }
}

void sdcard_task_start(void) {
    if (g_sd_queue) return;  // 已启动

    g_sd_queue = xQueueCreate(4, sizeof(SdSaveMsg));
    if (!g_sd_queue) {
        ESP_LOGE(TAG, "创建SD写入队列失败");
        return;
    }

    BaseType_t ret = xTaskCreate(
        sdcard_save_task,
        "sdcard_save",
        4096,
        nullptr,
        tskIDLE_PRIORITY + 2,
        &g_sd_task_handle
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "创建SD写入任务失败");
        vQueueDelete(g_sd_queue);
        g_sd_queue = nullptr;
        return;
    }

    ESP_LOGI(TAG, "SD写入任务已启动");

     // 挂载后立刻测试写入
    FILE* test = fopen("/sdcard/test.txt", "w");
    ESP_LOGI(TAG, "挂载后立刻测试: fopen=%p errno=%d", test, errno);
    if (test) {
        fprintf(test, "hello");
        fclose(test);
        ESP_LOGI(TAG, "测试文件写入成功");
    }

}

void sdcard_task_save_jpeg(const char *filepath, const uint8_t *data, size_t len) {
    if (!g_sd_queue || !data || !filepath) return;

    SdSaveMsg msg;
    strncpy(msg.filepath, filepath, sizeof(msg.filepath) - 1);
    msg.filepath[sizeof(msg.filepath) - 1] = '\0';
    msg.len = len;

    // 拷贝数据，确保任务切换后数据有效
    msg.data = (uint8_t*)malloc(len);
    if (!msg.data) {
        ESP_LOGE(TAG, "malloc失败，无法入队: %s", filepath);
        return;
    }
    memcpy(msg.data, data, len);

    if (xQueueSend(g_sd_queue, &msg, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGE(TAG, "SD写入队列已满，丢弃: %s", filepath);
        free(msg.data);
    }
}
