/*!
 *  @file   ADS125H02.h
 *  @brief  This header file contains ADS125H02's class definition.
 * 
 *  @copyright Copyright (C) 2019 Texas Instruments Incorporated - http://www.ti.com/
 * 
 *   Redistribution and use in source and binary forms, with or without
 *   modification, are permitted provided that the following conditions
 *   are met:
 * 
 *     Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 
 *     Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the
 *     distribution.
 * 
 *     Neither the name of Texas Instruments Incorporated nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 * 
 *   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *   "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *   A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *   OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *   SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *   LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *   DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *   THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *   (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *   OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * 
 */

#ifndef ADS125H02_H_
#define ADS125H02_H_

#include "mbed.h"

#include "ADS125H02_TI.h"

#define ADS125H02_BUFF_SIZE     1500
#define ADS125H02_BATCH_SIZE    100

/*! @class
 *  @brief  Class intended to expose ADS125H02's API
 */
class ADS125H02 {
    public:
        /*! @struct
         *  @brief  Struct containing ADS125H02 pins
         */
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

        /*! @enum
         *  @brief  Enumeration containing ADS125H02 options for input mux
         */
        enum input_t {
            MUX_AIN1_AIN0   =   MODE4_MUX_AIN1_AIN0,
            MUX_AIN0_AIN1   =   MODE4_MUX_AIN0_AIN1,
            MUX_AIN1_AINCOM =   MODE4_MUX_AIN1_AINCOM,
            MUX_AIN0_AINCOM =   MODE4_MUX_AIN0_AINCOM,
            MUX_HV_SUPPLY   =   MODE4_MUX_HV_SUPPLY,
            MUX_INT_SHORT   =   MODE4_MUX_INT_SHORT,
            MUX_TEMP_SENSE  =   MODE4_MUX_TEMP_SENSE
        };

        /*! @enum
         *  @brief  Enumeration containing ADS125H02 options for PGA gain 
         */
        enum gain_t {
            GAIN_0P125  =   MODE4_GAIN_0P125,
            GAIN_0P1875 =   MODE4_GAIN_0P1875,
            GAIN_0P25   =   MODE4_GAIN_0P25,
            GAIN_0P5    =   MODE4_GAIN_0P5,
            GAIN_1      =   MODE4_GAIN_1,
            GAIN_2      =   MODE4_GAIN_2,
            GAIN_4      =   MODE4_GAIN_4,
            GAIN_8      =   MODE4_GAIN_8,
            GAIN_16     =   MODE4_GAIN_16,
            GAIN_32     =   MODE4_GAIN_32,
            GAIN_64     =   MODE4_GAIN_64,
            GAIN_128    =   MODE4_GAIN_128
        };

        /*! @enum
         *  @brief  Enumeration containing ADS125H02 options for data rate
         */
        enum data_rate_t {
 			DR_2_5_SPS  	=	MODE0_DR_2_5_SPS,
 			DR_5_SPS    	=	MODE0_DR_5_SPS,
 			DR_10_SPS   	=	MODE0_DR_10_SPS,
 			DR_16_6_SPS 	=	MODE0_DR_16_6_SPS,
 			DR_20_SPS   	=	MODE0_DR_20_SPS,
 			DR_50_SPS   	=	MODE0_DR_50_SPS,
 			DR_60_SPS   	=	MODE0_DR_60_SPS,
 			DR_100_SPS  	=	MODE0_DR_100_SPS,
 			DR_400_SPS  	=	MODE0_DR_400_SPS,
 			DR_1200_SPS 	=	MODE0_DR_1200_SPS,
 			DR_2400_SPS 	=	MODE0_DR_2400_SPS,
 			DR_4800_SPS 	=	MODE0_DR_4800_SPS,
 			DR_7200_SPS 	=	MODE0_DR_7200_SPS,
 			DR_14400_SPS	=	MODE0_DR_14400_SPS,
 			DR_19200_SPS	=	MODE0_DR_19200_SPS,
 			DR_25600_SPS	=	MODE0_DR_25600_SPS,
 			DR_40000_SPS    =	MODE0_DR_40000_SPS
		};

        /*! @enum
         *  @brief  Enumeration containing ADS125H02 options for reading reading mode
         */
        enum reading_mode_t {
            SINGLE_ENDED,
            MULTIPLEXED
		};

        /*! Constructor
         *  @param  pins    pins attribution
         *  @param  buff    buffer where readings will be written
         */
        ADS125H02(ADS125H02::pins_t pins,
            mbed::CircularBuffer<int32_t, ADS125H02_BUFF_SIZE> *buff,
            rtos::Semaphore *batches, rtos::Semaphore *end);

        /*! Destructor
         */
        ~ADS125H02();

        /*! Starts conversion readings
         *
         *  @brief  This method will trigger '_samples' readings. If '_samples' 
         *          is 0, then it will trigger readings until 'stop()' is
         *          called.
         *
         *  @param   batches   semaphore for signalling new batches
         *  @return  'true' if success, 'false' otherwise
         */
        bool read();//rtos::Semaphore *batches);

        /*! Stops conversion readings
         *
         *  @return  'true' if device was reading, 'false' otherwise
         */
        bool stop();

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

        /*! Sets input
         *  
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         *  @param   input   input to be setted
         *  @return  'true' if success, 'false' otherwise
         */
        bool set_input(ADS125H02::input_t inp);

        /*! Gets configured input
         *
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         *  @param  inp pointer to a variable that will hold the configured
         *              input
         *  @return  'true' if success, 'false' otherwise
         */
        bool get_input(ADS125H02::input_t *inp);

        /*! Sets PGA gain
         *
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         *  @param   gain    gain to be setted
         *  @return  'true' if success, 'false' otherwise
         */
        bool set_gain(ADS125H02::gain_t gain);

        /*! Gets PGA gain
         *
         *  @return  setted PGA gain
         */
        ADS125H02::gain_t get_gain();

        /*! Sets data rate
         *
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         *  @param   dr  data rate to be setted
         *  @return  'true' if success, 'false' otherwise
         */
        bool set_data_rate(ADS125H02::data_rate_t dr);

        /*! Gets data rate
         *
         * @return  setted data rate
         */
        ADS125H02::data_rate_t get_data_rate();

        /*! Sets reading mode
         *
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         *  NOTE:   If reading mode is ADS125H02::MULTIPLEXED, this method
         *          overrides the setted input.
         *
         * @param   reading_mode    reading mode to be setted
         * @return  'true' if success, 'false' otherwise
         */
        bool set_reading_mode(ADS125H02::reading_mode_t reading_mode);

        /*! Gets reading mode
         *
         *  @return  setted reading mode
         */
        uint32_t get_reading_mode();

        /*! Sets number of samples
         *
         *  NOTE:   This method will fail if this object is currently
         *          performing another task.
         *
         * @param   samples number of samples to be setted
         * @return  'true' if success, 'false' otherwise
         */
        bool set_samples(uint32_t samples);

        /*! Gets number of samples
         *
         *  @return  setted number of samples
         */
        uint32_t get_samples();

    private:
        mbed::SPI                               	*_spi;
        mbed::InterruptIn                       	*_nDRDY;
        mbed::DigitalOut                        	*_nCS1;
        mbed::DigitalOut                        	*_nCS2;
        mbed::DigitalOut                        	*_START;
        mbed::DigitalOut                        	*_nRESET;

        ADS125H02::gain_t                       	_gain;
        ADS125H02::input_t                      	_input;
        ADS125H02::data_rate_t                  	_data_rate;
        ADS125H02::reading_mode_t                   _reading_mode;
        uint32_t                                	_samples;
        uint32_t                                	_counter;

        mbed::CircularBuffer<int32_t, ADS125H02_BUFF_SIZE>    *_buff;
        rtos::Semaphore                         	*_batches;
        rtos::Semaphore                         	*_end;
        mbed::Timeout                           	*_timeout;

        rtos::Semaphore                         	*_lock;

        rtos::Semaphore                         	*_new_conv;
        rtos::Semaphore                         	*_new_batch;
        rtos::Semaphore                         	*_switch_inp;
        rtos::Thread                            	*_thread;

        uint8_t read_single_reg(uint8_t addr);

        void read_multiple_regs(uint8_t addr, uint8_t count, uint8_t *data);
        void write_single_reg(uint8_t addr, uint8_t data);
        void write_multiple_regs(uint8_t addr, uint8_t count,
            const uint8_t *data);

        /// TODO: Is this the best choice?
        uint8_t compute_crc(const uint8_t data_bytes[], uint8_t num_bytes);
        void switch_input();

        void new_conv_isr();
        void timeout_isr();

        void task();
};

#endif  /* ADS125H02_H_ */