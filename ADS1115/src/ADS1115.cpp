/**
 *    @file     ADS1115.cpp
 *    @author   Roman Spirin (roman.spirin@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This file contains all implementations to use ADS1115 adc.
 *
 *    @details 
 *       Based on port to mbed by Arve Seljebu - arve0.github.io
 *       Based on Adafruit Industries library
 * 
 *    @date 2023
 * 
 *    @copyright Copyright (C) 2023 CNPEM (cnpem.br)
*/
 
#include "ADS1115.hpp"
 
ADS1115::ADS1115(I2C* i2c, uint8_t i2cAddress, int i2c_freq, conversion_type conv_type)
    : m_i2c( i2c )
    , m_i2cAddress ( i2cAddress << 1 )
    , m_i2c_freq( i2c_freq )
    , conv_mode ( conv_type )
{
    m_i2c->frequency(m_i2c_freq);

    //perform i2c general reset
    _ack = ADS1115::generalReset();
}
 
int ADS1115::writeRegister(uint8_t i2cAddress, uint8_t reg, uint16_t value) {
    m_i2c->lock();
    m_i2c->start();
    _ack = m_i2c->write(i2cAddress);
    if(_ack == 1)
        _ack = m_i2c->write((char)reg);
    if(_ack == 1)
        _ack = m_i2c->write((char)(value>>8));
    if(_ack == 1)
        _ack = m_i2c->write((char)(value & 0xFF));
    m_i2c->stop(); 
    m_i2c->unlock();
    return _ack; //0: NACK, 1: ACK, 2: timeout
}
 
int ADS1115::readRegister(uint8_t i2cAddress, uint8_t reg, uint16_t* register_data) {
    //Send write transaction containing register address
    m_i2c->lock();
    m_i2c->start();
    _ack = m_i2c->write(i2cAddress);
    if(_ack == 1)
        _ack = m_i2c->write(reg);
    m_i2c->stop();

    //starting a read transaction
    m_i2c->start();
    if(_ack == 1)
        _ack = m_i2c->write(i2cAddress|0b1);
    if(_ack == 1){
        data.data8[1] = m_i2c->read(1);
        data.data8[0] = m_i2c->read(1);
    }
    m_i2c->stop();
    m_i2c->unlock();
    *register_data = data.data16;

    return _ack; //0: NACK, 1: ACK, 2: timeout
}

uint16_t ADS1115::getStatus(int* ack){
    uint16_t temp_uint16;
    // Read config register to the ADC
    _ack = readRegister(m_i2cAddress, ADS1115_REG_POINTER_CONFIG,&temp_uint16);
    if(ack)
        *ack = _ack;
    return temp_uint16;
}

int ADS1115::generalReset(void){
    m_i2c->lock();
    m_i2c->start();
    _ack = m_i2c->write(ADS1115_GENERAL_ADDRESS);
    if(_ack == 1)
        _ack = m_i2c->write(ADS1115_COMMAND_RESET);
    m_i2c->stop();
    m_i2c->unlock();

    return _ack;
}

int ADS1115::configureReadyPin(void){

    // Write low threshold register to ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_LOWTHRESH, 0x0000);
    if(_ack != 1) return _ack;
    // Write high threshold register to ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_HITHRESH, 0x8000);
    return _ack; //0: NACK, 1: ACK, 2: timeout
}

int ADS1115::startContinuous(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate){

    // Prepare Config Register
    uint16_t config = ADS1115_REG_CONFIG_OS_MASK    | // Begin a single conversion (when in power-down mode)
                    ADS1115_REG_CONFIG_CQUE_1CONV   | // Disable the comparator (default val)
                    ADS1115_REG_CONFIG_CLAT_NONLAT  | // Non-latching (default val)
                    ADS1115_REG_CONFIG_CPOL_ACTVLOW | // Alert/Rdy active low   (default val)
                    ADS1115_REG_CONFIG_CMODE_TRAD   | // Traditional comparator (default val)
                    ADS1115_REG_CONFIG_MODE_CONTIN;   // Single-shot/continuous mode (default)/
 
    // Set channel(s)
    config |= chan;
    m_channel = chan;
 
    // Set PGA/voltage range
    config |= voltageRange*0x0200;
    m_voltageRange = voltageRange;
 
    // Set Data rate
    config |= dataRate*0x0020;
    m_dataRate = dataRate;

    // Write config register to the ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_CONFIG, config);

    return _ack; //0: NACK, 1: ACK, 2: timeout
}

int ADS1115::startSingle(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate){
    
    // Prepare Config Register
    uint16_t config = ADS1115_REG_CONFIG_OS_MASK    | // Begin a single conversion (when in power-down mode)
                    ADS1115_REG_CONFIG_CQUE_1CONV   | // Disable the comparator (default val)
                    ADS1115_REG_CONFIG_CLAT_NONLAT  | // Non-latching (default val)
                    ADS1115_REG_CONFIG_CPOL_ACTVLOW | // Alert/Rdy active low   (default val)
                    ADS1115_REG_CONFIG_CMODE_TRAD   | // Traditional comparator (default val)
                    ADS1115_REG_CONFIG_MODE_SINGLE;   // Single-shot/continuous mode (default)/
 
    // Set channel(s)
    config |= chan;
    m_channel = chan;
 
    // Set PGA/voltage range
    config |= voltageRange*0x0200;
    m_voltageRange = voltageRange;
 
    // Set Data rate
    config |= dataRate*0x0020;
    m_dataRate = dataRate;

    // Write config register to the ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_CONFIG, config);

    return _ack; //0: NACK, 1: ACK, 2: timeout
}

chan_t ADS1115::getCurrentChannel(void){
    return m_channel;
}
 
uint16_t ADS1115::readADC(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int* ack)
{
    uint16_t temp_uint16;
    // Prepare Config Register
    uint16_t config = ADS1115_REG_CONFIG_OS_SINGLE    | // Begin a single conversion (when in power-down mode)
                    ADS1115_REG_CONFIG_CQUE_NONE    | // Disable the comparator (default val)
                    ADS1115_REG_CONFIG_CLAT_NONLAT  | // Non-latching (default val)
                    ADS1115_REG_CONFIG_CPOL_ACTVLOW | // Alert/Rdy active low   (default val)
                    ADS1115_REG_CONFIG_CMODE_TRAD   | // Traditional comparator (default val)
                    ADS1115_REG_CONFIG_MODE_SINGLE;   // Single-shot/continuous mode (default)/
 
    // Set channel(s)
    config |= chan;
    m_channel = chan;
 
    // Set PGA/voltage range
    config |= voltageRange*0x0200;
    m_voltageRange = voltageRange;
 
    // Set Data rate
    config |= dataRate*0x0020;
    m_dataRate = dataRate;

    // Write config register to the ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_CONFIG, config);
    if(_ack != 1) return 0;
    // Wait for the conversion to complete
    m_conversionDelay = ADS1115_DR_DELAY_MS[m_dataRate];
    ThisThread::sleep_for(m_conversionDelay);
 
    _ack = readRegister(m_i2cAddress, ADS1115_REG_POINTER_CONVERT,&temp_uint16);
    if(_ack != 1) return 0;
    // Read the conversion results
    if(ack)
        *ack = _ack;
    return temp_uint16;
}
 
float ADS1115::readADC_V(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int* ack){
    uint16_t adc_value;
    int adc_value_int;
    
    adc_value = readADC(chan,voltageRange,dataRate,ack);

    if(adc_value > 0x7fff){
        if(conv_mode == SINGLE_ENDED)
            adc_value_int = 0;
        else if(conv_mode == DIFFERENTIAL){
            adc_value_int = (int)(adc_value ^ 0xffff) + 1;
            adc_value_int *= -1;
        }
    }
    else{
        adc_value_int = (int)(adc_value);
    }
    return ((float)(adc_value_int))*ADS1115_VR_MULTIPLIER_MV[m_voltageRange]/1000/(1<<15);
}

float ADS1115::readADC_V_rdy(int* ack) {
    uint16_t adc_value;
    int adc_value_int;
    
    adc_value = getLastConversion(ack);

    if(adc_value > 0x7fff){
        if(conv_mode == SINGLE_ENDED)
            adc_value_int = 0;
        else if(conv_mode == DIFFERENTIAL){
            adc_value_int = (int)(adc_value ^ 0xffff) + 1;
            adc_value_int *= -1;
        }
    }
    else{
        adc_value_int = (int)(adc_value);
    }

    return ((float)(adc_value_int))*ADS1115_VR_MULTIPLIER_MV[m_voltageRange]/1000/(1<<15);
}

uint16_t ADS1115::getMultiplier_mV(void){
    return ADS1115_VR_MULTIPLIER_MV[m_voltageRange];
}
 
int ADS1115::startComparator_SingleEnded(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int16_t threshold)
{
    // Prepare Config Register
    uint16_t config = ADS1115_REG_CONFIG_CQUE_1CONV   | // Comparator enabled and asserts on 1 match
                    ADS1115_REG_CONFIG_CLAT_LATCH   | // Latching mode
                    ADS1115_REG_CONFIG_CPOL_ACTVLOW | // Alert/Rdy active low   (default val)
                    ADS1115_REG_CONFIG_CMODE_TRAD   | // Traditional comparator (default val)
                    ADS1115_REG_CONFIG_MODE_SINGLE;   // Single-shot mode (default)
 
    // Set channel(s)
    config |= chan;
    m_channel = chan;
 
    // Set PGA/voltage range
    config |= voltageRange*0x0200;
    m_voltageRange = voltageRange;
 
    // Set Data rate
    config |= dataRate*0x0020;
    m_dataRate = dataRate;
 
    // Set the high threshold register
    // Shift 12-bit results left 4 bits for the ADS1115
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_HITHRESH, threshold);
    if(_ack != 1) return _ack;

    // Write config register to the ADC
    _ack = writeRegister(m_i2cAddress, ADS1115_REG_POINTER_CONFIG, config);

    return _ack; //0: NACK, 1: ACK, 2: timeout
}
 
uint16_t ADS1115::getLastConversion(int*ack){
    uint16_t temp_uint16;
    // Read the conversion results
    _ack = readRegister(m_i2cAddress, ADS1115_REG_POINTER_CONVERT,&temp_uint16);
    if(ack)
        *ack = _ack;
    return temp_uint16;
}