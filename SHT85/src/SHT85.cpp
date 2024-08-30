/**
 *    @file     SHT85.cpp
 *    @author   Patricia Nallin <patricia.nallin@lnls.br>
 *
 *    @brief This file contains all implementations to use I2C SHT85.
 *
 *    @details 
 *      Source file to support I2C SHT85. 
 *      Tested on ...
 *
 *    @date 2024
 *
 *    @copyright Copyright (C) 2024 CNPEM (cnpem.br)
 */

#include "SHT85.hpp"
#include <stdint.h>

SHT85::SHT85(I2C* i2c, uint8_t i2cAddress)
    : _i2cAddress( i2cAddress << 1)
    , _i2c( i2c )
{
    _i2c->frequency(SHT85_DEFAULT_I2C_SCL_FREQ);

    readData.humidity = 0;
    readData.temperature = 0;
}

etError SHT85::ReadSerialNumber(uint32_t* serialNumber){

    _ack = ReadInst(CMD_READ_SERIALNBR, _payload, 6);
        
    // if no error, calc serial number as 32-bit integer
    if(_ack == SHT85_ACK) {
        _ack = CheckCrc(&_payload[0], 2, _payload[2]);
        if(_ack == SHT85_ACK){
            _ack = CheckCrc(&_payload[3], 2, _payload[5]);
            if(_ack == SHT85_ACK){
                *serialNumber = (_payload[0] << 24) | (_payload[1] << 16) | (_payload[3] << 8) | _payload[4];
            }
        }
    }
    if(_ack != SHT85_ACK){
        *serialNumber = 0;
    }
    ThisThread::sleep_for(SHORT_DELAY);

    return _ack;
}

etError SHT85::ReadStatus(uint16_t* status){

    _ack = ReadInst(CMD_READ_STATUS, _payload, 3);
        
    // if no error
    if(_ack == SHT85_ACK) {
        *status = (_payload[0] << 8) | _payload[1];
    }
    ThisThread::sleep_for(SHORT_DELAY);

    return _ack;
}

etError SHT85::ClearAllAlertFlags(void){
  _ack = WriteInst(CMD_CLEAR_STATUS);
  ThisThread::sleep_for(SHORT_DELAY);

  return _ack;
}

etError SHT85::EnableHeater(void){
  _ack = WriteInst(CMD_HEATER_ENABLE);
  ThisThread::sleep_for(SHORT_DELAY);

  return _ack;
}

etError SHT85::DisableHeater(void){
  _ack = WriteInst(CMD_HEATER_DISABLE);
  ThisThread::sleep_for(SHORT_DELAY);

  return _ack;
}

etError SHT85::SoftReset(void){
  _ack = WriteInst(CMD_SOFT_RESET);
  
  // if no error, wait 100 ms after reset
  if(_ack == SHT85_ACK) {
    ThisThread::sleep_for(500ms);
  }
  return _ack;
}

etError SHT85::StartPeriodicMeasurment(etPeriodicMeasureModes measureMode){
    _ack = StopPeriodicMeasurment();
    ThisThread::sleep_for(SHORT_DELAY);
    if(_ack == SHT85_ACK){
        _ack = WriteInst((etCommands)measureMode);
    }
    ThisThread::sleep_for(SHORT_DELAY);

    return _ack;
}

etError SHT85::StopPeriodicMeasurment(void){
    _ack = WriteInst(CMD_BREAK);
    ThisThread::sleep_for(SHORT_DELAY);
        
    return _ack;
}

etError SHT85::SingleMeasurement(etSingleMeasureModes measureMode, uint8_t timeout){
    _ack = StopPeriodicMeasurment();
    ThisThread::sleep_for(SHORT_DELAY);
    
    if(_ack == SHT85_ACK){
        _ack = WriteInst((etCommands)measureMode);
    }

    if(_ack == SHT85_ACK) {
    
        while(timeout--) {
        
            _ack = ReadInst(CMD_FETCH_DATA, _payload, 6);
            if(_ack == SHT85_ACK) 
                break;
            else
                ThisThread::sleep_for(1ms);
        }
        
        timeout == 0 ? _ack = SHT85_TIMEOUT_ERROR : _ack;

        ThisThread::sleep_for(SHORT_DELAY);

        if(_ack == SHT85_ACK){
            _ack = CheckCrc(&_payload[0], 2, _payload[2]);
            if(_ack == SHT85_ACK){
                _ack = CheckCrc(&_payload[3], 2, _payload[5]);
            }

            if(_ack == SHT85_ACK) {
                _rawValue.temperature = (_payload[0] << 8) | _payload[1];
                _rawValue.humidity = (_payload[3] << 8) | _payload[4];

                readData.temperature = CalcTemperature(_rawValue.temperature);
                readData.humidity = CalcHumidity(_rawValue.humidity);
                readData.dewPoint = CalcDewPoint(readData.temperature, readData.humidity);
            }
        }

    }

    return _ack;
}

etError SHT85::ReadMeasurementBuffer(void){
    
    _ack = ReadInst(CMD_FETCH_DATA, _payload, 6);

    if(_ack == SHT85_ACK){
        _ack = CheckCrc(&_payload[0], 2, _payload[2]);
        if(_ack == SHT85_ACK){
            _ack = CheckCrc(&_payload[3], 2, _payload[5]);
        }
    }
        
    // if no error
    if(_ack == SHT85_ACK) {
        _rawValue.temperature = (_payload[0] << 8) | _payload[1];
        _rawValue.humidity = (_payload[3] << 8) | _payload[4];

        readData.temperature = CalcTemperature(_rawValue.temperature);
        readData.humidity = CalcHumidity(_rawValue.humidity);
        readData.dewPoint = CalcDewPoint(readData.temperature, readData.humidity);
    }
    ThisThread::sleep_for(SHORT_DELAY);

    return _ack;
}

etError SHT85::WriteInst(uint16_t instruction) {
    _i2c->lock();
    _i2c->start();

    // write the sensor I2C address with the write flag
    _ack = _i2c->write((char)(_i2cAddress));
    // write the upper 8 bits and lower 8 bits of the command to the sensor
    _ack |= _i2c->write(instruction >> 8);
    _ack |= _i2c->write(instruction & 0xFF);
   
    ThisThread::sleep_for(100ms);
    _i2c->stop();
    _i2c->unlock();

    return _ack;
}

etError SHT85::ReadInst(uint16_t instruction, char* data, uint8_t nBytes) {
    _i2c->lock();

    _i2c->start();
    // write the sensor I2C address with the write flag
    _ack = _i2c->write(_i2cAddress);
    // write the upper 8 bits and lower 8 bits of the command to the sensor
    _ack |= _i2c->write(instruction >> 8);
    _ack |= _i2c->write(instruction & 0xFF);
    _i2c->stop();

    ThisThread::sleep_for(5ms);

    _i2c->start();
    // write the sensor I2C address with the read flag
    #ifdef TARGET_MBED_LPC1768

        _ack |= _i2c->write(_i2cAddress | 0x01);
        for(int i=0; i<nBytes-1; i++){
            data[i] = _i2c->read(SHT85_ACK);
        }
        data[nBytes-1] = _i2c->read(SHT85_NO_ACK);

    #else

        _ack |= _i2c->read(_i2cAddress, data, nBytes);

    #endif
    _i2c->stop();


    _i2c->unlock();

    return _ack;
}

uint8_t SHT85::CalcCrc(char data[], uint8_t nBytes) {
  uint8_t bit;        // bit mask
  uint8_t crc = 0xFF; // calculated checksum
  uint8_t byteCtr;    // byte counter
  
  // calculates 8-Bit checksum with given polynomial
  for(byteCtr = 0; byteCtr < nBytes; byteCtr++) {
    crc ^= (data[byteCtr]);
    for(bit = 8; bit > 0; --bit) {
      if(crc & 0x80) {
        crc = (crc << 1) ^ CRC_POLYNOMIAL;
      } else {
        crc = (crc << 1);
      }
    }
  }
  return crc;
}

etError SHT85::CheckCrc(char data[], uint8_t nBytes, char checksum) {
  // calculates 8-Bit checksum
  uint8_t crc = CalcCrc(data, nBytes);
  
  // verify checksum
  return (crc != checksum) ? SHT85_CHECKSUM_ERROR : SHT85_ACK;
}

float SHT85::CalcTemperature(uint16_t rawValue){
  // calculate temperature [�C]
  // T = -45 + 175 * rawValue / (2^16-1)
  return 175.0f * (float)rawValue / 65535.0f - 45.0f;
}

float SHT85::CalcHumidity(uint16_t rawValue){
  // calculate relative humidity [%RH]
  // RH = rawValue / (2^16-1) * 100
  return 100.0f * (float)rawValue / 65535.0f;
}

float SHT85::CalcDewPoint(float temperature, float humidity){
    float dewPoint = 0;
    float dewPointFactor = 0;

    dewPointFactor = log(humidity/100) + 
                    (DEW_POINT_CONSTANT_BETA*temperature)/
                    (DEW_POINT_CONSTANT_BETA + temperature);
    
    dewPoint = DEW_POINT_CONSTANT_LAMBDA*dewPointFactor/
               (DEW_POINT_CONSTANT_BETA - dewPointFactor);

    return dewPoint;
}
