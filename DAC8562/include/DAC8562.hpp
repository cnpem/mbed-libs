/**
 *    @file     DAC8562.hpp
 *    @author   Vinicius Silva Oliveira (vinicius.silva@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This header file contains all required definitions to use DAC8562 dac.
 *
 *    @details
 *      Header file to support DAC8562 digital-to-analog converter.
 *
 *    @date 2023
 *
 *    @copyright Copyright (C) 2023 CNPEM (cnpem.br)
 */

#ifndef __DAC8562_HPP__
#define __DAC8562_HPP__

#include "mbed.h"
#include <cstdint>

/*=========================================================================
    SPI Config
-----------------------------------------------------------------------*/
#define DAC862_DEFAULT_SPI_MODE                      0          // MODE0 low CS clock & CPHA=0
#define DAC862_DEFAULT_SPI_BITS                      8          // 8 bit data
#define DAC862_DEFAULT_SPI_FREQ                      10000000   // 10MHz
/*=========================================================================*/


#define DAC8562_DONT_CARE                0x00

// base commands C2|C1|C0
#define DAC8562_WRITE_REGISTER	         0x00 		//Write to input register n
#define DAC8562_UPDATE	  		         0x01 		//Software LDAC, update DAC register n
#define DAC8562_WRITE_UPDATE_ALL         0x02    	//Write to input register n and update all DAC registers
#define DAC8562_WRITE_UPDATE             0x03 		//Write to input register n and update DAC register n
#define DAC8562_POWER	                 0x04 		//Set DAC power up or-down mode
#define	DAC8562_RESET	                 0x05 		//Software reset
#define DAC8562_LDAC_SET    		     0x06 		//Set LDAC registers
#define DAC8562_INT_REF 		         0x07 		//Enable or disable the internal reference

// address A2|A1|A0
#define DAC8562_CHANNEL_A_ADDRESS        0x00 		//DAC-A
#define DAC8562_CHANNEL_B_ADDRESS  	     0x01 		//DAC-B
#define DAC8562_GAIN_ADDRESS		     0x02 		//Gain Command Address
#define DAC8562_CHANNEL_A_B_ADDRESS	     0x07 		//DAC-A and DAC-B

// gain config DB1|DB0
#define DAC8562_GAIN_B2_A2               0x00		//DAC-B gain =2, DAC-A gain =2
#define DAC8562_GAIN_B2_A1               0x01		//DAC-B gain =2, DAC-A gain =1
#define DAC8562_GAIN_B1_A2               0x02		//DAC-B gain =1, DAC-A gain =2
#define DAC8562_GAIN_B1_A1               0x03		//DAC-B gain =1, DAC-A gain =1

// PowerUp config 
#define DAC8562_POWERUP_CHANNEL_A        0x0001		//Power up DAC-A
#define DAC8562_POWERUP_CHANNEL_B        0x0002		//Power up DAC-B
#define DAC8562_POWERUP_CHANNEL_A_B      0x0003		//Power up DAC-A and DAC-B

// PowerDown config 
#define DAC8562_POWERDWN_CH_A_1K         0x0011		// Power down DAC-A; 1 kΩ to GND
#define DAC8562_POWERDWN_CH_B_1K         0x0012		// Power down DAC-B; 1 kΩ to GND
#define DAC8562_POWERDWN_CH_A_B_1K       0x0013		// Power down DAC-A and DAC-B; 1 kΩ to GND
#define DAC8562_POWERDWN_CH_A_100K       0x0021		// Power down DAC-A; 100 kΩ to GND
#define DAC8562_POWERDWN_CH_B_100K       0x0022		// Power down DAC-B; 100 kΩ to GND
#define DAC8562_POWERDWN_CH_A_B_100K     0x0023		// Power down DAC-A and DAC-B; 100 kΩ to GND
#define DAC8562_POWERDWN_CH_A_HIZ        0x0031		// Power down DAC-A; Hi-Z
#define DAC8562_POWERDWN_CH_B_HIZ        0x0032		// Power down DAC-B; Hi-Z
#define DAC8562_POWERDWN_CH_A_B_HIZ      0x0033		// Power down DAC-A and DAC-B; Hi-Z

// Reset config 
#define DAC8562_RESET_CHANNELS           0x0000		// Reset Channels A and B and update all DACs
#define DAC8562_RESET_ALL                0x0001		// Reset all registers and update all DACs

// LDAC config 
#define DAC8562_LDAC_B1_A1               0x0000		// LDAC active for both channels
#define DAC8562_LDAC_B1_A0               0x0001		// LDAC active for channel B and inactive for channel A
#define DAC8562_LDAC_B0_A1               0x0002	    // LDAC active for channel A and inactive for channel B
#define DAC8562_LDAC_B0_A0               0x0003     // LDAC inactive for both channels

// Internal reference config
#define DAC8562_INT_REF_DISABLE          0x0000     // Disable Internal reference
#define DAC8562_INT_REF_ENABLE           0x0001     // Enable Internal reference

#define VREF                                2.5     // Define internal voltage reference 2.5V
#define DAC8562_NUMBER_OF_STEPS           65535

/**
 * @brief DAC8562 dac class
 */
class DAC8562 
{
public:

    /**
    * @brief This enum list all available channels configuration.
    */
    enum channel_t{
        CHANNEL_A,
        CHANNEL_B,
        CHANNEL_A_B
    };

    /**
    * @brief This enum list all available modes.
    */
    enum powerDown_t{
        _1KOHM,
        _100KOHM,
        HIGH_Z  
    };

    /**
    * DAC8562 class constructor.
    *
    * @param spi           pointer to spi interface
    * @param cs            pointer to digitalout chip select (slave select)
    */
	DAC8562(mbed::SPI *spi, mbed::DigitalOut *cs, int spi_freq = DAC862_DEFAULT_SPI_FREQ);

    /**
    * Write to register
    *
    * @param message           pointer to message (3 bytes)
    *
    * @return write status (int type). 0: length mismatch, 1: OK
    */
    int writeRegister(uint8_t* message);

    /**
    * init DAC - perform initialization configuration
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int init(void);

    /**
    * Set output voltage
    *
    * @param channel           channel to be updated
    * @param setVoltage        voltage to be set
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int setVoltage(channel_t channel, float setVoltage);

    /**
    * Set gain
    *
    * @param channel           channel to be updated
    * @param gain              set gain 2 or disable (boolean)
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int setGain(channel_t channel, bool gain);

    /**
    * Update DAC
    *
    * @param channel           channel to be updated
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int update(channel_t channel);

    /**
    * Reset Channels
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int reset(void);

    /**
    * Reset Channels and Registers
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int resetAll(void);

    /**
    * Enable output at a given channel
    *
    * @param channel           channel to be updated
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int powerUp(channel_t channel);

    /**
    * Entering powerDown mode at a given channel
    *
    * @param channel           channel to be updated
    * @param mode              power down mode
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int powerDown(channel_t channel, powerDown_t mode);

    /**
    * set LDAC status for both channels
    *
    * @param statusChA           channel A status (boolean)
    * @param statusChB           channel B status (boolean)
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int setLDAC(bool statusChA, bool statusChB);

    /**
    * set use of internal reference voltage
    *
    * @param isInternalReference   internal reference status (boolean 1:enable, 0:disable)
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int setInternalReference(bool isInternalReference);

    /**
    * Perform a test routine (ramping up DAC at 1ms rate)
    *
    * @return write status (int type). 0: length mismatch, 1: OK, <0: unexpected behaviour
    */
    int test(void);

protected:
    mbed::SPI  *_spi;
	mbed::DigitalOut *_nCS;

private:
    /**
    * Parse data into output buffer (3 bytes)
    *
    * @param command    8-bit command to be sent
    * @param address    8-bit register address
    * @param data       16-bit data to be sent
    *
    * @return pointer to 3-byte buffer
    */
    uint8_t* dataParsing(uint8_t command, uint8_t address, uint16_t data);

    /**
    * Calculate 16-bit data from float voltage value
    *
    * @warning gain and VREF are hardcoded inside this method
    *
    * @param voltage    voltage to generate 16-bit value
    *
    * @return 16-bit data
    */
    uint16_t voltageParsing(float voltage);

};

#endif
