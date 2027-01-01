#include <Arduino.h>
#include <driver/i2s_std.h>
#include "SDR_Audio.h"
#include "main.h"
#include "Process_DSP.h"
#include "Display.h"
#include "traffic_manager.h"
#include "constants.h"

//#include <Wire.h>
//#include <M5Unified.h>
#include <driver/i2s_tdm.h>
#include <cmath>
#include "ES7210.h"

#include <iostream>
#include <cstdlib> 

// Target SDR Capture Parameters
#define BUFFER_BYTE_SIZE     1280
#define SAMPLE_COUNT         (BUFFER_BYTE_SIZE / sizeof(int16_t))

// Global Handles and Flags
i2s_chan_handle_t rx_handle = NULL;
int16_t mic_buffer[SAMPLE_COUNT];
uint32_t loop_counter;

// --- FT8 FFT Buffer Allocations ---
#define FT8_BUFFER_SIZE 1024

uint16_t ft8_index = 0;
uint8_t decimation_counter = 0;
extern uint32_t dsp_current_time, dsp_old_time, dsp_start_time,dsp_flag_time;

// Mic gain divisor for the FT8 capture path. Initialized to 1 (unity) so the
// division below can never divide by zero, even if process_audio_stream() runs
// before any sequence() call has set it.
int attenuation = 1;

void process_audio_stream(void){

    if(get_ES7210_data()) {
     
        for (int i = 0; i < SAMPLE_COUNT; i++) {
        

            // --- 7. FT8 DECIMATION & BUFFER CAPTURE LOGIC ---
            // Decimate by factor of 5: capture every 5th calculated final_I sample
            
            if (decimation_counter == 4) {
                decimation_counter = 0; // Reset counter

                // Wrap before writing to avoid out-of-bounds
                if (ft8_index >= FT8_BUFFER_SIZE) {
                    process_FT8_FFT();
                    DSP_Flag = 1;
                    ft8_index = 0;
                }

                FT8_Data[ft8_index] = mic_buffer[i] / attenuation;
                ft8_index++;

                // When array hits 1024 entries, process FFT and wrap index back to 0
                if (ft8_index >= FT8_BUFFER_SIZE) {
                    process_FT8_FFT();
                    DSP_Flag = 1;

                    //dsp_current_time = millis();
                    //dsp_flag_time = dsp_current_time - dsp_old_time;
                   // loop_counter++;
                    //if(loop_counter>5) show_variable(500, 950,(int)dsp_flag_time);
                    ft8_index = 0; // Reset back to start of buffer
                   // dsp_old_time = millis()

                }
            
            }

            decimation_counter++;
            
        }

    }
    
        
} // End of process audio stream


    
    
