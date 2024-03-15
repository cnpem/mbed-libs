/*!
 ** @file ADS125H02.cpp
 **
 ** @copyright Copyright (C) 2019 Texas Instruments Incorporated - http://www.ti.com/
 **
 **  Redistribution and use in source and binary forms, with or without
 **  modification, are permitted provided that the following conditions
 **  are met:
 **
 **    Redistributions of source code must retain the above copyright
 **    notice, this list of conditions and the following disclaimer.
 **
 **    Redistributions in binary form must reproduce the above copyright
 **    notice, this list of conditions and the following disclaimer in the
 **    documentation and/or other materials provided with the
 **    distribution.
 **
 **    Neither the name of Texas Instruments Incorporated nor the names of
 **    its contributors may be used to endorse or promote products derived
 **    from this software without specific prior written permission.
 **
 **  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 **  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 **  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 **  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 **  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 **  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 **  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 **  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 **  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 **  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 **  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 **
 */

#include <assert.h>
#include <cstdio>

#include "ADS125H02.h"
#include "ADS125H02_TI.h"

#define SPI_BITS        8
#define SPI_MODE        1

#define DEFAULT_INPUT   ADS125H02::MUX_AIN0_AINCOM
#define DEFAULT_GAIN    ADS125H02::GAIN_1
#define DEFAULT_DR      ADS125H02::DR_2400_SPS
#define DEFAULT_MODE    ADS125H02::SINGLE_ENDED

#define DONT_CARE       ((uint8_t) 0x00)

#define T_D_CSSC        50  /* ns */
#define T_D_SCCS        50  /* ns */
#define T_C_CS          0.0000001   /* ~97 ns */
#define T_W_RSTL        400 /* ns */
#define T_W_STL         400 /* ns */
#define T_W_STH         400 /* ns */

#define TIMEOUT         5s

static rtos::Semaphore sync(1);

// CONSTRUCTOR
// #############################################################################
ADS125H02::ADS125H02(ADS125H02::pins_t pins,
    mbed::CircularBuffer<int32_t, ADS125H02_BUFF_SIZE> *buff,
    rtos::Semaphore *batches, rtos::Semaphore *end) {

    _spi    =   new mbed::SPI(pins.MOSI, pins.MISO, pins.SCLK);
    _nDRDY  =   new mbed::InterruptIn(pins.nDRDY);
    _nCS1   =   new mbed::DigitalOut(pins.nCS1, HIGH);
    _nCS2   =   new mbed::DigitalOut(pins.nCS2, HIGH);
    _START  =   new mbed::DigitalOut(pins.START, LOW);
    _nRESET =   new mbed::DigitalOut(pins.nRESET, HIGH);

    _buff       =   buff;
    _batches    =   batches;
    _end        =   end;
    _timeout    =   new mbed::Timeout();

    _lock   =   new rtos::Semaphore(1);

    _new_conv   =   new rtos::Semaphore(0);
    _new_batch  =   new rtos::Semaphore(0);
    _switch_inp =   new rtos::Semaphore(0);
    _thread     =   new rtos::Thread(osPriorityRealtime, 1024);
    _thread->start(callback(this, &ADS125H02::task));

    // SPI configuration
    _spi->format(SPI_BITS, SPI_MODE);
    _spi->frequency(1/T_C_CS);  /* 1/(t_{S(CS)}) */

    /* (OPTIONAL) Provide additional delay time for power supply settling */
    // ThisThread::sleep_for(50ms);

    /* (REQUIRED) Set nRESET pin high for ADC operation */
    _nRESET->write(HIGH);
    // ThisThread::sleep_for(1ms);
    wait_ns(T_W_RSTL);   /* t_{w(RSTL)}, prob. unnecessary */

    /* (OPTIONAL) Start ADC conversions with HW pin control.
     * NOTE: Using the HW pin control here to monitor the nDRDY falling edge.
     */
    // _START->write(HIGH);
    // ThisThread::sleep_for(1ms);
    // wait_ns(T_W_STH);   /* t_{w(STH)} */

    /* (OPTIONAL) Toggle nRESET pin to assure default register settings. */
    /* NOTE: This also ensures that the device registers are unlocked.   */
    _nRESET->write(LOW);
    wait_ns(T_W_RSTL);   /* t_{w(RSTL)} */
    _nRESET->write(HIGH);
    wait_ns(T_W_RSTL);   /* t_{w(RSTL)}, prob. unnecessary */

    // Checks if Device ID is correct
    assert((this->read_single_reg(REG_ADDR_ID) & ID_DEV_ID_MASK) == ID_DEV_ADS125H02);

    /* (REQUIRED) NO SPI COMMANDS ARE ALLOWED PRIOR TO nDRDY RISING EDGE!
     * In case the MCU cannot monitor the nDRDY rising edge during startup,
     * for example if the MCU is performing other startup tasks at this time,
     * use the nDRDY falling edge as the indicator that the device is ready
     * for communication as is done here.
     *
     * Alternatively, insert a 100 ms delay here if nDRDY pin is not monitored.
     * NOTE: Default data rate is 20 SPS => 50 ms conversion period.
     */
    while(_nDRDY->read() != HIGH) {}
    // ThisThread::sleep_for(100ms);

    /* (OPTIONAL) Configure initial device register settings here */
    // uint8_t initRegisterMap[NUM_REGISTERS];
    // initRegisterMap[REG_ADDR_ID]            =   0x00;           /* NOTE: This a read-only register */
    // initRegisterMap[REG_ADDR_STATUS0]       =   STATUS0_CLEAR;  /* NOTE: This a non-default setting */
    // initRegisterMap[REG_ADDR_MODE0]         =   MODE0_DEFAULT;
    // initRegisterMap[REG_ADDR_MODE1]         =   MODE1_DEFAULT;
    // initRegisterMap[REG_ADDR_MODE2]         =   MODE2_DEFAULT;
    // initRegisterMap[REG_ADDR_MODE3]         =   MODE3_DEFAULT;
    // initRegisterMap[REG_ADDR_REF]           =   REF_REFENB_MASK;  //Internal reference;
    // initRegisterMap[REG_ADDR_OFCAL0]        =   OFCAL0_DEFAULT;
    // initRegisterMap[REG_ADDR_OFCAL1]        =   OFCAL1_DEFAULT;
    // initRegisterMap[REG_ADDR_OFCAL2]        =   OFCAL2_DEFAULT;
    // initRegisterMap[REG_ADDR_FSCAL0]        =   FSCAL0_DEFAULT;
    // initRegisterMap[REG_ADDR_FSCAL1]        =   FSCAL1_DEFAULT;
    // initRegisterMap[REG_ADDR_FSCAL2]        =   FSCAL2_DEFAULT;
    // initRegisterMap[REG_ADDR_IMUX]          =   IMUX_DEFAULT;
    // initRegisterMap[REG_ADDR_IMAG]          =   IMAG_DEFAULT;
    // initRegisterMap[REG_ADDR_RESERVED]      =   RESERVED_DEFAULT;
    // initRegisterMap[REG_ADDR_MODE4]         =   MODE4_DEFAULT;
    // initRegisterMap[REG_ADDR_STATUS1]       =   STATUS1_CLEAR;  /* NOTE: This a non-default setting */
    // initRegisterMap[REG_ADDR_STATUS2]       =   STATUS2_CLEAR;  /* NOTE: This a non-default setting */

    /* (OPTIONAL) Write to all registers */
    // this->write_multiple_regs(REG_ADDR_ID, NUM_REGISTERS, initRegisterMap);

    /* (OPTIONAL) Read back all registers */
    // this->read_multiple_regs(REG_ADDR_ID, NUM_REGISTERS, NULL);

    /* (OPTIONAL) Check STATUS register for faults */
    // assert(this->read_single_reg(REG_ADDR_STATUS0) == ?);

    /* Sets REFP0 and REFN0 as voltage references */
    uint8_t conf = REF_DEFAULT & ~(REF_RMUXP_MASK | REF_RMUXN_MASK);
    conf |= (REF_RMUXP_REFP0 | REF_RMUXN_REFN0);
    this->write_single_reg(REG_ADDR_REF, conf);

    /* Configures SINC4 as the digital filter */
    conf = MODE0_DEFAULT & ~(MODE0_FILTER_MASK);
    conf |= MODE0_SINC4;
    this->write_single_reg(REG_ADDR_MODE0, conf);

    _nDRDY->disable_irq();
    _nDRDY->fall(callback(this, &ADS125H02::new_conv_isr));

    this->set_input(DEFAULT_INPUT);
    this->set_gain(DEFAULT_GAIN);
    this->set_data_rate(DEFAULT_DR);
    this->set_reading_mode(DEFAULT_MODE);
    this->set_samples(0);
}
// #############################################################################

// DESTRUCTOR
// #############################################################################
ADS125H02::~ADS125H02() {
    delete _spi;
    delete _nDRDY;
    delete _nCS1;
    delete _nCS2;
    delete _START;
    delete _nRESET;
    delete _timeout;
    delete _lock;
    delete _new_conv;
    delete _new_batch;
    delete _switch_inp;
    delete _thread;
}
// #############################################################################

// PUBLIC METHODS
// #############################################################################
bool ADS125H02::read() {//rtos::Semaphore *batches) {
    bool ret = true;

    if(_reading_mode == ADS125H02::MULTIPLEXED) {
        ret &= this->set_input(ADS125H02::MUX_AIN0_AINCOM);
    }

    if(ret) {
        ret &= _lock->try_acquire();
        if(ret) {
            // _batches = batches;
            _counter = 0;
            _nDRDY->enable_irq();
            _START->write(HIGH);
            wait_ns(T_W_STH);   /* t_{w(STH)} */
        }
    }

    return ret;
}

bool ADS125H02::stop() {
    bool ret = false;

    if(_lock->try_acquire() == false) {
        _nDRDY->disable_irq();
        _START->write(LOW);
        wait_ns(T_W_STL);   /* t_{w(STL)} */
        ret = true;

        _lock->release();
    }

    return ret;
}

bool ADS125H02::auto_offs_cal(ADS125H02::input_t inp, ADS125H02::gain_t gain,
    ADS125H02::data_rate_t dr, int32_t *offset) {
    bool ret = true;

    ret &= this->set_input(inp);
    ret &= this->set_gain(gain);
    ret &= this->set_data_rate(dr);

    if(ret) {
        ret &= _lock->try_acquire();
        if(ret) {
            uint8_t tx_buff[4], rx_buff[4];
            uint8_t data[3];

            _START->write(HIGH);

            /* Build TX array */
            tx_buff[0] = OPCODE_OFSCAL;
            tx_buff[1] = DONT_CARE;
            tx_buff[2] = this->compute_crc(tx_buff, 2);    /* Compute CRC-2 */
            tx_buff[3] = 0x00;

            /* SPI send & receive */
            /* Select which /CSx pin to set low */
            _nCS1->write(LOW);
            wait_ns(T_D_CSSC);  /* t_{d(CSSC)}  */
            _spi->write((const char *)tx_buff, 4, (char *)rx_buff, 4);

            _nCS1->write(HIGH);
            wait_ns(T_D_SCCS);  /* t_{d(SCCS)}  */

            /// TODO: CRC bytes from OFSCAL response are ignored

            while(_nDRDY->read() != LOW) {}

            if(!offset) {
                this->read_multiple_regs(REG_ADDR_OFCAL0, 3, data);
                *offset =   (((data[2] & 0x80)? 0xFF : 0x00) << 24) |
                            (data[2] << 16)                          |
                            (data[1] << 8)                           |
                            (data[0]);
            }

            _lock->release();
        }
    }

    return ret;
}

bool ADS125H02::set_input(ADS125H02::input_t inp) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        uint8_t config;

        config = this->read_single_reg(REG_ADDR_MODE4) & ~MODE4_MUX_MASK;
        config |= inp;
        this->write_single_reg(REG_ADDR_MODE4, config);

        _input = inp;
        ret = true;

        _lock->release();
    }

    return ret;
}

bool ADS125H02::get_input(ADS125H02::input_t *inp) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        *inp = _input;
        ret = true;

        _lock->release();
    }

    return ret;
}

bool ADS125H02::set_gain(ADS125H02::gain_t gain) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        uint8_t config;

        config = this->read_single_reg(REG_ADDR_MODE4) & ~MODE4_GAIN_MASK;
        config |= gain;
        this->write_single_reg(REG_ADDR_MODE4, config);

        _gain = gain;
        ret = true;

        _lock->release();
    }

    return ret;
}

ADS125H02::gain_t ADS125H02::get_gain() {
    return _gain;
}

bool ADS125H02::set_data_rate(ADS125H02::data_rate_t dr) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        uint8_t config;

        config = this->read_single_reg(REG_ADDR_MODE0) & ~MODE0_DR_MASK;
        config |= dr;
        this->write_single_reg(REG_ADDR_MODE0, config);

        _data_rate = dr;
        ret = true;

        _lock->release();
    }

    return ret;
}

ADS125H02::data_rate_t ADS125H02::get_data_rate() {
    return _data_rate;
}

bool ADS125H02::set_reading_mode(ADS125H02::reading_mode_t reading_mode) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        _reading_mode = reading_mode;
        ret = true;

        _lock->release();
    }

    return ret;
}

uint32_t ADS125H02::get_reading_mode() {
    return _reading_mode;
}


bool ADS125H02::set_samples(uint32_t samples) {
    bool ret = false;

    if(_lock->try_acquire() == true) {
        _samples = samples;
        ret = true;

        _lock->release();
    }

    return ret;
}

uint32_t ADS125H02::get_samples() {
    return _samples;
}
// #############################################################################

// PRIVATE METHODS
// #############################################################################
/*
** Reads content of a single register at the given address
*/
uint8_t ADS125H02::read_single_reg(uint8_t addr) {
    /* Check that the register address is in range */
    assert(addr < NUM_REGISTERS);

    uint8_t tx_buff[6], rx_buff[6] = {0};

    /* Build TX array */
    tx_buff[0] = OPCODE_RREG + (addr & 0x1F);
    tx_buff[1] = DONT_CARE;
    tx_buff[2] = this->compute_crc(tx_buff, 2);    /* Compute CRC-2 */
    tx_buff[3] = 0x00;
    tx_buff[4] = 0x00;
    tx_buff[5] = 0x00;

    /* SPI send & receive */
    /* Select which /CSx pin to set low */
    _nCS1->write(!(addr <= 0x0Fu));
    _nCS2->write(!(addr >= 0x10u));
    wait_ns(T_D_CSSC);  /* t_{d(CSSC)}  */
    _spi->write((const char *)tx_buff, 6, (char *)rx_buff, 6);

    _nCS1->write(HIGH);
    _nCS2->write(HIGH);
    wait_ns(T_D_SCCS);  /* t_{d(SCCS)}  */

    /// TODO: CRC bytes from RREG response are ignored
    
    // printf("RREG: %02X\n", rx_buff[4]);
    return rx_buff[4];
}

/*
** Reads a group of registers starting at the given address
**
** NOTE:    For simplicity, this implementation calls 'read_single_reg' in a  
**          for loop and will toggle /CS1 between each RREG command. This is
**          slightly slower than holding /CS1 low, but ensures that SPI gets
**          reset between commands.
**
** @param  addr    Register address from which we start reading
** @param  count   Number of registers we want to read
** @param  data    Pointer to a location in memory to store register data
*/
void ADS125H02::read_multiple_regs(uint8_t addr, uint8_t count, uint8_t *data) {
    /* Validate input parameters */
    assert(count > 0);
    assert((addr + count) <= NUM_REGISTERS);
    assert(data != NULL);

    for(uint8_t i = 0; i < count; i++) {
        data[i] = read_single_reg(i + addr);
    }
}

/*
** Writes data to a single register at the given address
**
** NOTE:    This command will be ignored if device registers are locked.
*/
void ADS125H02::write_single_reg(uint8_t addr, uint8_t data) {
    /* Check that the register address is in range */
    assert(addr < NUM_REGISTERS);

    uint8_t tx_buff[4], rx_buff[4] = {0};

    /* Build TX array */
    tx_buff[0] = OPCODE_WREG + (addr & 0x1F);
    tx_buff[1] = data;
    tx_buff[2] = this->compute_crc(tx_buff, 2);    /* Compute CRC-2 */
    tx_buff[3] = 0;

    /* Select which /CSx pin to set low */
    /* SPI send & receive */
    _nCS1->write(!(addr <= 0x0Fu));
    _nCS2->write(!(addr >= 0x10u));
    wait_ns(T_D_CSSC);    /* t_{d(CSSC)}  */
    _spi->write((const char *)tx_buff, 4, (char *)rx_buff, 4);
    _nCS1->write(HIGH);
    _nCS2->write(HIGH);
    wait_ns(T_D_SCCS);    /* t_{d(SCCS)}  */
}

/*
** Writes to a group of registers starting at the given address
**
** NOTE:    For simplicity, this implementation calls 'write_single_reg' in a 
**          for loop and will toggle /CS1 between each WREG command. This is 
**          slightly slower than holding /CS1 low but ensures that SPI gets 
**          reset between commands.
**
** @param   addr    Register address from which we start writing
** @param   count   Number of registers we want to write
** @param   data    Pointer to array of values to write (array must map 1-to-1
**                  with the device registers)
*/
void ADS125H02::write_multiple_regs(uint8_t addr, uint8_t count,
    const uint8_t  *data) {
    assert(count > 0);
    assert((addr + count) <= NUM_REGISTERS);

    for(uint8_t i = 0; i < count; i++) {
        this->write_single_reg(addr + i, data[i]);
    }
}

/*
 ** Calculates the 8-bit CRC for data words, up to 4 bytes
 **
 ** NOTE: This calculation is shown as an example and is not optimized for speed.
 ** On a TM4C1294NCPDT, operating with a 120 MHz system clock, this function's
 ** execution time is between 5-10 us.
 **
 **
 ** --- CRC Calculation Description ---
 ** The CRC shift register is initialized to 0xFF and all data is shifted in MSB first, as shown in the
 ** diagram below. 'Bit 7' of the CRC shifted register is XOR'd with the next data bit and the result
 ** is placed into 'Bit 0' of shift register and also used in additional XOR operations. 'Bit 1' takes
 ** the value of 'Bit 0' XOR'd with the result of the first XOR operation. Similarly, 'Bit 2' takes
 ** the value of 'Bit 1' XOR'd with the result of the first XOR operation. All other bits in the CRC
 ** shift register are shifted, such that 'Bit N' takes on the previous value of 'Bit N-1'.
 **
 ** NOTE: If the first XOR operation results in a '0', all other XOR operations retain the value of the
 ** previous bit; and as such, can be ignored.
 **
 **                       Bit    Bit    Bit    Bit    Bit    Bit           Bit           Bit
 ** CRC Shift register:   |7| << |6| << |5| << |4| << |3| << |2| << XOR << |1| << XOR << |0|
 **                        |                                         ^             ^      ^
 **                        V                                         |             |      |
 ** Data IN (MSB 1st) ->> XOR -------------------------------------------------------------
 **
 **
 ** @param  data_bytes  Pointer to first element in the data array
 ** @param  num_bytes   Number of bytes (between 1 and 4) used in CRC calculation
 ** @return Calculated CRC byte
 */
uint8_t ADS125H02::compute_crc(const uint8_t data_bytes[], uint8_t num_bytes) {
    /* Check that "num_bytes" is between 1 and 4 */
    assert((num_bytes >= 1) && (num_bytes <= 4));

    /* Check that "data_bytes" is not a null pointer */
    assert(data_bytes != NULL);

    /* NOTE:
     * Using "uint_fast8_t" types here instead of "uint8_t" to avoid unnecessary
     * implicit type conversions. Reference this E2E thread for additional printf:
     * https://e2e.ti.com/support/microcontrollers/msp430/f/166/t/679200
     */
    uint_fast8_t crc        = 0xFFu;        /* Initial value of crc register     */
    bool crcMSb;                            /* Most significant bit of crc byte  */
    uint_fast8_t poly       = 0x07u;        /* CRC polynomial byte               */
    uint_fast8_t shift_by   = 0u;           /* Intermediate variable             */
    uint32_t data           = 0u;           /* Data storage variable             */
    uint32_t msbMask        = 0x80000000u;  /* Points to the next data bit       */
    bool dataMSb;                           /* Most significant bit of data int  */

    /* Construct data word from data bytes */
    uint_fast8_t i;
    for (i = 0; i < num_bytes; i++)
    {
        shift_by = 8 * (num_bytes - i - 1);
        data |= (((uint32_t) data_bytes[i]) << shift_by);
    }

    /* Determine the location of the first data byte */
    shift_by = 8 * (4 - num_bytes);
    msbMask >>= shift_by;

    /* CRC algorithm */
    while (msbMask > 0)
    {
        // Check MSB's of data and crc
        dataMSb = (bool) (data & msbMask);
        crcMSb  = (bool) (crc & 0x80u);

        // Shift crc byte
        crc <<= 1;

        // Check if XOR operation of MSbs results in additional XOR operation
        if (dataMSb ^ crcMSb)   { crc ^= poly; }

        /* Shift MSb pointer */
        msbMask >>= 1;
    }

    return (uint8_t) (crc & 0xFF);
}

void ADS125H02::switch_input() {
    if(_input == ADS125H02::MUX_AIN0_AINCOM) {
        _input = ADS125H02::MUX_AIN1_AINCOM;
    } else {
        _input = ADS125H02::MUX_AIN0_AINCOM;
    }

    this->write_single_reg(REG_ADDR_MODE4,
        ((this->read_single_reg(REG_ADDR_MODE4) & ~MODE4_MUX_MASK) | _input));

    _nDRDY->enable_irq();
    _START->write(HIGH);
    wait_ns(T_W_STH);   /* t_{w(STH)} */
}


/*
** NOTE:   This method is used as an ISR and is triggered by DRDY falling edge
**         event.
 */
void ADS125H02::new_conv_isr() {
    assert(sync.try_acquire() == true);

    _counter++;

    if(_counter % ADS125H02_BATCH_SIZE == 0) {
        _new_batch->release();
    }

    if(_samples > 0 && _counter == _samples) {
        this->stop();
    }

    if(_reading_mode == ADS125H02::MULTIPLEXED) {
        _nDRDY->disable_irq();
        _START->write(LOW);
        //wait_ns(T_W_STL);   /* t_{w(STL)} */

        _switch_inp->release();
    }

    _new_conv->release();
}

void ADS125H02::timeout_isr() {
    _end->release();
    _batches->release();
}

/*
 ** Reads the latest conversion
 ** 
 ** Sends the RDATA command and stores in this->counts (attribute) the 32-bit 
 ** sign-extended conversion result.
 **
 */
void ADS125H02::task() {
    while(true) {
        uint8_t tx_buff[8] = {0}, rx_buff[8] = {0};
        int32_t counts;

        _new_conv->acquire();

        /* Build TX array */
        tx_buff[0] = OPCODE_RDATA;
        tx_buff[1] = DONT_CARE;
        tx_buff[2] = compute_crc(tx_buff, 2);    /* Compute 2-byte CRC */

        /* SPI send & receive */
        /* Select which /CSx pin to set low */
        _nCS1->write(LOW);
        _nCS2->write(HIGH);
        wait_ns(T_D_CSSC);    /* t_{d(CSSC)}  */
        _spi->write((const char *)tx_buff, 8, (char *)rx_buff, 8);
        _nCS1->write(HIGH);
        _nCS2->write(HIGH);
        wait_ns(T_D_SCCS);    /* t_{d(SCCS)}  */

        /// TODO: CRC bytes from RDATA response are ignored
        /// TODO: Optional STATUS0 byte from RDATA response is ignored
        
        // printf("RDATA: ");
        // for(uint8_t i = 0; i < 3; i++) {
        //     _buff->push(rx_buff[4 + i]);
        //     // printf("%02X", rx_buff[4 + i]);
        //     // putc((char)(rx_buff[4 + i]), stdout);
        // }
        // putc('\n', stdout);

        counts =    (((rx_buff[4] & 0x80)? 0xFF : 0x00) << 24)  |
                    (rx_buff[4] << 16)                          |
                    (rx_buff[5] << 8)                           |
                    (rx_buff[6]);

        // printf("%08X ", counts);

        assert(_buff->full() == false);
        _buff->push(&counts, 1);

        if(_new_batch->try_acquire() == true) {
            _batches->release();
        } else {
            _timeout->detach();
            _timeout->attach(callback(this, &ADS125H02::timeout_isr), TIMEOUT);
        }

        // Multiplexed mode
        if(_switch_inp->try_acquire() == true) {
            this->switch_input();
        }

        sync.release();
    }
}