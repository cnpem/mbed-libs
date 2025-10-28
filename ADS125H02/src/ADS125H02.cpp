/*
 * Copyright (C) 2021 CNPEM (cnpem.br)
 * Author: Guilherme Ricioli <guilherme.ricioli@lnls.br>
 */

#include <assert.h>

#include "ADS125H02.h"
#include "ADS125H02_TI.h"

extern "C" {
  #include "crc.h"
}

#define SPI_BITS  8
#define SPI_MODE  1

#define DEFAULT_INPUT               ADS125H02::MUX_AIN0_AINCOM
#define DEFAULT_GAIN                ADS125H02::GAIN_1
#define DEFAULT_DATA_RATE           ADS125H02::DR_2400_SPS
#define DEFAULT_NUM_SAMPLES_TO_ACQ  100000

#define DONT_CARE ((uint8_t) 0x00)

#define T_D_CSSC  50  /* ns */
#define T_D_SCCS  50  /* ns */
#define T_C_CS    0.0000001   /* ~97 ns */
#define T_W_RSTL  400 /* ns */
#define T_W_STL   400 /* ns */
#define T_W_STH   400 /* ns */

// CONSTRUCTOR
// #############################################################################
ADS125H02::ADS125H02(ADS125H02::pins_t pins,
  mbed::Callback<bool()> ring_buff_full_cb,
  mbed::Callback<void(const int32_t*, uint32_t)> ring_buff_push_cb,
  uint32_t batch_size, rtos::Semaphore *p_batches)  {

  debug("[ADS125H02::ADS125H02] called\n");

  _p_spi    = new mbed::SPI(pins.MOSI, pins.MISO, pins.SCLK);
  _p_nDRDY  = new mbed::InterruptIn(pins.nDRDY);
  _p_nCS1   = new mbed::DigitalOut(pins.nCS1, HIGH);
  _p_nCS2   = new mbed::DigitalOut(pins.nCS2, HIGH);
  _p_START  = new mbed::DigitalOut(pins.START, LOW);
  _p_nRESET = new mbed::DigitalOut(pins.nRESET, HIGH);

  _ring_buff_full_cb  = ring_buff_full_cb;
  _ring_buff_push_cb  = ring_buff_push_cb;
  _batch_size         = batch_size;
  _p_batches          = p_batches;

  _p_acq_lock     = new rtos::Semaphore(1, 1);
  _p_spi_lock     = new rtos::Semaphore(1, 1);
  _p_new_conv     = new rtos::Semaphore(0, 1);

  // SPI configuration
  _p_spi->format(SPI_BITS, SPI_MODE);
  _p_spi->frequency(1/T_C_CS);  /* 1/(t_{S(CS)}) */

  /* (OPTIONAL) Provide additional delay time for power supply settling */
  // ThisThread::sleep_for(50ms);

  /* (REQUIRED) Set nRESET pin high for ADC operation */
  _p_nRESET->write(HIGH);
  // ThisThread::sleep_for(1ms);
  wait_ns(T_W_RSTL);   /* t_{w(RSTL)}, prob. unnecessary */

  /* (OPTIONAL) Start ADC conversions with HW pin control.
   * NOTE: Using the HW pin control here to monitor the nDRDY falling edge.
   */
  // _p_START->write(HIGH);
  // ThisThread::sleep_for(1ms);
  // wait_ns(T_W_STH);   /* t_{w(STH)} */

  /* (OPTIONAL) Toggle nRESET pin to assure default register settings. */
  /* NOTE: This also ensures that the device registers are unlocked.   */
  _p_nRESET->write(LOW);
  wait_ns(T_W_RSTL);   /* t_{w(RSTL)} */
  _p_nRESET->write(HIGH);
  wait_ns(T_W_RSTL);   /* t_{w(RSTL)}, prob. unnecessary */

  // Checks if Device ID is correct
  assert((_read_single_reg(REG_ADDR_ID) & ID_DEV_ID_MASK) == ID_DEV_ADS125H02);

  /* (REQUIRED) NO SPI COMMANDS ARE ALLOWED PRIOR TO nDRDY RISING EDGE!
   * In case the MCU cannot monitor the nDRDY rising edge during startup,
   * for example if the MCU is performing other startup tasks at this time,
   * use the nDRDY falling edge as the indicator that the device is ready
   * for communication as is done here.
   *
   * Alternatively, insert a 100 ms delay here if nDRDY pin is not monitored.
   * NOTE: Default data rate is 20 SPS => 50 ms conversion period.
   */
  while(_p_nDRDY->read() != HIGH) {}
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
  // _write_multiple_regs(REG_ADDR_ID, NUM_REGISTERS, initRegisterMap);

  /* (OPTIONAL) Read back all registers */
  // _read_multiple_regs(REG_ADDR_ID, NUM_REGISTERS, NULL);

  /* (OPTIONAL) Check STATUS register for faults */
  // assert(_read_single_reg(REG_ADDR_STATUS0) == ?);

  uint8_t cfg;

  /* Sets REFP0 and REFN0 as voltage references */
  cfg = REF_DEFAULT & ~(REF_RMUXP_MASK | REF_RMUXN_MASK);
  cfg |= (REF_RMUXP_REFP0 | REF_RMUXN_REFN0);
  _write_single_reg(REG_ADDR_REF, cfg);

  /* Configures SINC4 as the digital filter */
  cfg = MODE0_DEFAULT & ~(MODE0_FILTER_MASK);
  cfg |= MODE0_SINC4;
  _write_single_reg(REG_ADDR_MODE0, cfg);

  _p_nDRDY->disable_irq();
  _p_nDRDY->fall(callback(this, &ADS125H02::_new_conv_evt_isr));

  set_input(DEFAULT_INPUT);
  set_gain(DEFAULT_GAIN);
  set_data_rate(DEFAULT_DATA_RATE);
  set_num_samples_to_acq(DEFAULT_NUM_SAMPLES_TO_ACQ);
}
// #############################################################################

// DESTRUCTOR
// #############################################################################
ADS125H02::~ADS125H02() {
  delete _p_spi;
  delete _p_nDRDY;
  delete _p_nCS1;
  delete _p_nCS2;
  delete _p_START;
  delete _p_nRESET;
  delete _p_acq_lock;
  delete _p_spi_lock;
  delete _p_new_conv;
}
// #############################################################################

// PUBLIC METHODS
// #############################################################################
bool ADS125H02::start_acq() {
  bool is_avail_for_acq,
       is_spi_avail = false,
       ret = false;
  osStatus status;

  debug("[ADS125H02::start_acq] called\n");

  is_avail_for_acq = _p_acq_lock->try_acquire();

  debug("[ADS125H02::start_acq] is_avail_for_acq: %d\n", is_avail_for_acq);

  if(is_avail_for_acq) {
    is_spi_avail = _p_spi_lock->try_acquire();

    debug("[ADS125H02::start_acq] is_spi_avail: %d\n", is_spi_avail);

    if(is_spi_avail) {
      _acquired_samples = 0;
      _p_nDRDY->enable_irq();
      _p_START->write(HIGH);
      wait_ns(T_W_STH);   /* t_{w(STH)} */

      ret = true;
    } else {
      status = _p_acq_lock->release();
      assert(status == osOK);
    }
  }

  return ret;
}

/* This method is called from ISR context. Therefore, it can't have debug
 * prints.
 */
void ADS125H02::stop_acq() {
  bool is_avail_for_acq;
  osStatus status;

  is_avail_for_acq = _p_acq_lock->try_acquire();

  if(!is_avail_for_acq) { /* i.e. is acquiring */
    _p_nDRDY->disable_irq();
    _p_START->write(LOW);
    wait_ns(T_W_STL);   /* t_{w(STL)} */

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  /* _p_acq_lock was either acquired by the start_acq method or by this method.
   * Therefore, we'll always have to release it here.
   */
  status = _p_acq_lock->release();
  assert(status == osOK);
}

bool ADS125H02::set_input(ADS125H02::input_t input) {
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::set_input] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::set_input] is_spi_avail: %d\n", is_spi_avail);

  if(is_spi_avail) {
    uint8_t cfg;

    cfg = _read_single_reg(REG_ADDR_MODE4) & ~MODE4_MUX_MASK;
    cfg |= input;
    _write_single_reg(REG_ADDR_MODE4, cfg);

    /* Updates software copy */
    _input = (ADS125H02::input_t)(_read_single_reg(REG_ADDR_MODE4) &
                                  MODE4_MUX_MASK);
    assert(_input == input);

    debug("[ADS125H02::set_input] _input: 0x%02X\n", _input);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  return is_spi_avail;
}

ADS125H02::input_t ADS125H02::get_input() {
  /* Tries to read configuration from ADC registers.
   * If it's locked, return the software copy instead.
   */
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::get_input] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::get_input] is_spi_avail: %d\n", is_spi_avail);

  if(is_spi_avail) {
    _input = (ADS125H02::input_t)(_read_single_reg(REG_ADDR_MODE4) &
                                  MODE4_MUX_MASK);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  debug("[ADS125H02::get_input] _input: 0x%02X\n", _input);

  return _input;
}

bool ADS125H02::set_gain(ADS125H02::gain_t gain) {
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::set_gain] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::set_gain] is_spi_avail: %d\n", is_spi_avail);

  if(is_spi_avail) {
    uint8_t cfg;

    cfg = _read_single_reg(REG_ADDR_MODE4) & ~MODE4_GAIN_MASK;
    cfg |= gain;
    _write_single_reg(REG_ADDR_MODE4, cfg);

    /* Updates software copy */
    _gain = (ADS125H02::gain_t)(_read_single_reg(REG_ADDR_MODE4) &
                                MODE4_GAIN_MASK);
    assert(_gain == gain);

    debug("[ADS125H02::set_gain] _gain: 0x%02X\n", _gain);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  return is_spi_avail;
}

ADS125H02::gain_t ADS125H02::get_gain() {
  /* Tries to read configuration from ADC registers.
   * If it's locked, return the software copy instead.
   */
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::get_gain] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::get_gain] is_spi_avail: %d\n", is_spi_avail);

  if(is_spi_avail) {
    _gain = (ADS125H02::gain_t)(_read_single_reg(REG_ADDR_MODE4) &
                                MODE4_GAIN_MASK);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  debug("[ADS125H02::get_gain] _gain: 0x%02X\n", _gain);

  return _gain;
}

bool ADS125H02::set_data_rate(ADS125H02::data_rate_t data_rate) {
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::set_data_rate] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::set_data_rate] is_spi_avail: %d\n", is_spi_avail);

  if(is_spi_avail) {
    uint8_t cfg;

    cfg = _read_single_reg(REG_ADDR_MODE0) & ~MODE0_DR_MASK;
    cfg |= data_rate;
    _write_single_reg(REG_ADDR_MODE0, cfg);

    /* Updates software copy */
    _data_rate = (ADS125H02::data_rate_t)(_read_single_reg(REG_ADDR_MODE0) &
                                          MODE0_DR_MASK);
    assert(_data_rate == data_rate);

    debug("[ADS125H02::set_data_rate] _data_rate: 0x%02X\n", _data_rate);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  return is_spi_avail;
}

ADS125H02::data_rate_t ADS125H02::get_data_rate() {
  /* Tries to read configuration from ADC registers.
   * If it's locked, return the software copy instead.
   */
  bool is_spi_avail;
  osStatus status;

  debug("[ADS125H02::get_data_rate] called\n");

  is_spi_avail = _p_spi_lock->try_acquire();

  debug("[ADS125H02::get_data_rate] is_spi_avail: %d\n", is_spi_avail);

  if(_p_spi_lock->try_acquire()) {
    _data_rate = (ADS125H02::data_rate_t)(_read_single_reg(REG_ADDR_MODE0) &
                                          MODE0_DR_MASK);

    status = _p_spi_lock->release();
    assert(status == osOK);
  }

  debug("[ADS125H02::get_data_rate] _data_rate: 0x%02X\n", _data_rate);

  return _data_rate;
}

bool ADS125H02::set_num_samples_to_acq(uint32_t num_samples_to_acq) {
  bool is_avail_for_acq,
       ret = false;
  osStatus status;

  debug("[ADS125H02::set_num_samples_to_acq] called\n");

  is_avail_for_acq = _p_acq_lock->try_acquire();

  debug("[ADS125H02::set_num_samples_to_acq] is_avail_for_acq: %d\n",
    is_avail_for_acq);

  if(is_avail_for_acq) {
    _num_samples_to_acq = num_samples_to_acq;

    debug("[ADS125H02::set_num_samples_to_acq] _num_samples_to_acq: %d\n",
      _num_samples_to_acq);

    ret = true;

    status = _p_acq_lock->release();
    assert(status == osOK);
  }

  return ret;
}

uint32_t ADS125H02::get_num_samples_to_acq() {
  debug("[ADS125H02::get_num_samples_to_acq] called\n");

  debug("[ADS125H02::get_num_samples_to_acq] _num_samples_to_acq: %d\n",
    _num_samples_to_acq);

  return _num_samples_to_acq;
}

void ADS125H02::process_new_conv_evt() {
  int32_t counts;
  uint8_t rx_buff[8] = {0};
  const uint8_t tx_buff[8] = {OPCODE_RDATA, DONT_CARE, crc(tx_buff, 2)};

  debug("[ADS125H02::process_new_conv_evt] called\n");

  _p_new_conv->acquire();

  /* SPI send & receive */
  /* Select which /CSx pin to set low */
  _p_nCS1->write(LOW);
  _p_nCS2->write(HIGH);
  wait_ns(T_D_CSSC);    /* t_{d(CSSC)}  */
  _p_spi->write((const char *)tx_buff, 8, (char *)rx_buff, 8);
  _p_nCS1->write(HIGH);
  _p_nCS2->write(HIGH);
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

  counts =  (((rx_buff[4] & 0x80)? 0xFF : 0x00) << 24)  |
            (rx_buff[4] << 16)                          |
            (rx_buff[5] << 8)                           |
            (rx_buff[6]);

  // printf("%08X ", counts);

  _acquired_samples++;

  debug("[ADS125H02::process_new_conv_evt] sample %d/%d: %d\n",
    _acquired_samples, _num_samples_to_acq, counts);

  if(_ring_buff_full_cb()) {
    MBED_ERROR(
      MBED_MAKE_ERROR(MBED_MODULE_APPLICATION, ENOBUFS),
      "[ADS125H02::process_new_conv_evt] ring buffer is full");
  } else {
    osStatus status;

    _ring_buff_push_cb(&counts, 1);

    if(_acquired_samples % _batch_size == 0) {
      status = _p_batches->release();
      assert(status == osOK);
    }

    if(_acquired_samples == _num_samples_to_acq) {
      stop_acq();
      status = _p_batches->release();
      assert(status == osOK);

      /* An additional sample may become available before sampling fully stops.
       * If so, ignore it.
       */
      _p_new_conv->try_acquire();
    }

  }
}
// #############################################################################

// PRIVATE METHODS
// #############################################################################
/* Reads content of a single register at the given address */
uint8_t ADS125H02::_read_single_reg(uint8_t addr) {
  /* Check that the register address is in range */
  assert(addr < NUM_REGISTERS);

  uint8_t tx_buff[6], rx_buff[6] = {0};

  /* Build TX array */
  tx_buff[0] = OPCODE_RREG + (addr & 0x1F);
  tx_buff[1] = DONT_CARE;
  tx_buff[2] = crc(tx_buff, 2);    /* Compute CRC-2 */
  tx_buff[3] = 0x00;
  tx_buff[4] = 0x00;
  tx_buff[5] = 0x00;

  /* SPI send & receive */
  /* Select which /CSx pin to set low */
  _p_nCS1->write(!(addr <= 0x0Fu));
  _p_nCS2->write(!(addr >= 0x10u));
  wait_ns(T_D_CSSC);  /* t_{d(CSSC)}  */
  _p_spi->write((const char *)tx_buff, 6, (char *)rx_buff, 6);

  _p_nCS1->write(HIGH);
  _p_nCS2->write(HIGH);
  wait_ns(T_D_SCCS);  /* t_{d(SCCS)}  */

  /// TODO: CRC bytes from RREG response are ignored

  // printf("RREG: %02X\n", rx_buff[4]);

  debug("[ADS125H02::_read_single_reg] 0x%02X: 0x%02X\n", addr, rx_buff[4]);

  return rx_buff[4];
}

/* Reads a group of registers starting at the given address
 *
 * For simplicity, this implementation calls '_read_single_reg' in a for loop
 * and will toggle /CS1 between each RREG command. This is slightly slower than
 * holding /CS1 low, but ensures that SPI gets reset between commands.
 */
void ADS125H02::_read_multiple_regs(uint8_t addr, uint8_t count,
  uint8_t *data) {
  /* Validate input parameters */
  assert(count > 0);
  assert((addr + count) <= NUM_REGISTERS);
  assert(data != NULL);

  for(uint8_t i = 0; i < count; i++) {
    data[i] = _read_single_reg(i + addr);
  }
}

/* Writes data to a single register at the given address
 *
 * NOTE: This command will be ignored if device registers are locked.
 */
void ADS125H02::_write_single_reg(uint8_t addr, uint8_t data) {
  /* Check that the register address is in range */
  assert(addr < NUM_REGISTERS);

  uint8_t tx_buff[4], rx_buff[4] = {0};

  /* Build TX array */
  tx_buff[0] = OPCODE_WREG + (addr & 0x1F);
  tx_buff[1] = data;
  tx_buff[2] = crc(tx_buff, 2);    /* Compute CRC-2 */
  tx_buff[3] = 0;

  /* Select which /CSx pin to set low */
  /* SPI send & receive */
  _p_nCS1->write(!(addr <= 0x0Fu));
  _p_nCS2->write(!(addr >= 0x10u));
  wait_ns(T_D_CSSC);    /* t_{d(CSSC)}  */
  _p_spi->write((const char *)tx_buff, 4, (char *)rx_buff, 4);
  _p_nCS1->write(HIGH);
  _p_nCS2->write(HIGH);
  wait_ns(T_D_SCCS);    /* t_{d(SCCS)}  */

  debug("[ADS125H02::_write_single_reg] 0x%02X <= 0x%02X\n", addr, data);
}

/* Writes to a group of registers starting at the given address
 *
 * For simplicity, this implementation calls '_write_single_reg' in a for loop
 * and will toggle /CS1 between each WREG command. This is slightly slower than
 * holding /CS1 low but ensures that SPI gets reset between commands.
 */
void ADS125H02::_write_multiple_regs(uint8_t addr, uint8_t count,
  const uint8_t  *data) {
  assert(count > 0);
  assert((addr + count) <= NUM_REGISTERS);

  for(uint8_t i = 0; i < count; i++) {
    _write_single_reg(addr + i, data[i]);
  }
}

/* nDRDY falling edge ISR */
void ADS125H02::_new_conv_evt_isr() {
  osStatus status;

  status = _p_new_conv->release();

  if(status == osErrorResource) {
    MBED_ERROR(
      MBED_MAKE_ERROR(MBED_MODULE_APPLICATION, ENOTRECOVERABLE),
      "[ADS125H02::_new_conv_evt_isr] lost sample");
  }
}
