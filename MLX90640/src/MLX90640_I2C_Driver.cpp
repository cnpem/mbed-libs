/*
 * Copyright (C) 2026 CNPEM (cnpem.br)
 * Author: Mauro Brandão <mauro.brandao@lnls.br>
 *
 * MLX90640 I2C Driver (mbed backend)
 *
 * C++ implementation of the I2C abstraction layer required by the
 * Melexis MLX90640 API. Provides hardware access via mbed::I2C.
 */

#include <stdint.h>
#include <stdio.h>

#include "mbed.h"
#include "MLX90640.h"

#define CHUNK 32

static I2C* i2c = nullptr;

void MLX90640_SetI2C(I2C* instance) {
    i2c = instance;
}

I2C* MLX90640_GetI2C() {
    return i2c;
}

extern "C" void MLX90640_I2CInit(void) {
	if (!i2c) {
		return;
	}
	i2c->frequency(MLX90640_DEFAULT_I2C_SCL_FREQ);
}

extern "C" void MLX90640_I2CFreqSet(int freq) {
	if (i2c) {
		i2c->frequency(freq);
	}
}

extern "C" int MLX90640_I2CRead(uint8_t slaveAddr,
                                uint16_t startAddress,
                                uint16_t nMemAddressRead,
                                uint16_t *data) {

    if (!i2c) {
        debug("[MLX90640_I2CRead] i2c is a nullptr\n");
        return MLX90640_I2C_NAK;
    }

    uint8_t addr[2];
    uint8_t buf[2 * CHUNK] = {0};
    memset(buf, 0, sizeof(buf));

    for (int i = 0; i < nMemAddressRead; i += CHUNK) {
        int chunk_size;
        if (nMemAddressRead - i > CHUNK) {
            chunk_size = CHUNK;
        } else {
            chunk_size = nMemAddressRead - i;
        }

        uint16_t current_addr = startAddress + i;

        addr[0] = (uint8_t)(current_addr >> 8);
        addr[1] = (uint8_t)(current_addr & 0xFF);

        // Write register address with repeated start.
        // Retry on transient I2C error.
        int rc = MLX90640_I2C_NAK;
        for (int retry = 0; retry < 3 && rc != MLX90640_I2C_ACK; retry++){
            if (retry > 0) wait_us(5000);
            rc = i2c->write(
                slaveAddr << 1,
                reinterpret_cast<const char*>(addr),
                2,
                true
            );
        }

        if (rc != MLX90640_I2C_ACK) {
            return MLX90640_I2C_NAK;
        }

        rc = i2c->read(
            slaveAddr << 1,
            reinterpret_cast<char*>(buf),
            2 * chunk_size
        );

        if (rc != MLX90640_I2C_ACK) {
            return MLX90640_I2C_NAK;
        }

        for (int j = 0; j < chunk_size; j++) {

            data[i + j] =
                ((uint16_t)buf[2 * j] << 8) |
                ((uint16_t)buf[2 * j + 1]);
        }
    }

    return MLX90640_I2C_ACK;
}

extern "C" int MLX90640_I2CWrite(uint8_t slaveAddr,
                                 uint16_t writeAddress,
                                 uint16_t value) {

    if (!i2c) {
        debug("[MLX90640_I2CWrite] i2c is a nullptr\n");
        return MLX90640_I2C_NAK;
    }

    uint8_t buf[4];

    buf[0] = (uint8_t)(writeAddress >> 8);
    buf[1] = (uint8_t)(writeAddress & 0xFF);
    buf[2] = (uint8_t)(value >> 8);
    buf[3] = (uint8_t)(value & 0xFF);

    for (int retry = 0; retry < 3; retry++) {
        if (retry > 0) wait_us(5000);
        int rc = i2c->write(
            slaveAddr << 1,
            reinterpret_cast<const char*>(buf),
            4
        );
        if (rc == MLX90640_I2C_ACK) return MLX90640_I2C_ACK;
    }

    return MLX90640_I2C_NAK;
}
