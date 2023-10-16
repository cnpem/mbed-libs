/**
 *    @file     ADS1115.hpp
 *    @author   Roman Spirin (roman.spirin@lnls.br)
 *    @author   Mauricio Donatti (mauricio.donatti@lnls.br)
 *
 *    @brief This header file contains all required definitions to use ADS1115 adc.
 *
 *    @details 
 *      Header file to support ADS1115 16-bit analog-to-digital converter. 
 *      Based on port to mbed by Arve Seljebu - arve0.github.io
 *      Based on Adafruit Industries library
 *
 *    @date 2023
 *
 *    @copyright Copyright (C) 2023 CNPEM (cnpem.br)
 */

#ifndef ADS1115_H
#define ADS1115_H
 
#include "mbed.h"
 
/*=========================================================================
    I2C ADDRESS/BITS
    -----------------------------------------------------------------------*/
    #define ADS1115_DEFAULT_ADDRESS_ADDR_GND  (0x48)    // 0100 1000 (ADDR = GND)
    #define ADS1115_DEFAULT_ADDRESS_ADDR_VCC  (0x49)    // 0100 1001 (ADDR = VCC)
    #define ADS1115_GENERAL_ADDRESS           (0x00)

    #define ADS1115_DEFAULT_I2C_FREQUENCY     400000  
/*=========================================================================*/
 
/*=========================================================================
    POINTER REGISTER
    -----------------------------------------------------------------------*/
    #define ADS1115_REG_POINTER_MASK        (0x03)
    #define ADS1115_REG_POINTER_CONVERT     (0x00)
    #define ADS1115_REG_POINTER_CONFIG      (0x01)
    #define ADS1115_REG_POINTER_LOWTHRESH   (0x02)
    #define ADS1115_REG_POINTER_HITHRESH    (0x03)
/*=========================================================================*/
 
/*=========================================================================
    CONFIG REGISTER
    -----------------------------------------------------------------------*/
    #define ADS1115_REG_CONFIG_OS_MASK      (0x8000)
    #define ADS1115_REG_CONFIG_OS_SINGLE    (0x8000)  // Write: Set to start a single-conversion
    #define ADS1115_REG_CONFIG_OS_BUSY      (0x0000)  // Read: Bit = 0 when conversion is in progress
    #define ADS1115_REG_CONFIG_OS_NOTBUSY   (0x8000)  // Read: Bit = 1 when device is not performing a conversion
 
 
    #define ADS1115_REG_CONFIG_MODE_MASK    (0x0100)
    #define ADS1115_REG_CONFIG_MODE_CONTIN  (0x0000)  // Continuous conversion mode
    #define ADS1115_REG_CONFIG_MODE_SINGLE  (0x0100)  // Power-down single-shot mode (default)
 
    #define ADS1115_REG_CONFIG_CMODE_MASK   (0x0010)
    #define ADS1115_REG_CONFIG_CMODE_TRAD   (0x0000)  // Traditional comparator with hysteresis (default)
    #define ADS1115_REG_CONFIG_CMODE_WINDOW (0x0010)  // Window comparator
 
    #define ADS1115_REG_CONFIG_CPOL_MASK    (0x0008)
    #define ADS1115_REG_CONFIG_CPOL_ACTVLOW (0x0000)  // ALERT/RDY pin is low when active (default)
    #define ADS1115_REG_CONFIG_CPOL_ACTVHI  (0x0008)  // ALERT/RDY pin is high when active
 
    #define ADS1115_REG_CONFIG_CLAT_MASK    (0x0004)  // Determines if ALERT/RDY pin latches once asserted
    #define ADS1115_REG_CONFIG_CLAT_NONLAT  (0x0000)  // Non-latching comparator (default)
    #define ADS1115_REG_CONFIG_CLAT_LATCH   (0x0004)  // Latching comparator
 
    #define ADS1115_REG_CONFIG_CQUE_MASK    (0x0003)
    #define ADS1115_REG_CONFIG_CQUE_1CONV   (0x0000)  // Assert ALERT/RDY after one conversions
    #define ADS1115_REG_CONFIG_CQUE_2CONV   (0x0001)  // Assert ALERT/RDY after two conversions
    #define ADS1115_REG_CONFIG_CQUE_4CONV   (0x0002)  // Assert ALERT/RDY after four conversions
    #define ADS1115_REG_CONFIG_CQUE_NONE    (0x0003)  // Disable the comparator and put ALERT/RDY in high state (default)
/*=========================================================================*/

/*=========================================================================
    GENERAL COMMANDS
    -----------------------------------------------------------------------*/
    #define ADS1115_COMMAND_RESET 0x06
/*=========================================================================*/



/**
 * @brief This union formats 8-bit data in 16-bit data.
 */
typedef union {
  uint16_t data16;
  char data8[2];
} data_union;

/**
 * @brief Enumeration for available input multiplexer configurations.
 */
typedef enum
{
    chan_0_1        = 0x0000, /**<  Differential P = AIN0, N = AIN1 (default) */
    chan_0_3        = 0x1000, /**<  Differential P = AIN0, N = AIN3 */
    chan_1_3        = 0x2000, /**<  Differential P = AIN1, N = AIN3 */
    chan_2_3        = 0x3000, /**<  Differential P = AIN2, N = AIN3 */
    chan_0          = 0x4000, /**<  Single-ended AIN0 */
    chan_1          = 0x5000, /**<  Single-ended AIN1 */
    chan_2          = 0x6000, /**<  Single-ended AIN2 */
    chan_3          = 0x7000  /**<  Single-ended AIN3 */
} chan_t;
 

/**
 * @brief Enumeration for available input PGA configurations.
 *
 * @details
 * The +/-6.144V and +/-4.096V settings express the full-scale range of the ADC scaling.
 * In no event should more than VDD + 0.3V be applied to this device
 */
typedef enum
{ 
    VR_p_m_6_144V = 0, /**< +/-6.144V range = Gain 2/3     1-bit = 0.1875mV */
    VR_p_m_4_096V,     /**< +/-4.096V range = Gain 1       1-bit = 0.125mV */
    VR_p_m_2_048V,     /**< +/-2.048V range = Gain 2       1-bit = 0.0625mV */
    VR_p_m_1_024V,     /**< +/-1.024V range = Gain 4       1-bit = 0.03125mV */
    VR_p_m_0_512V,     /**< +/-0.512V range = Gain 8       1-bit = 0.015625mV */
    VR_p_m_0_256V      /**< +/-0.256V range = Gain 16      1-bit = 0.0078125mV */
} adsVR_t; /**< VR: Voltage Range */

/**
 * @brief Multiplier array to recover mV value for each selected Voltage Range.
 */
const uint16_t ADS1115_VR_MULTIPLIER_MV[VR_p_m_0_256V+1] = 
{   
    6144,
    4096,
    2048,
    1024,
    512,
    256
};

/**
 * @brief Enumeration for available datarate configurations.
 */
typedef enum
{
    ADS1115_DR_8SPS     = 0, /**<    8 SPS */
    ADS1115_DR_16SPS,        /**<   16 SPS */
    ADS1115_DR_32SPS,        /**<   32 SPS */
    ADS1115_DR_64SPS,        /**<   64 SPS */
    ADS1115_DR_128SPS,       /**<  128 SPS */
    ADS1115_DR_250SPS,       /**<  250 SPS */
    ADS1115_DR_475SPS,       /**<  475 SPS */
    ADS1115_DR_860SPS        /**<  860 SPS */
} adsDR_t; /**< DR: Data Rate */

/**
 * @brief Array with milliseconds delay for each sample rate.
 */
const uint32_t ADS1115_DR_DELAY_MS[ADS1115_DR_860SPS+1] =
{
   (1000/8+1),
   (1000/16+1),
   (1000/32+1),
   (1000/64+1),
   (1000/128+1),
   (1000/250+1),
   (1000/475+1),
   (1000/860+1)
};

/**
* @brief Create conversion type enum
*/
typedef enum{
    SINGLE_ENDED = 0,
    DIFFERENTIAL,
}conversion_type;

/**
 * @brief ADS1115 adc class
 */
class ADS1115
{
    protected:
        I2C*         m_i2c;                 /**<  i2c interface pointer */
        uint8_t      m_i2cAddress;          /**<  i2c device address */
        int          m_i2c_freq;            /**<  i2c frequency */
        
        adsDR_t      m_dataRate;            /**<  adc configured datarate */
        uint16_t     m_conversionDelay;     /**<  convertion delay to datarate */
        
        chan_t       m_channel;             /**<  mux input configuration */
        adsVR_t      m_voltageRange;        /**<  configured voltage range */
        
        data_union   data;                  /**<  union to store and convert 8-bit to 16-bit data */

        conversion_type conv_mode;
   
    public:



        /**
         * ADS1115 class constructor.
         *
         * @param i2c           pointer to i2c interface
         * @param i2cAddress    8-bit i2c device address (optional, default ADS1115_DEFAULT_ADDRESS_ADDR_GND)
         * @param i2c_freq      i2c frequency (optional, default ADS1115_DEFAULT_I2C_FREQUENCY)
         */
        ADS1115(I2C* i2c, uint8_t i2cAddress = ADS1115_DEFAULT_ADDRESS_ADDR_GND, int i2c_freq = ADS1115_DEFAULT_I2C_FREQUENCY, conversion_type conv_mode = SINGLE_ENDED);
        
        /**
         * Trigger convertion, waits convertion time, read adc and returns 16-bit raw data.
         *
         * @param chan              Input mux configuration
         * @param voltageRange      Voltage range configuration
         * @param dataRate          Data rate (sampling rate) configuration
         * @param ack               Pointer (int type) to store i2c acknowledge (optional). 0: NACK, 1: ACK OK, 2: timeout
         *               
         * @return 16-bit raw data
         */
        uint16_t  readADC(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int* ack = NULL);

        /**
         * Trigger convertion, waits convertion time, read adc and returns voltage value as float.
         *
         * @param chan              Input mux configuration
         * @param voltageRange      Voltage range configuration
         * @param dataRate          Data rate (sampling rate) configuration
         * @param ack               Pointer (int type) to store i2c acknowledge (optional). 0: NACK, 1: ACK OK, 2: timeout
         *               
         * @return voltage data (float type)
         */
        float     readADC_V(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int* ack = NULL);

        /**
         * Read finished convertion (must be checked externally by reading adc ready pin).
         *
         * @param ack  Pointer (int type) to store i2c acknowledge (optional). 0: NACK, 1: ACK OK, 2: timeout
         *               
         * @return voltage data (float type)
         */
        float     readADC_V_rdy(int* ack = NULL); //, conversion_type conv_mode=SINGLE_ENDED);

        /**
         * Start Comparator with single-ended inputs.
         *
         * @warning Not Tested
         *
         * @param chan              Input mux configuration
         * @param voltageRange      Voltage range configuration
         * @param dataRate          Data rate (sampling rate) configuration
         * @param threshold         Threshold to be compared
         *               
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int       startComparator_SingleEnded(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate, int16_t threshold);

        /**
         * Read adc, gets last result and returns 16-bit raw data.
         *
         * @param ack     Pointer (int type) to store i2c acknowledge (optional). 0: NACK, 1: ACK OK, 2: timeout
         *               
         * @return 16-bit raw data
         */
        uint16_t  getLastConversion(int* ack = NULL);

        /**
         * Reset ADC to power-on condition
         *
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int       generalReset(void);

        /**
         * Configure ADC to use ready pin to signalize end of convertion.
         *
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int       configureReadyPin(void);

        /**
         * Start ADC at Continuous Mode
         *
         * @warning Input mux will remain at the same configuration for each conversion
         *          This is an ADS1115 limitation
         *
         * @param chan              Input mux configuration
         * @param voltageRange      Voltage range configuration
         * @param dataRate          Data rate (sampling rate) configuration
         *               
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int       startContinuous(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate);

        /**
         * Trigger a single convertion
         *
         * @param chan              Input mux configuration
         * @param voltageRange      Voltage range configuration
         * @param dataRate          Data rate (sampling rate) configuration
         *               
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int       startSingle(chan_t chan, adsVR_t voltageRange, adsDR_t dataRate);
        
        /**
         * Get current channel input mux configuration
         *
         * @return channel configuration (enum chan_t type)
         */
        chan_t    getCurrentChannel(void);

        /**
         * Get status register
         *
         * @param ack  Pointer (int type) to store i2c acknowledge (optional). 0: NACK, 1: ACK OK, 2: timeout
         *
         * @return status register value
         */
        uint16_t  getStatus(int* ack = NULL);

        /**
         * Get current multiplier (in mV).
         * The raw data multiplied to this value results the measured output voltage (in mV)
         *
         * @return multiplier in mV (milivolts)
         */
        uint16_t  getMultiplier_mV(void);
 
    private:
        int _ack; /**<  i2c transactions acknowledge reply */

        /**
         * Read a 16-bit data register from ADC.
         *
         * @param i2cAddress        8-bit i2c device address (optional, default ADS1115_DEFAULT_ADDRESS_ADDR_GND)
         * @param reg               register address
         * @param register_data     pointer to 16-bit variable to store register data
         *
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int  readRegister(uint8_t i2cAddress, uint8_t reg, uint16_t* register_data);

        /**
         * Write 16-bit data into an ADC register.
         *
         * @param i2cAddress        8-bit i2c device address (optional, default ADS1115_DEFAULT_ADDRESS_ADDR_GND)
         * @param reg               register address
         * @param value             16-bit variable to be loaded to ADC register register data
         *
         * @return i2c acknowledge (int type). 0: NACK, 1: ACK OK, 2: timeout
         */
        int  writeRegister(uint8_t i2cAddress, uint8_t reg, uint16_t value);
        
};
 
#endif