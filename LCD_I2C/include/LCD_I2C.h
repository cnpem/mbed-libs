/**
 *    @file     LCD_I2C.hpp
 *    @author   Roman Spirin (roman.spirin@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This header file contains all required definitions to use I2C LCDs.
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

#ifndef ORIENT_LCD_H
#define ORIENT_LCD_H

#include "mbed.h"

#define DISPLAY_DEFAULT_I2C_ADDRESS     0x78
#define DISPLAY_DEFAULT_I2C_FREQUENCY   100000

#define LONG_DELAY_MS           2ms
#define SHORT_DELAY_US          48

#define ROW_NUMBER              2
#define COLUMN_NUMBER           16

#define CMD_CLEAR_DISPLAY       (0x01)  //0b1
#define CMD_RETURN_HOME         (0x02)  //0b10
#define CMD_ENTRY_MODE_SET      (0x04)  //0b100
#define CMD_DISPLAY_CONTROL     (0x08)  //0b1000
#define CMD_CURSOR_SHIFT        (0x10)  //0b10000
#define CMD_FUNCTION_SET        (0x20)  //0b100000
#define CMD_SET_CGRAM_ADDR      (0x40)  //0b1000000
#define CMD_SET_DDRAM_ADDR      (0x80)  //0b10000000

#define CTRL_COMMAND_LAST       0x00
#define CTRL_COMMAND_NOT_LAST   0x80
#define CTRL_DATA_LAST          0x40 
#define CTRL_DATA_NOT_LAST      0xC0

/**
 * @brief I2C LCD class
 */
class LCD_I2C {
public:
    /**
     * @brief Create an I2C LCD interface
     *
     * @param i2c i2c interface pointer
     * @param i2cAddress 7-bit I2C address of controller (optional)
     * @param frequency I2C bus speed (optional)
     */
    LCD_I2C(I2C* i2c, uint8_t i2cAddress = DISPLAY_DEFAULT_I2C_ADDRESS, int frequency = DISPLAY_DEFAULT_I2C_FREQUENCY);

    /**
     * Clear Screen
     *
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    int cls();

    /**
     * Locate cursor at desired position
     *
     * @param column    desired column
     * @param row       desired row
     *
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    int locate(uint8_t column, uint8_t row);

    /**
     * Clear display and return cursor to 0,0 position
     *
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    int home();  

    /**
     * Print string in lcd at current cursor location
     *
     * @param text      pointer to desired string
     *
     * @return Print status. -1: text is null, 0: I2C NACK, 1: I2C ACK, 2: timeout
     */
    int print(const char* text);

    /**
     * Locate cursor at desired position and print string
     *
     * @param column    desired column
     * @param row       desired row
     * @param text      pointer to desired string
     *
     * @return Print status. -1: text is null, 0: I2C NACK, 1: I2C ACK, 2: timeout
     */
    int print_in_position(uint8_t column, uint8_t row, const char* text);
    
    /**
     * Enable and Disable cursor blink at current position
     *
     * @param enable    enable cursor blink (1) and disable (0)
     *
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    int enableCursorBlinking(uint8_t enable);

private:

    /**
     * Write Instruction to I2C
     *
     * @param byInst    byte instruction
     *
     * @return I2C interface status. 0: NACK, 1: ACK, 2: timeout
     */
    int WriteInst(uint8_t byInst);

    uint8_t     _i2cAddress;    /**<  i2c device address */
    I2C*        _i2c;           /**<  i2c interface pointer */

};

#endif