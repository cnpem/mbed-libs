/**
 *    @file     DAC8562.cpp
 *    @author   Vinicius Silva Oliveira (vinicius.silva@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This implementation file contains all required methods to use DAC8562 dac.
 *
 *    @details
 *      Implementation file to support DAC8562 digital-to-analog converter.
 *
 *    @date 2023
 *
 *    @copyright Copyright (C) 2023 CNPEM (cnpem.br)
 */

#include "mbed.h"
#include "DAC8562.hpp"

DAC8562::DAC8562(mbed::SPI *p_spi, DigitalOut *chip_select, int spi_freq)
{
    _spi = p_spi;
    _nCS = chip_select;

    _spi->format(DAC862_DEFAULT_SPI_BITS, DAC862_DEFAULT_SPI_MODE);
    _spi->frequency(spi_freq);
}
	
int DAC8562::writeRegister(uint8_t* message){

    int len;
    char* rx_buffer = NULL;

    this->_nCS->write(0);
    _spi->lock();
    len = this->_spi->write((const char*) message, 3, rx_buffer, 0);
    _spi->unlock();
    this->_nCS->write(1);


    return (len==3);
}

uint8_t* DAC8562::dataParsing(uint8_t command, uint8_t address, uint16_t data){

    static uint8_t tx_buffer[3];

    memset(&tx_buffer, 0, sizeof(tx_buffer));

    tx_buffer[0] |= (command << 3);
    tx_buffer[0] |= address;
    tx_buffer[1] |= static_cast<uint8_t>((data & 0xFF00) >> 8);
    tx_buffer[2] |= static_cast<uint8_t>(data & 0x00FF);

    return tx_buffer;
}

uint16_t DAC8562::voltageParsing(float voltage){

    uint16_t value;
	uint8_t gain = 2; 

	value = (uint16_t)((voltage*65535)/(gain*VREF));

	return value;
}
int  DAC8562::init(){
    int ret_val;

    ret_val = this->resetAll();
    if(ret_val != 1) return ret_val;

    ret_val = this->powerUp(CHANNEL_A_B);
    if(ret_val != 1) return ret_val;

    ret_val = this->setInternalReference(true);
    if(ret_val != 1) return ret_val;

    ret_val = this->setGain(CHANNEL_A_B, 1);
    if(ret_val != 1) return ret_val;

    ret_val = this->setLDAC(0, 0);
    if(ret_val != 1) return ret_val;

    wait_us(1);
    return ret_val;
    
}
int DAC8562::setVoltage(channel_t channel, float voltage){

    uint16_t data = this->voltageParsing(voltage);
    uint8_t command = DAC8562_WRITE_UPDATE;
    uint8_t address;

    if(channel == CHANNEL_A)
        address = DAC8562_CHANNEL_A_ADDRESS;
    else if(channel == CHANNEL_B)
        address = DAC8562_CHANNEL_B_ADDRESS;
    else if(channel == CHANNEL_A_B)
        address = DAC8562_CHANNEL_A_B_ADDRESS;
    else
        return -1; //Unsupported channel

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);
}

int DAC8562::setGain(channel_t channel, bool gain){

    uint16_t data;
    uint8_t command = DAC8562_WRITE_REGISTER;
    uint8_t address = DAC8562_GAIN_ADDRESS;

    if(channel == CHANNEL_A)
        data = (gain) ? DAC8562_GAIN_B1_A2 : DAC8562_GAIN_B1_A1;
    else if(channel == CHANNEL_B)
        data = (gain) ? DAC8562_GAIN_B2_A1 : DAC8562_GAIN_B1_A1;
    else if(channel == CHANNEL_A_B)
        data = (gain) ? DAC8562_GAIN_B2_A2 : DAC8562_GAIN_B1_A1;
    else
        return -1; //Unsupported channel

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);

}
int DAC8562::update(channel_t channel){

    uint16_t data = DAC8562_DONT_CARE;
    uint8_t command = DAC8562_UPDATE;
    uint8_t address;

    if(channel == CHANNEL_A)
        address = DAC8562_CHANNEL_A_ADDRESS;
    else if(channel == CHANNEL_B)
        address = DAC8562_CHANNEL_B_ADDRESS;
    else if(channel == CHANNEL_A_B)
        address = DAC8562_CHANNEL_A_B_ADDRESS;
    else
        return -1; //Unsupported channel

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);


}
int DAC8562::reset(){

    uint16_t data = DAC8562_RESET_CHANNELS;
    uint8_t command = DAC8562_RESET;
    uint8_t address = DAC8562_DONT_CARE;

    uint8_t* message = this->dataParsing(command, address, data);
    return this->writeRegister(message);

}

int DAC8562::resetAll(){

    uint16_t data = DAC8562_RESET_ALL;
    uint8_t command = DAC8562_RESET;
    uint8_t address = DAC8562_DONT_CARE;

    uint8_t* message = this->dataParsing(command, address, data);
    return this->writeRegister(message);

}
int DAC8562::powerUp(channel_t channel){

    uint16_t data;
    uint8_t command = DAC8562_POWER;
    uint8_t address = DAC8562_DONT_CARE;

    if(channel == CHANNEL_A)
        data = DAC8562_POWERUP_CHANNEL_A;
    else if(channel == CHANNEL_B)
        data = DAC8562_POWERUP_CHANNEL_B;
    else if(channel == CHANNEL_A_B)
        data = DAC8562_POWERUP_CHANNEL_A_B;
    else
        return -1; //Unsupported channel

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);

}
int DAC8562::powerDown(channel_t channel, powerDown_t mode){

    uint16_t data;
    uint8_t command = DAC8562_POWER;
    uint8_t address = DAC8562_DONT_CARE;

    if(channel == CHANNEL_A){
        if(mode == _1KOHM)
            data = DAC8562_POWERDWN_CH_A_1K;
        else if(mode == _100KOHM)
            data = DAC8562_POWERDWN_CH_A_100K;
        else if(mode == HIGH_Z)
            data = DAC8562_POWERDWN_CH_A_HIZ;
        else
            return -2; //Unsupported mode
    }
    else if(channel == CHANNEL_B){
        if(mode == _1KOHM)
            data = DAC8562_POWERDWN_CH_B_1K;
        else if(mode == _100KOHM)
            data = DAC8562_POWERDWN_CH_B_100K;
        else if(mode == HIGH_Z)
            data = DAC8562_POWERDWN_CH_B_HIZ;
        else
            return -2; //Unsupported mode
    }
    else if(channel == CHANNEL_A_B){
        if(mode == _1KOHM)
            data = DAC8562_POWERDWN_CH_A_B_1K;
        else if(mode == _100KOHM)
            data = DAC8562_POWERDWN_CH_A_B_100K;
        else if(mode == HIGH_Z)
            data = DAC8562_POWERDWN_CH_A_B_HIZ;
        else
            return -2; //Unsupported mode
    }
    else
        return -1; //Unsupported channel

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);

}

int DAC8562::setLDAC(bool statusChA, bool statusChB){

    uint16_t data = DAC8562_LDAC_B1_A1;
    uint8_t command = DAC8562_LDAC_SET;
    uint8_t address = DAC8562_DONT_CARE;

    if(statusChA & statusChB)
        data = DAC8562_LDAC_B1_A1;
    else if(statusChA & !statusChB)
        data = DAC8562_LDAC_B0_A1;
    else if(!statusChA & statusChB)
        data = DAC8562_LDAC_B0_A1;
    else if(!statusChA & !statusChB)
        data = DAC8562_LDAC_B0_A0;

   uint8_t* message = this->dataParsing(command, address, data);
   return this->writeRegister(message);

}
int DAC8562::setInternalReference(bool isInternalReference){


    uint16_t data;
    uint8_t command = DAC8562_INT_REF;
    uint8_t address = DAC8562_DONT_CARE;

    data = (isInternalReference) ? DAC8562_INT_REF_ENABLE : DAC8562_INT_REF_DISABLE;

    uint8_t* message = this->dataParsing(command, address, data);
    return this->writeRegister(message);
}

int DAC8562::test(){
    int ret_val;
    ret_val = this->init();
    if(ret_val != 1) return ret_val;
    float volt = 0.0;
    float voltStep = (2*VREF)/DAC8562_NUMBER_OF_STEPS;
            
    for(int i=0; i<=DAC8562_NUMBER_OF_STEPS; i++){
        ret_val = this->setVoltage(DAC8562::CHANNEL_B, volt + voltStep*i);
        if(ret_val != 1) return ret_val;
        ThisThread::sleep_for(1ms);
 
        if(volt==2*VREF){
            voltStep = -voltStep;
            i = 0;
        }
                
    }
    return ret_val;
    
}


