/*
 * Copyright (C) 2026 CNPEM (cnpem.br)
 * Author: Mauro Brandão <mauro.brandao@lnls.br>
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "MLX90640_API.h"
#include "MLX90640_I2C_Driver.h"

#define MLX90640_DEFAULT_I2C_ADDRESS        0x33
#define MLX90640_DEFAULT_I2C_SCL_FREQ       400000

#define MLX90640_0_5_HZ                     0x00
#define MLX90640_1_HZ                       0x01
#define MLX90640_2_HZ                       0x02
#define MLX90640_4_HZ                       0x03
#define MLX90640_8_HZ                       0x04
#define MLX90640_16_HZ                      0x05
#define MLX90640_32_HZ                      0x06
#define MLX90640_64_HZ                      0x07

#define MLX90640_I2C_ACK                    0
#define MLX90640_I2C_NAK                    -1

/**
 * @brief Set the I2C instance for MLX90640 communication
 * @param instance Pointer to the mbed I2C object
 */
void MLX90640_SetI2C(I2C* instance);

/**
 * @brief Get the I2C instance used for MLX90640 communication
 * @return Pointer to the mbed I2C object, or nullptr if not set
 */
I2C* MLX90640_GetI2C();

#ifdef __cplusplus
}
#endif
