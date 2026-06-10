#pragma once
#include "driver/i2c_master.h"

// 直接引用板级里已经初始化好的总线
extern i2c_master_bus_handle_t codec_i2c_bus_;

// 你的I2C设备初始化函数，在这里统一声明
void i2c_devices_init(void);

