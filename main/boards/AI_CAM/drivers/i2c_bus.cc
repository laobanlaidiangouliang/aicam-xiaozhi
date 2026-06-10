#include "i2c_bus.h"
#include "config.h"
#include "esp_log.h"

static const char *TAG = "I2C_BUS";

// 这里可以放你的所有I2C设备初始化
void i2c_devices_init(void) {
    // 示例：初始化你的温湿度传感器
    // bme280_init(codec_i2c_bus_, 0x76);
    ESP_LOGI(TAG, "All I2C devices initialized");
}

