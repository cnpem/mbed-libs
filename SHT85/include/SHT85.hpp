/**
 *    @file     SHT85.hpp
 *    @author   Patricia Nallin <patricia.nallin@lnls.br>
 *
 *    @brief This header file contains all required definitions to use I2C SHT85.
 *
 *    @details 
 *      Header file to support I2C SHT85. 
 *      Tested on ...
 *
 *    @date 2024
 *
 *    @copyright Copyright (C) 2024 CNPEM (cnpem.br)
 */

#ifndef SHT85_H
#define SHT85_H

#include "mbed.h"
#include <cstdint>
#include <cmath>


#define SHT85_DEFAULT_I2C_ADDRESS        0x44
#define SHT85_DEFAULT_I2C_SCL_FREQ       400000
#define CRC_POLYNOMIAL                   0x131 // P(x) = x^8 + x^5 + x^4 + 1 = 100110001

#define SHORT_DELAY 2ms


// Errors
#define SHT85_NO_ACK                     0
#define SHT85_ACK                        1
#define SHT85_TIMEOUT_ERROR              2
#define SHT85_CHECKSUM_ERROR             4

#define DEW_POINT_MAGNUS_BETA            17.62
#define DEW_POINT_MAGNUS_LAMBDA          243.12


typedef uint8_t etError;

// Sensor Commands
typedef enum {
  CMD_READ_SERIALNBR = 0x3780, // read serial number
  CMD_READ_STATUS    = 0xF32D, // read status register
  CMD_CLEAR_STATUS   = 0x3041, // clear status register
  CMD_HEATER_ENABLE  = 0x306D, // enabled heater
  CMD_HEATER_DISABLE = 0x3066, // disable heater
  CMD_SOFT_RESET     = 0x30A2, // soft reset
  CMD_MEAS_SINGLE_H  = 0x2400, // single meas., high repeatability
  CMD_MEAS_SINGLE_M  = 0x240B, // single meas., medium repeatability
  CMD_MEAS_SINGLE_L  = 0x2416, // single meas., low repeatability
  CMD_MEAS_PERI_05_H = 0x2032, // periodic meas. 0.5 mps, high repeatability
  CMD_MEAS_PERI_05_M = 0x2024, // periodic meas. 0.5 mps, medium repeatability
  CMD_MEAS_PERI_05_L = 0x202F, // periodic meas. 0.5 mps, low repeatability
  CMD_MEAS_PERI_1_H  = 0x2130, // periodic meas. 1 mps, high repeatability
  CMD_MEAS_PERI_1_M  = 0x2126, // periodic meas. 1 mps, medium repeatability
  CMD_MEAS_PERI_1_L  = 0x212D, // periodic meas. 1 mps, low repeatability
  CMD_MEAS_PERI_2_H  = 0x2236, // periodic meas. 2 mps, high repeatability
  CMD_MEAS_PERI_2_M  = 0x2220, // periodic meas. 2 mps, medium repeatability
  CMD_MEAS_PERI_2_L  = 0x222B, // periodic meas. 2 mps, low repeatability
  CMD_MEAS_PERI_4_H  = 0x2334, // periodic meas. 4 mps, high repeatability
  CMD_MEAS_PERI_4_M  = 0x2322, // periodic meas. 4 mps, medium repeatability
  CMD_MEAS_PERI_4_L  = 0x2329, // periodic meas. 4 mps, low repeatability
  CMD_MEAS_PERI_10_H = 0x2737, // periodic meas. 10 mps, high repeatability
  CMD_MEAS_PERI_10_M = 0x2721, // periodic meas. 10 mps, medium repeatability
  CMD_MEAS_PERI_10_L = 0x272A, // periodic meas. 10 mps, low repeatability
  CMD_FETCH_DATA     = 0xE000, // readout measurements for periodic mode
  CMD_BREAK          = 0x3093, // stop periodic measurement
} etCommands;

// Single Shot Measurement Repeatability
typedef enum {
  SINGLE_MEAS_LOW        = CMD_MEAS_SINGLE_L, // low repeatability
  SINGLE_MEAS_MEDIUM     = CMD_MEAS_SINGLE_M, // medium repeatability
  SINGLE_MEAS_HIGH       = CMD_MEAS_SINGLE_H  // high repeatability
} etSingleMeasureModes;

// Periodic Measurement Configurations
typedef enum {
  PERI_MEAS_LOW_05_HZ    = CMD_MEAS_PERI_05_L,
  PERI_MEAS_LOW_1_HZ     = CMD_MEAS_PERI_1_L,
  PERI_MEAS_LOW_2_HZ     = CMD_MEAS_PERI_2_L,
  PERI_MEAS_LOW_4_HZ     = CMD_MEAS_PERI_4_L,
  PERI_MEAS_LOW_10_HZ    = CMD_MEAS_PERI_10_L,
  PERI_MEAS_MEDIUM_05_HZ = CMD_MEAS_PERI_05_M,
  PERI_MEAS_MEDIUM_1_HZ  = CMD_MEAS_PERI_1_M,
  PERI_MEAS_MEDIUM_2_HZ  = CMD_MEAS_PERI_2_M,
  PERI_MEAS_MEDIUM_4_HZ  = CMD_MEAS_PERI_4_M,
  PERI_MEAS_MEDIUM_10_HZ = CMD_MEAS_PERI_10_M,
  PERI_MEAS_HIGH_05_HZ   = CMD_MEAS_PERI_05_H,
  PERI_MEAS_HIGH_1_HZ    = CMD_MEAS_PERI_1_H,
  PERI_MEAS_HIGH_2_HZ    = CMD_MEAS_PERI_2_H,
  PERI_MEAS_HIGH_4_HZ    = CMD_MEAS_PERI_4_H,
  PERI_MEAS_HIGH_10_HZ   = CMD_MEAS_PERI_10_H,
} etPeriodicMeasureModes;

/**
 * @brief I2C SHT85 Sensor class
 */
class SHT85 {
public:
    struct {
            float temperature;
            float humidity;
            float dewPoint;
        }readData;

    /**
     * @brief Create SHT85 interface
     *
     * @param i2c i2c interface pointer
     * @param i2cAddress 7-bit I2C address of controller (optional)
     */
    SHT85(I2C* i2c, uint8_t i2cAddress = SHT85_DEFAULT_I2C_ADDRESS);


    /**
    * @brief Reads the serial number from sensor.
    * ------------------------------------------------------------------------------
    * @param serialNumber  pointer to serialNumber
    * @return Read status. ACK_ERROR: no acknowledgment from sensor, CHECKSUM_ERROR: checksum mismatch, ACK: no error
    */
    etError ReadSerialNumber(uint32_t* serialNumber);

    /**
    * @brief Reads the status register from the sensor.
    * ------------------------------------------------------------------------------
    * @param status        pointer to status variable
    * @return Read status. ACK_ERROR: no acknowledgment from sensor, CHECKSUM_ERROR: checksum mismatch, ACK: no error
    */
    etError ReadStatus(uint16_t* status);

    /**
    * @brief Clears all alert flags in status register from sensor.
    * ------------------------------------------------------------------------------
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError ClearAllAlertFlags(void);

    /**
    * @brief Enables the heater on sensor.
    * ------------------------------------------------------------------------------
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError EnableHeater(void);

    /**
    * @brief Disables the heater on sensor.
    * ------------------------------------------------------------------------------
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError DisableHeater(void);

    /**
    * @brief Calls the soft reset mechanism that forces the sensor into a well-defined
    * state without removing the power supply.
    * ------------------------------------------------------------------------------
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError SoftReset(void);

    /**
    * @brief Gets the temperature and the relative humidity from the sensor. This function polls
    * every 1ms until measurement is ready.
    *------------------------------------------------------------------------------
    * @param measureMode   repeatability for the measurement [low, medium, high]
    * @param timeout       polling timeout in milliseconds
    *
    * @return: error:      ACK_ERROR      = no acknowledgment from sensor
    *                      CHECKSUM_ERROR = checksum mismatch
    *                      TIMEOUT_ERROR  = timeout
    *                      NO_ERROR       = no error
   
    */
    etError SingleMeasurement(etSingleMeasureModes measureMode,
                                uint8_t timeout);
                                
    /**
    * @brief Starts periodic measurement.
    * ------------------------------------------------------------------------------
    * @param measureMode   defines the repeatability for the measurement and the measurement frequency [0.5, 1, 2, 4, 10] Hz
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError StartPeriodicMeasurment(etPeriodicMeasureModes measureMode);

    /**
    * @brief Stops periodic measurement.
    * ------------------------------------------------------------------------------
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error
    */
    etError StopPeriodicMeasurment(void);

    /**
    * @brief Reads last measurement from the sensor buffer.
    * ------------------------------------------------------------------------------
    * @return error. ACK_ERROR: no acknowledgment from sensor, CHECKSUM_ERROR: checksum mismatch, ACK: no error
    */
    etError ReadMeasurementBuffer(void);


private:

    /**
     * Write a command to SHT85.
     *
     * @param instruction    uint18 command instruction.
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    etError WriteInst(uint16_t instruction);

    /**
    * @brief Request a reading to SHT85.
    * ------------------------------------------------------------------------------
    * @param instruction    uint18 reading instruction.
    * @param data           pointer to vector to store data.
    * @param nBytes         total number of bytes to read, includind CRC bytes.
    * @return Command status. ACK_ERROR: no acknowledgment from sensor, ACK: no error.
    */
    etError ReadInst(uint16_t instruction, char* data, uint8_t nBytes);

    /**
    * @brief Calculates 8-Bit checksum with SHT85 polynomial.
    * ------------------------------------------------------------------------------
    * @param data   data vector.
    * @param nBytes number of bytes to include in checksum calculation.
    * @return 1-byte CRC result.
    */
    uint8_t CalcCrc(char data[], uint8_t nBytes);

    /**
    * @brief Check CRC value.
    * ------------------------------------------------------------------------------
    * @param data       data vector.
    * @param nBytes     number of bytes to include in checksum calculation.
    * @param checksum   checksum byte to compare with.
    * @return CHECKSUM_ERROR: checksum not valid, ACK: no error
    */
    etError CheckCrc(char data[], uint8_t nBytes, char checksum);

    /**
    * @brief Calculate temperature in Celsius degrees.
    * ------------------------------------------------------------------------------
    * @param rawValue   raw value read from SHT85.
    * @return float value for temperature, in Celsius degrees.
    */
    float CalcTemperature(uint16_t rawValue);

    /**
    * @brief Calculate humidity in %RH
    * ------------------------------------------------------------------------------
    * @param rawValue   raw value read from SHT85.
    * @return float value for humidity, in %RH.
    */
    float CalcHumidity(uint16_t rawValue);

    /**
    * @brief Calculate Dew Point in Celsius
    * ------------------------------------------------------------------------------
    * @param temperature   float value for temperature from SHT85.
    * @param humidity      float value for humidity from SHT85.
    * @return float value for Dew Point, in Celsius degrees.
    */
    float CalcDewPoint(float temperature, float humidity);

    uint8_t     _i2cAddress;    /**<  i2c device address */
    I2C*        _i2c;           /**<  i2c interface pointer */
    etError     _ack;

    char _payload[6];
    struct {
        uint16_t temperature;
        uint16_t humidity;
    }_rawValue;

};

#endif