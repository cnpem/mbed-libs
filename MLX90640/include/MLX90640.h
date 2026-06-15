/*
 * Copyright (C) 2026 CNPEM (cnpem.br)
 * Author: Mauro Brandão <mauro.brandao@lnls.br>
 */

#pragma once

#include <stdint.h>
#include "mbed.h"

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

class MLX90640 {
public:
    MLX90640(I2C* i2c, uint8_t address = MLX90640_DEFAULT_I2C_ADDRESS)
        : _address(address)
    {
        MLX90640_SetI2C(i2c);
    }

    uint8_t address() const { return _address; }

    int dumpEE(uint16_t* eeData) {
        return MLX90640_DumpEE(_address, eeData);
    }

    int extractParameters(uint16_t* eeData, paramsMLX90640* params) {
        return MLX90640_ExtractParameters(eeData, params);
    }

    int setDeviceMode(uint8_t mode) {
        return MLX90640_SetDeviceMode(_address, mode);
    }

    int setSubPageRepeat(uint8_t subPageRepeat) {
        return MLX90640_SetSubPageRepeat(_address, subPageRepeat);
    }

    int setRefreshRate(uint8_t rate) {
        return MLX90640_SetRefreshRate(_address, rate);
    }

    int setChessMode() {
        return MLX90640_SetChessMode(_address);
    }

    int getFrameData(uint16_t* frameData) {
        return MLX90640_GetFrameData(_address, frameData);
    }

    int getSubPageNumber(uint16_t* frameData) {
        return MLX90640_GetSubPageNumber(frameData);
    }

private:
    uint8_t _address;
};

#endif  // __cplusplus
