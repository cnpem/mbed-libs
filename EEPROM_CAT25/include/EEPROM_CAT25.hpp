#ifndef EEPROM_CAT25_HPP_
#define EEPROM_CAT25_HPP_

#include "mbed.h"

/*! @class  EEPROM_CAT25

    Provides EEPROM functionalities for (all?) CAT25xxx family
 */
class EEPROM_CAT25 {
    public:
        /** @enum  device_t

            Enumeration of CAT25xxx supported devices
         */
        enum device_t {
            // CAT25M01,
            CAT25512,
            // CAT25256,
            // CAT25128,
            // CAT25640,
            // CAT25320,
            // CAT25160,
            // CAV25160,
            // CAT25080,
            // CAV25080,
            // CAT25040,
            // CAT25020,
            // CAT25010
        };

        /*! @param  spi         pointer to mbed::SPI object configured with
                                MOSI, MISO and SCK pins
            @param  cs          pointer to mbed::DigitalOut object configured
                                with CS pin
            @param  sck_freq    SCK frequency
            @param  device      CAT25xxx device
         */
        EEPROM_CAT25(mbed::SPI *spi, mbed::DigitalOut *cs, const int sck_freq,
            const EEPROM_CAT25::device_t device);

        /* Reads status register

           @return  status register byte
         */
        uint8_t get_status_reg();
        /*! Reads single byte

            @param  address address whose content will be read
            @param  ret     location which will hold the read byte
            @return true if correct usage of parameters, false otherwise

            NOTE:   'address' must be inside valid memory space and 'ret' mustn't be NULL
         */
        bool read_byte(const uint32_t address, uint8_t *ret);

        /*! Writes single byte

            @param  address address whose content will be written
            @param  byte    byte to be written
            @return true if correct usage of parameters, false otherwise

            NOTE:   'address' must be inside valid memory space
         */
        bool write_byte(const uint32_t address, const uint8_t byte);

        /*! Writes bytes to a page

            CAUTION: This method rolls over at the end of the EEPROM. That is,
                     it considers the page as a O-buffer.

            @param  address starting address
            @param  lenght  number of bytes to be written
            @param  buff    buffer holding bytes to be written
            @return true if correct usage of parameters, false otherwise

            NOTE:   'address' must be inside valid memory space, 'length'
                    mustn't be higher than page size and 'buff' mustn't be NULL
         */
        bool write_page(const uint32_t address, const size_t length,
            uint8_t *buff);

        /*! Reads block of memory

            CAUTION: This method rolls over at the end of the EEPROM. That is,
                     it considers the EEPROM as a O-buffer.

            @param  address starting address
            @param  lenght  number of bytes to be read
            @param  buff    buffer which will hold the read bytes
            @return true if correct usage of parameters, false otherwise

            NOTE:   'address' must be inside valid memory space, 'length'
                    mustn't be higher than capacity and 'buff' mustn't be NULL
         */
        bool read_block(const uint32_t address, const size_t length,
            uint8_t *buff);

        /*! Writes block of memory

            CAUTION: This method rolls over at the end of the EEPROM. That is,
                     it considers the EEPROM as a O-buffer.

            @param  address starting address
            @param  lenght  number of bytes to be written
            @param  buff    buffer holding bytes to be written
            @return true if correct usage of parameters, false otherwise

            NOTE:   'address' must be inside valid memory space, 'length'
                    mustn't be higher than capacity and 'buff' mustn't be NULL
         */
        bool write_block(const uint32_t address, const size_t length,
            uint8_t *buff);
    protected:
        mbed::DigitalOut        *_cs;
    private:
        mbed::SPI               *_spi;

        EEPROM_CAT25::device_t  _device;
        size_t                  _capacity;
        size_t                  _page_size;

        bool is_ready();
        /* This is virtual so one can reimplement the CS handling */
        virtual void chip_select(bool sel);
        void send_opcode(uint8_t opcode);
        void send_address(const uint32_t address);
};

#endif  /* EEPROM_CAT25_HPP_ */
