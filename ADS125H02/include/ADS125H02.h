/*
 * Copyright (C) 2021 CNPEM (cnpem.br)
 * Author: Guilherme Ricioli <guilherme.ricioli@lnls.br>
 */

#ifndef ADS125H02_H_
#define ADS125H02_H_

#include "mbed.h"

#include "ADS125H02_TI.h"

#define ADS125H02_BATCH_SIZE    240

/* Class exposing ADS125H02 functionalities */
class ADS125H02 {
  public:
    /* Pins */
    struct pins_t {
      PinName nCS1;
      PinName nCS2;
      PinName SCLK;
      PinName MOSI;
      PinName MISO;
      PinName nDRDY;
      PinName START;
      PinName nRESET;
    };

    /* Input options */
    enum input_t {
      MUX_AIN1_AIN0   = MODE4_MUX_AIN1_AIN0,
      MUX_AIN0_AIN1   = MODE4_MUX_AIN0_AIN1,
      MUX_AIN1_AINCOM = MODE4_MUX_AIN1_AINCOM,
      MUX_AIN0_AINCOM = MODE4_MUX_AIN0_AINCOM,
      MUX_HV_SUPPLY   = MODE4_MUX_HV_SUPPLY,
      MUX_INT_SHORT   = MODE4_MUX_INT_SHORT,
      MUX_TEMP_SENSE  = MODE4_MUX_TEMP_SENSE
    };

    /* PGA gain options */
    enum gain_t {
      GAIN_0P125  = MODE4_GAIN_0P125,
      GAIN_0P1875 = MODE4_GAIN_0P1875,
      GAIN_0P25   = MODE4_GAIN_0P25,
      GAIN_0P5    = MODE4_GAIN_0P5,
      GAIN_1      = MODE4_GAIN_1,
      GAIN_2      = MODE4_GAIN_2,
      GAIN_4      = MODE4_GAIN_4,
      GAIN_8      = MODE4_GAIN_8,
      GAIN_16     = MODE4_GAIN_16,
      GAIN_32     = MODE4_GAIN_32,
      GAIN_64     = MODE4_GAIN_64,
      GAIN_128    = MODE4_GAIN_128
    };

    /* Data rate options */
    enum data_rate_t {
      DR_2_5_SPS    = MODE0_DR_2_5_SPS,
      DR_5_SPS      = MODE0_DR_5_SPS,
      DR_10_SPS     = MODE0_DR_10_SPS,
      DR_16_6_SPS   = MODE0_DR_16_6_SPS,
      DR_20_SPS     = MODE0_DR_20_SPS,
      DR_50_SPS     = MODE0_DR_50_SPS,
      DR_60_SPS     = MODE0_DR_60_SPS,
      DR_100_SPS    = MODE0_DR_100_SPS,
      DR_400_SPS    = MODE0_DR_400_SPS,
      DR_1200_SPS   = MODE0_DR_1200_SPS,
      DR_2400_SPS   = MODE0_DR_2400_SPS,
      DR_4800_SPS   = MODE0_DR_4800_SPS,
      DR_7200_SPS   = MODE0_DR_7200_SPS,
      DR_14400_SPS  = MODE0_DR_14400_SPS,
      DR_19200_SPS  = MODE0_DR_19200_SPS,
      DR_25600_SPS  = MODE0_DR_25600_SPS,
      DR_40000_SPS  = MODE0_DR_40000_SPS
    };

    /*! Constructor
     *  @param  pins    pins attribution
     *  @param  buff    buffer where readings will be written
     */
    ADS125H02(ADS125H02::pins_t pins,
        mbed::Callback<bool()> ring_buff_full_cb,
        mbed::Callback<void(const int32_t*, uint32_t)> ring_buff_push_cb,
        rtos::Semaphore *p_batches);

    /*! Destructor
    */
    ~ADS125H02();

    /* Starts acquisition
     *
     * This method starts the acquisition machinery. Samples must be processed
     * by "process_new_conv_evt" method.
     *
     * This method will fail if this object is performing another task that
     * requires locking.
     */
    bool start_acq();

    /* Stops acquisition */
    void stop_acq();

    /*! Automatic offset calibration
     *
     *  NOTE:   This method will fail if this object is currently
     *          performing another task.
     *
     *  @param   input  input to be setted
     *  @param   gain   gain to be setted
     *  @param   dr     data rate to be setted
     *  @param   offset pointer to retrieve offset (if not desired, pass
     nullptr)
     *  @return  'true' if success, 'false' otherwise
     */
    bool auto_offs_cal(ADS125H02::input_t inp, ADS125H02::gain_t gain,
        ADS125H02::data_rate_t dr, int32_t *offset);

    /* Sets input option
     *  
     * This method will fail if this object is performing another task that
     * requires locking.
     */
    bool set_input(ADS125H02::input_t input);

    /* Gets configured input option
     *
     * Tries to read configuration from ADC registers. If it's locked, return
     * the software copy instead.
     */
    ADS125H02::input_t get_input();

    /* Sets PGA gain
     *
     * This method will fail if this object is performing another task that
     * requires locking.
     */
    bool set_gain(ADS125H02::gain_t gain);

    /* Gets PGA gain
     *
     * Tries to read configuration from ADC registers. If it's locked, return
     * the software copy instead.
     */
    ADS125H02::gain_t get_gain();

    /* Sets data rate
     *
     * This method will fail if this object is performing another task that
     * requires locking.
     */
    bool set_data_rate(ADS125H02::data_rate_t data_rate);

    /* Gets data rate
     *
     * Tries to read configuration from ADC registers. If it's locked, return
     * the software copy instead.
     */
    ADS125H02::data_rate_t get_data_rate();

    /* Sets number of samples to acquire
     *
     * This method will fail if this object is performing another task that
     * requires locking.
     */
    bool set_num_samples_to_acq(uint32_t num_samples_to_acq);

    /* Gets the configured number of samples to acquire */
    uint32_t get_num_samples_to_acq();

    /* Processes a "new conversion" event
     *
     * The "new conversion" event (falling edge on nDRDY pin) signalizes that a
     * new sample is available to be read. This method reads and buffers it.
     *
     * This is a blocking method.
     */
    void process_new_conv_evt();

  private:
    mbed::SPI                                       *_p_spi;
    mbed::InterruptIn                               *_p_nDRDY;
    mbed::DigitalOut                                *_p_nCS1;
    mbed::DigitalOut                                *_p_nCS2;
    mbed::DigitalOut                                *_p_START;
    mbed::DigitalOut                                *_p_nRESET;

    ADS125H02::data_rate_t                          _data_rate;
    ADS125H02::gain_t                               _gain;
    ADS125H02::input_t                              _input;
    uint32_t                                        _num_samples_to_acq;

    uint32_t                                        _counter;
    rtos::Semaphore                                 *_p_new_conv;
    mbed::Callback<bool()>                          _ring_buff_full_cb;
    mbed::Callback<void(const int32_t*, uint32_t)>  _ring_buff_push_cb;
    rtos::Semaphore                                 *_p_batches;
    rtos::Semaphore                                 *_p_lock;

    uint8_t _read_single_reg(uint8_t addr);
    void    _write_single_reg(uint8_t addr, uint8_t data);

    void read_multiple_regs(uint8_t addr, uint8_t count, uint8_t *data);
    void write_multiple_regs(uint8_t addr, uint8_t count,
        const uint8_t *data);

    void    _new_conv_evt_isr();
};

#endif  /* ADS125H02_H_ */
