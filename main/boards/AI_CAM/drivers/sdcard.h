#pragma once
#include <esp_err.h>

esp_err_t sdcard_init(void);
esp_err_t sdcard_deinit(void);
esp_err_t sdcard_save_file(const char* path, const uint8_t* data, size_t len);
bool      sdcard_is_mounted(void);

