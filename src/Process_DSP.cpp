#include "SDR_Audio.h"
#include "Process_DSP.h"
#include "main.h"
#include <math.h>
#include <errno.h>
#include <string.h>
#include "Display.h"

// File-local forward declaration (defined below). It used to be declared `static`
// in Process_DSP.h, which is invalid for a function with internal linkage; the
// prototype now lives here, next to the definition's translation unit.
static void compute_radix2_fft(float* real, float* imag, int n);

static int16_t extract_signal[input_gulp_size * 3]; // was float
static int offset_step;

uint8_t export_fft_power[ft8_msg_samples * ft8_buffer_size * 4];

static float window[FFT_SIZE];
static float __attribute__((aligned(4))) window_dsp_buffer[FFT_SIZE];
static int16_t dsp_output[FFT_SIZE * 2];
static float FFT_Magnitude[FFT_SIZE / 2]; 
static float FFT_Mag_10[FFT_SIZE / 2];
static float mag_db[FFT_SIZE / 2 + 1];

// Precomputed twiddle factors w_k = exp(-2*pi*i*k/FFT_SIZE), k = 0..FFT_SIZE/2-1.
// Filled once by init_DSP(); compute_radix2_fft reads them from this table instead
// of regenerating them by repeated complex multiplies (which accumulated rounding
// error and was slower).
static float twiddle_r[FFT_SIZE / 2];
static float twiddle_i[FFT_SIZE / 2];

uint8_t FFT_Buffer[ft8_buffer_size];
int16_t FT8_Data[2048 / 2];
float max_FFT;
int16_t max_db;

// Set by the DSP path when a new waterfall row is ready; consumed by the main
// loop so the slow redraw happens outside the sample-capture path.
int wf_update_pending = 0;


void process_FT8_FFT(void)
{
	// Slide the 3072-sample window left by one 1024-sample block and append the
	// newest block. memmove/memcpy perform the (overlapping) shift in one pass
	// instead of an element-wise loop.
	const size_t block_bytes = input_gulp_size * sizeof(int16_t);
	memmove(extract_signal, extract_signal + input_gulp_size,
		sizeof(extract_signal) - block_bytes);
	memcpy(extract_signal + 2 * input_gulp_size, FT8_Data, block_bytes);

	if (ft8_flag == 1)
	{
		int offset = offset_step * FT_8_counter;
		extract_power(offset);

		for (int k = 0; k < ft8_buffer_size; k++){
		FFT_Buffer[k] = export_fft_power[k + offset] / 4;
		}

		wf_update_pending = 1; // defer the slow waterfall redraw to the main loop

		++FT_8_counter;

		if (FT_8_counter == ft8_msg_samples) {
			decode_flag = 1;
			ft8_flag = 0;
		}
	}

}

u_int32_t display_loop;
int  new_db, old_db;

const float NOISE_FLOOR_DB = -55.0f; 
const float DB_SCALE       = 2.0f;

// Compute FFT magnitudes (log power) for each time slot in the signal
void extract_power(int offset)
{

	const float norm_factor = 1.0f / (32768.0f * (FFT_SIZE / 2.0f));
	// Loop over two possible time offsets (0 and block_size/2)
	for (int time_sub = 0; time_sub <= input_gulp_size / 2; time_sub += input_gulp_size / 2)
	{
		for (int i = 0; i < FFT_SIZE; i++) 	window_dsp_buffer[i] = ((float)extract_signal[i + time_sub]) * norm_factor * window[i];
			    

				static float real_buf[FFT_SIZE];
				static float imag_buf[FFT_SIZE];
				for (int i = 0; i < FFT_SIZE; i++) {
				real_buf[i] = window_dsp_buffer[i];
				imag_buf[i] = 0.0f;
				}

				compute_radix2_fft(real_buf, imag_buf, FFT_SIZE);

						for (int i = 0; i < FFT_SIZE / 2; i++) {
						float r = real_buf[i] ;
						float im = imag_buf[i] ;
						FFT_Magnitude[i] = (r * r + im * im);
						}
		
							for (int j = 0; j < FFT_SIZE / 2; j++)
							{
								float db = 30.0f * log10f(sqrtf(FFT_Magnitude[j]) + 1e-7f);

								mag_db[j] = db;
								mag_db[j] = (db - NOISE_FLOOR_DB) * DB_SCALE;
								//if (mag_db[j] < 0.0f) {
								//	mag_db[j] = 0.0f;
								//}
							}

						// Loop over two possible frequency bin offsets (for averaging)
						for (int freq_sub = 0; freq_sub < 2; ++freq_sub)
						{
							
							for (int k = 0; k < ft8_buffer_size; ++k)
							{
								int mag_offset = k * 2 + freq_sub;
								float db1 = mag_db[mag_offset];
								float db2 = mag_db[mag_offset + 1];
								float db = (db1 + db2) / 2;

								int scaled = (int)(db);
								//new_db = scaled;
								//if(new_db > old_db) old_db = new_db;

								export_fft_power[offset++] = (uint8_t)(scaled < 0) ? 0 : ((scaled > 128) ? 128 : scaled);

							}
							
							/*
							display_loop++;
							if (display_loop >5) {
								show_variable(0,950,old_db);
								new_db = 0;
								old_db = 0;
							}
								*/						
								
						}
	}
}


static float ft_blackman_i(int i, int N)
{
	float alpha = 0.16f; // or 2860/18608
	float a0 = (1 - alpha) / 2;
	float a1 = 1.0f / 2;
	float a2 = alpha / 2;

	float x1 = cosf(2 * (float)M_PI * i / (N - 1));
	float x2 = 2 * x1 * x1 - 1; // Use double angle formula

	return a0 - a1 * x1 + a2 * x2;
}

void init_DSP(void)
{
	for (int i = 0; i < FFT_SIZE; ++i)
	{
		window[i] = ft_blackman_i(i, FFT_SIZE);
	}
	// Precompute the FFT twiddle factors once (used by compute_radix2_fft).
	for (int k = 0; k < FFT_SIZE / 2; ++k)
	{
		float ang = -2.0f * PI * (float)k / (float)FFT_SIZE;
		twiddle_r[k] = cosf(ang);
		twiddle_i[k] = sinf(ang);
	}
	offset_step = (int16_t)ft8_buffer_size * 4;
}

static void compute_radix2_fft(float* real, float* imag, int n) {
    for (int i = 0, j = 0; i < n; i++) {
        if (i < j) {
            float temp_r = real[i]; real[i] = real[j]; real[j] = temp_r;
            float temp_i = imag[i]; imag[i] = imag[j]; imag[j] = temp_i;
        }
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j &= ~bit;
        j |= bit;
    }

    // Butterflies. Twiddles are read from the precomputed table (filled by
    // init_DSP) instead of being regenerated by repeated complex multiplies,
    // which is faster and removes the accumulated rounding error. Requires
    // n == FFT_SIZE (the only size this is ever called with).
    for (int len = 2; len <= n; len <<= 1) {
        int half = len >> 1;
        int step = n / len; // stride into the twiddle table for this stage
        for (int i = 0; i < n; i += len) {
            for (int j = 0; j < half; j++) {
                int u = i + j;
                int v = u + half;
                float w_r = twiddle_r[j * step];
                float w_i = twiddle_i[j * step];
                float u_r = real[u];
                float u_i = imag[u];
                float v_r = real[v] * w_r - imag[v] * w_i;
                float v_i = real[v] * w_i + imag[v] * w_r;
                real[u] = u_r + v_r;
                imag[u] = u_i + v_i;
                real[v] = u_r - v_r;
                imag[v] = u_i - v_i;
            }
        }
    }
}