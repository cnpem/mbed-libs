/**
 *    @file     LCD_I2C.cpp
 *    @author   Roman Spirin (roman.spirin@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This file contains all implementations to use I2C LCDs.
 *
 *    @details 
 *      Header file to support I2C LCDs. 
 *      Tested on Orient LCD Display
 *      Part Number AMC1602AR-B-B6WTDW-I2C
 *
 *    @date 2023
 *
 *    @copyright Copyright (C) 2023 CNPEM (cnpem.br)
 */

#include "LCD_I2C.h"

LCD_I2C::LCD_I2C(I2C* i2c, uint8_t i2cAddress, int frequency)
    : _i2cAddress( i2cAddress )
    , _i2c( i2c )
{
    _i2c->frequency(frequency);

    int ack = WriteInst(0x38); //DL=1: 8 bits; N=1: 2 line; F=0: 5 x 8dots
    if(ack == 1)
        ack = WriteInst(0x0C); // D=1, display on; C=B=0; cursor off; blinking off;
    if(ack == 1)
        ack = WriteInst(0x06);  // I/D=1: Increment by 1; S=0: No shift
    if(ack == 1)
        ack = cls();
    if(ack != 1) 
        error("LCD_I2C initialization error\r\n");
    else
        debug("LCD_I2C initialization completed successfully!\r\n");
}

int LCD_I2C::cls() {
    int ack = WriteInst(CMD_CLEAR_DISPLAY);           // clear screen, and set cursor to 0
    if(ack != 1) return ack;
    ThisThread::sleep_for(LONG_DELAY_MS);         // This command takes 1.98 ms
    return ack; //0: NACK, 1: ACK, 2: timeout
}

int LCD_I2C::home() {
    int ack = WriteInst(CMD_RETURN_HOME);           // cleer screen, and set cursor to 0
    if(ack != 1) return ack;
    ThisThread::sleep_for(LONG_DELAY_MS);      // This command takes 1.98 ms
    return ack; //0: NACK, 1: ACK, 2: timeout
}

int LCD_I2C::locate(uint8_t column, uint8_t row) {
    uint8_t _column = column % 16;
    uint8_t _row = row % 2;
    int ack = WriteInst(CMD_SET_DDRAM_ADDR | (_column + 0x40*_row));
    return ack; //0: NACK, 1: ACK, 2: timeout
}

int LCD_I2C::WriteInst(uint8_t byInst) {
    _i2c->lock();
    _i2c->start();
    int ack = _i2c->write(_i2cAddress);
    if(ack == 1)
        ack = _i2c->write(CTRL_COMMAND_LAST);
    if(ack == 1)
        ack = _i2c->write(byInst);
    wait_us(SHORT_DELAY_US);
    _i2c->stop();
    _i2c->unlock();
    return ack; //0: NACK, 1: ACK, 2: timeout
}

int LCD_I2C::print(const char* text) {
    if(text){
        int ack;
        _i2c->lock();
        _i2c->start();
        ack = _i2c->write(_i2cAddress);
        if(ack == 1)
            ack = _i2c->write(CTRL_DATA_LAST); //last transaction
        if(ack == 1){
            while (*text){
                ack = _i2c->write(*text++);
                if(ack != 1)
                    break;
                wait_us(SHORT_DELAY_US);
            }
        }
        _i2c->stop();
        _i2c->unlock();
        return ack; //0: NACK, 1: ACK, 2: timeout
    }
    else
        return -1; //-1: text is NULL
}

int LCD_I2C::print_in_position(uint8_t column, uint8_t row, const char* text) {
    if(text){
        int ack;
        uint8_t _column = column % COLUMN_NUMBER;
        uint8_t _row = row % ROW_NUMBER;
        _i2c->lock();
        _i2c->start();
        ack = _i2c->write(_i2cAddress);
        if(ack == 1)
            ack = _i2c->write(CTRL_COMMAND_NOT_LAST);
        if(ack == 1)
            ack = _i2c->write((CMD_SET_DDRAM_ADDR | (_column + 0x40*_row)));
        wait_us(SHORT_DELAY_US);
        if(ack == 1)
            ack = _i2c->write(CTRL_DATA_LAST); //last transaction
        if(ack == 1){
            while (*text){
                ack = _i2c->write(*text++);
                if(ack != 1)
                    break;
                wait_us(SHORT_DELAY_US);
            }
        }
        _i2c->stop();
        _i2c->unlock();
        return ack; //0: NACK, 1: ACK, 2: timeout
    }
    else
        return -1; //-1: text is NULL
}

int LCD_I2C::enableCursorBlinking(uint8_t enable){
    int ack;
    if(enable)
        ack = WriteInst(0x0D); // D=1, display on; C=1 and B=1; cursor off; blinking on;
    else
        ack = WriteInst(0x0C); // D=1, display on; C=B=0; cursor off; blinking off;
    return ack; //0: NACK, 1: ACK, 2: timeout
}