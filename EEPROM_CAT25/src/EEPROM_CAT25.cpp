#include "EEPROM_CAT25.hpp"

// #define EEPROM_CAT25_CAPACITY_CAT25M01	0x20000
#define EEPROM_CAT25_CAPACITY_CAT25512	0x10000
// #define EEPROM_CAT25_CAPACITY_CAT25256	0x8000
// #define EEPROM_CAT25_CAPACITY_CAT25128	0x4000
// #define EEPROM_CAT25_CAPACITY_CAT25640	0x2000
// #define EEPROM_CAT25_CAPACITY_CAT25320	0x1000
// #define EEPROM_CAT25_CAPACITY_CAT25160	0x800
// #define EEPROM_CAT25_CAPACITY_CAV25160	0x800
// #define EEPROM_CAT25_CAPACITY_CAT25080	0x400
// #define EEPROM_CAT25_CAPACITY_CAV25080	0x400
// #define EEPROM_CAT25_CAPACITY_CAT25040	0x200
// #define EEPROM_CAT25_CAPACITY_CAT25020	0x100
// #define EEPROM_CAT25_CAPACITY_CAT25010	0x80

// #define EEPROM_CAT25_PAGE_SIZE_CAT25M01	256
#define EEPROM_CAT25_PAGE_SIZE_CAT25512 128
// #define EEPROM_CAT25_PAGE_SIZE_CAT25256	64
// #define EEPROM_CAT25_PAGE_SIZE_CAT25128	64
// #define EEPROM_CAT25_PAGE_SIZE_CAT25640	64
// #define EEPROM_CAT25_PAGE_SIZE_CAT25320	32
// #define EEPROM_CAT25_PAGE_SIZE_CAT25160	32
// #define EEPROM_CAT25_PAGE_SIZE_CAV25160	32
// #define EEPROM_CAT25_PAGE_SIZE_CAT25080	32
// #define EEPROM_CAT25_PAGE_SIZE_CAV25080	32
// #define EEPROM_CAT25_PAGE_SIZE_CAT25040	16
// #define EEPROM_CAT25_PAGE_SIZE_CAT25020	16
// #define EEPROM_CAT25_PAGE_SIZE_CAT25010	16

// Commands supported by all chips
#define EEPROM_CAT25_COMMAND_RDSR		0x05
// #define EEPROM_CAT25_COMMAND_WRSR		0x01
#define EEPROM_CAT25_COMMAND_WREN		0x06
// #define EEPROM_CAT25_COMMAND_WRDI		0x04
#define EEPROM_CAT25_COMMAND_READ		0x03
#define EEPROM_CAT25_COMMAND_WRITE		0x02

#define EEPROM_CAT25_DUMMY_BYTE			0xFF

// RDY - Ready (inverse logic)
#define EEPROM_CAT25_RDY_POS			0
#define EEPROM_CAT25_RDY_MASK			(0x1ul << EEPROM_CAT25_RDY_POS)
#define EEPROM_CAT25_RDY(status_reg)    ((status_reg) & EEPROM_CAT25_RDY_MASK)
#define EEPROM_CAT25_RDY_READY			(0x0ul << EEPROM_CAT25_RDY_POS)
#define EEPROM_CAT25_RDY_BUSY			(0x1ul << EEPROM_CAT25_RDY_POS)

#define EEPROM_CAT25512_DEFAULT_MODE    0

EEPROM_CAT25::EEPROM_CAT25(mbed::SPI *spi, mbed::DigitalOut *cs,
    const int sck_freq, const EEPROM_CAT25::device_t device) {
        switch(device) {
            // case CAT25M01: _capacity = EEPROM_CAT25_CAPACITY_CAT25M01; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25M01; break;
            case CAT25512:
                _capacity   =   EEPROM_CAT25_CAPACITY_CAT25512;
                _page_size  =   EEPROM_CAT25_PAGE_SIZE_CAT25512;
                break;
            // case CAT25256: _capacity = EEPROM_CAT25_CAPACITY_CAT25256; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25256; break;
            // case CAT25128: _capacity = EEPROM_CAT25_CAPACITY_CAT25128; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25128; break;
            // case CAT25640: _capacity = EEPROM_CAT25_CAPACITY_CAT25640; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25640; break;
            // case CAT25320: _capacity = EEPROM_CAT25_CAPACITY_CAT25320; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25320; break;
            // case CAT25160: _capacity = EEPROM_CAT25_CAPACITY_CAT25160; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25160; break;
            // case CAV25160: _capacity = EEPROM_CAT25_CAPACITY_CAV25160; _page_size = EEPROM_CAT25_PAGE_SIZE_CAV25160; break;
            // case CAT25080: _capacity = EEPROM_CAT25_CAPACITY_CAT25080; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25080; break;
            // case CAV25080: _capacity = EEPROM_CAT25_CAPACITY_CAV25080; _page_size = EEPROM_CAT25_PAGE_SIZE_CAV25080; break;
            // case CAT25040: _capacity = EEPROM_CAT25_CAPACITY_CAT25040; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25040; break;
            // case CAT25020: _capacity = EEPROM_CAT25_CAPACITY_CAT25020; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25020; break;
            // case CAT25010: _capacity = EEPROM_CAT25_CAPACITY_CAT25010; _page_size = EEPROM_CAT25_PAGE_SIZE_CAT25010; break;
        }

        _spi = spi;
        _spi->format(8, EEPROM_CAT25512_DEFAULT_MODE);
        _spi->frequency(sck_freq);

        _cs = cs;
        this->chip_select(false);

        _device = device;
}

uint8_t EEPROM_CAT25::get_status_reg() {
    uint8_t ret;

    this->chip_select(true);
    ret = _spi->write(EEPROM_CAT25_COMMAND_RDSR);
    ret = _spi->write(EEPROM_CAT25_DUMMY_BYTE);
    this->chip_select(false);

    return ret;
}

bool EEPROM_CAT25::is_ready() {
    bool status;

    if(EEPROM_CAT25_RDY(this->get_status_reg()) == EEPROM_CAT25_RDY_BUSY) {
        status = false;
    } else {
        status = true;
    }

    return status;
}

bool EEPROM_CAT25::read_byte(const uint32_t address, uint8_t *ret) {
    bool status;

    if(address >= _capacity || ret == nullptr) {
        status = false;
    } else {
        while(!this->is_ready()) {
            rtos::ThisThread::sleep_for(1ms);
        }

        this->chip_select(true);
        this->send_opcode(EEPROM_CAT25_COMMAND_READ);
        this->send_address(address);
        *ret = _spi->write(EEPROM_CAT25_DUMMY_BYTE);
        this->chip_select(false);

        status = true;
    }

    return status;
}

bool EEPROM_CAT25::write_byte(const uint32_t address, const uint8_t byte) {
    bool status;

    if(address >= _capacity) {
        status = false;
    } else {
       while(!this->is_ready()) {
            rtos::ThisThread::sleep_for(1ms);
        }

        this->chip_select(true);
        _spi->write(EEPROM_CAT25_COMMAND_WREN);
        this->chip_select(false);

        rtos::ThisThread::sleep_for(1ms);   /* t_{CS} */

        this->chip_select(true);
        this->send_opcode(EEPROM_CAT25_COMMAND_WRITE);
        this->send_address(address);
        _spi->write(byte);
        this->chip_select(false);

        status = true;
    }

    return status;
}

bool EEPROM_CAT25::write_page(const uint32_t address, const size_t length,
    uint8_t *buff) {
        bool status;

        if(address >= _capacity || length > _page_size || buff == nullptr) {
            status = false;
        } else {
            while(!this->is_ready()) {
                rtos::ThisThread::sleep_for(1ms);
            }

            this->chip_select(true);
            _spi->write(EEPROM_CAT25_COMMAND_WREN);
            this->chip_select(false);

            rtos::ThisThread::sleep_for(1ms);   /* t_{CS} */

            this->chip_select(true);
            this->send_opcode(EEPROM_CAT25_COMMAND_WRITE);
            this->send_address(address);
            for(size_t i = 0; i < length; i++) {
                _spi->write(buff[i]);
            }
            this->chip_select(false);

            status = true;
        }

        return status;
    }

bool EEPROM_CAT25::read_block(const uint32_t address, const size_t length,
    uint8_t *buff) {
        bool status;

        if(address >= _capacity || buff == nullptr) {
            status = false;
        } else {
            size_t count = 0;
            uint32_t curr_address = address;

            while(count < length) {
                status = this->read_byte(curr_address, &buff[count]);
                assert(status == true);
                /* Enabling rollover */
                curr_address = ++curr_address % _capacity;
                ++count;
            }
        }

        return status;
    }

bool EEPROM_CAT25::write_block(const uint32_t address, const size_t length,
    uint8_t *buff) {
        bool status;

        if(address >= _capacity || buff == nullptr) {
            status = false;
        } else {
            size_t count = 0;
            uint32_t curr_address = address;

            while(count < length) {
                size_t aux;
                /* Calculates the number of bytes until page rollover */
                aux = _page_size - (curr_address % _page_size);
                /* Checks if all of these bytes are needed */
                if(aux > length - count) {
                    aux = length - count;
                }
                status = this->write_page(curr_address, aux, &buff[count]);
                assert(status == true);
                /* Enabling rollover */
                curr_address = (curr_address + aux) % _capacity;
                count += aux;
            }
        }

        return status;
    }

void EEPROM_CAT25::chip_select(bool sel) {
    /* CS uses inverse logic */
    if(sel) {
        _cs->write(0);
    } else {
        _cs->write(1);
    }
}
void EEPROM_CAT25::send_opcode(uint8_t opcode) {
    // if(_device == CAT25040 /*&& address >= 0x100*/) {
    //     if(opcode == EEPROM_CAT25_COMMAND_READ) {
    //     opcode = EEPROM_CAT25_COMMAND_READ_A8_HIGH;
    //     } else if(opcode == EEPROM_CAT25_COMMAND_WRITE) {
    //     opcode = EEPROM_CAT25_COMMAND_WRITE_A8_HIGH;
    //     }
    // }

    _spi->write(opcode);
}

void EEPROM_CAT25::send_address(const uint32_t address) {
    /* 3-byte addressing */
    if(_capacity > 0x10000) {
        /* Sends byte 16 - 23 */
        _spi->write((uint8_t)((address >> 16) & 0xFF));
    }

    /* 2 and 3-byte addressing */
    if((_capacity > 0x100) /*&& (_device != CAT25040)*/) {
        /* Sends byte 8 - 15 */
        _spi->write((uint8_t)((address >> 8) & 0xFF));
    }

    /* 1, 2 and 3-byte addressing */
    /* Sends byte 0 - 7 */
    _spi->write((uint8_t)(address & 0xFF));
}
