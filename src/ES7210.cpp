#include <M5Unified.h>
#include <driver/i2s_tdm.h>
#include "ES7210.h"
#include "SDR_Audio.h"

static constexpr const size_t record_number     = 2;
static constexpr const size_t record_length     = 640;//record line length, recommend lcd width
static constexpr const size_t record_size       = record_number * record_length;
static constexpr const size_t record_samplerate = 32000;
static int16_t prev_y[record_length];
static int16_t prev_h[record_length];
static size_t rec_record_idx  = 2;
static size_t draw_record_idx = 0;
static int16_t *rec_data;

extern int16_t mic_buffer[];

//static int32_t w;

// --- microphone side --------------------------------------------------------
// The ES7210's four ADC inputs on the Tab5 are:
//   MIC1 = internal mic 1          MIC3 = AEC reference (the headphone output)
//   MIC2 = internal mic 2          MIC4 = the 3.5mm socket's mic (net HPMIC)
// HPMIC is biased from AUDIO_VDD through R123 and AC-coupled into MIC4P by C154.
//
// M5Unified only brings up MIC1/MIC2: it leaves the MIC3/4 + ADC3/4 clock
// domains off (reg 0x01 = 0x14) and leaves the chip in I2S mode (reg 0x12 =
// 0x00), where MIC3/MIC4 are output on SDOUT2 - a pin this board does not
// connect.  TDM mode puts all four ADCs on SDOUT1, which does reach the P4.
// Verified on hardware: TDM slot 4 carries the headset microphone.
static constexpr uint8_t ES7210_ADDR   = 0x40;   // ES7210 I2C address
static constexpr int     MIC_SLOTS     = 4;      // TDM slots per LRCK frame
static constexpr int     SLOT_INT_MIC1 = 0;
static constexpr int     SLOT_INT_MIC2 = 1;
static constexpr int     SLOT_AEC      = 2;      // unused, kept for reference
static constexpr int     SLOT_HEADSET  = 3;

static i2s_chan_handle_t rx_chan = nullptr;
static m5::mic_config_t  miccfg;
static int16_t slot_buf[record_length * MIC_SLOTS];

enum mic_source_t { MIC_AUTO = 0, MIC_INTERNAL, MIC_HEADSET };
static mic_source_t mic_source = MIC_AUTO;
static int          active_src = 0;              // 0 = internal mics, 1 = headset
static int          auto_score = 0;              // > 0 favours the headset mic
static int          slot_level[MIC_SLOTS] = { 0 };
static bool         playing    = false;

static void es7210_write(uint8_t reg, uint8_t val) {
    M5.In_I2C.writeRegister8(ES7210_ADDR, reg, val, 400000);
}

// M5Unified's own bring-up table for this chip.
static const uint8_t es7210_init[] = {
    0x00, 0x41, 0x01, 0x1f, 0x06, 0x00, 0x07, 0x20, 0x08, 0x10,
    0x09, 0x30, 0x0A, 0x30, 0x20, 0x0a, 0x21, 0x2a, 0x22, 0x0a,
    0x23, 0x2a, 0x02, 0xC1, 0x04, 0x01, 0x05, 0x00, 0x11, 0x60,
    0x40, 0x42, 0x41, 0x70, 0x42, 0x70, 0x47, 0x00, 0x48, 0x00,
    0x49, 0x00, 0x4A, 0x00,
};

// Full (re)initialisation, including the soft reset - safe to call whenever the
// codec has lost its MCLK, e.g. after the speaker has been using it.
 void es7210_setup(void) {
    for (size_t i = 0; i < sizeof(es7210_init); i += 2) {
        es7210_write(es7210_init[i], es7210_init[i + 1]);
    }
    for (uint8_t reg = 0x43; reg <= 0x46; ++reg) es7210_write(reg, 0x1B);  // PGA on, 27 dB
    es7210_write(0x41, 0x70);                       // MICBIAS12 for the internal mics
    es7210_write(0x42, 0x70);                       // MICBIAS34 (unused on this board)
    for (uint8_t reg = 0x47; reg <= 0x4A; ++reg) es7210_write(reg, 0x08);  // per-mic power on
    es7210_write(0x01, 0x00);                       // all MIC/ADC clock domains on
    es7210_write(0x12, 0x02);                       // TDM: all four ADCs out of SDOUT1
    es7210_write(0x4B, 0x00);                       // MIC1/2 bias + ADC + PGA on
    es7210_write(0x4C, 0x00);                       // MIC3/4 bias + ADC + PGA on

    miccfg = M5.Mic.config();  
    rec_data = (typeof(rec_data))heap_caps_malloc(record_size *sizeof(int16_t), MALLOC_CAP_8BIT);
    memset(rec_data, 0, record_size * sizeof(int16_t));

}

void start_i2s(void) {
    if (rx_chan) return;

    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG((i2s_port_t)miccfg.i2s_port,
                                                      I2S_ROLE_MASTER);
    cc.dma_desc_num  = miccfg.dma_buf_count;
    cc.dma_frame_num = miccfg.dma_buf_len;
    if (i2s_new_channel(&cc, nullptr, &rx_chan) != ESP_OK) {
        rx_chan = nullptr;
        return;
    }

    i2s_tdm_config_t tdm = {};
    tdm.clk_cfg.sample_rate_hz = (uint32_t)record_samplerate;
    tdm.clk_cfg.clk_src        = I2S_CLK_SRC_DEFAULT;
    tdm.clk_cfg.mclk_multiple  = I2S_MCLK_MULTIPLE_256;
    // 16-bit data in explicit 16-bit slots, four slots per frame: this keeps TDM
    // channel N in buffer index N (AUTO slot width can give 32-bit slots, which
    // would push slot 4 out of the buffer).
    tdm.slot_cfg.data_bit_width = I2S_DATA_BIT_WIDTH_16BIT;
    tdm.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_16BIT;
    tdm.slot_cfg.slot_mode      = I2S_SLOT_MODE_STEREO;
    tdm.slot_cfg.slot_mask      = (i2s_tdm_slot_mask_t)(I2S_TDM_SLOT0 | I2S_TDM_SLOT1 |
                                                        I2S_TDM_SLOT2 | I2S_TDM_SLOT3);
    tdm.slot_cfg.ws_width       = I2S_TDM_AUTO_WS_WIDTH;
    tdm.slot_cfg.bit_shift      = true;
    tdm.slot_cfg.left_align     = false;
    tdm.slot_cfg.total_slot     = MIC_SLOTS;
    tdm.gpio_cfg.mclk = (gpio_num_t)miccfg.pin_mck;
    tdm.gpio_cfg.bclk = (gpio_num_t)miccfg.pin_bck;
    tdm.gpio_cfg.ws   = (gpio_num_t)miccfg.pin_ws;
    tdm.gpio_cfg.din  = (gpio_num_t)miccfg.pin_data_in;

    if (i2s_channel_init_tdm_mode(rx_chan, &tdm) != ESP_OK ||
        i2s_channel_enable(rx_chan) != ESP_OK) {
        i2s_del_channel(rx_chan);
        rx_chan = nullptr;
    }
}

static void stop_i2s(void) {
    if (!rx_chan) return;
    i2s_channel_disable(rx_chan);
    i2s_del_channel(rx_chan);       // hands MCLK/BCLK/WS back to the speaker
    rx_chan = nullptr;
}

static const char* mic_label(void) {
    if (mic_source == MIC_INTERNAL) return "MIC: internal";
    if (mic_source == MIC_HEADSET)  return "MIC: headset";
    return active_src ? "MIC: auto > headset" : "MIC: auto > internal";
}



// Reads one block of four-channel TDM frames and returns the wanted microphone
// as mono 16-bit samples.  Also records a short-term level per slot, which
// MIC_AUTO uses to decide whether a headset is plugged in.
    bool mic_read(int16_t *out, size_t len) {
    if (!rx_chan) return false;

    size_t got = 0;
    const size_t want = len * MIC_SLOTS * sizeof(int16_t);
    if (i2s_channel_read(rx_chan, slot_buf, want, &got, 100) != ESP_OK) return false;
    const size_t frames = got / (MIC_SLOTS * sizeof(int16_t));
    if (frames == 0) return false;

    /*
    int32_t sum[MIC_SLOTS] = { 0, 0, 0, 0 };
    for (size_t i = 0; i < frames; ++i) {
        for (int c = 0; c < MIC_SLOTS; ++c) {
            int32_t v = slot_buf[i * MIC_SLOTS + c];
            sum[c] += v < 0 ? -v : v;
        }
    }
    for (int c = 0; c < MIC_SLOTS; ++c) slot_level[c] = (int)(sum[c] / (int32_t)frames);
    */
    for (size_t i = 0; i < frames; ++i) {
            out[i] = slot_buf[i * MIC_SLOTS + SLOT_HEADSET];
            mic_buffer[i] = out[i];
    }

    /*
    if (mic_source == MIC_AUTO) {
        // Only change source when one input clearly dominates: a plugged-in
        // headset mic is much louder than the internal mics, while an empty
        // socket leaves MIC4 as a floating input.
        const int internal = slot_level[SLOT_INT_MIC1] > slot_level[SLOT_INT_MIC2]
                             ? slot_level[SLOT_INT_MIC1] : slot_level[SLOT_INT_MIC2];
        const int headset  = slot_level[SLOT_HEADSET];
        if      (headset > 200 && headset > internal + 150) { if (auto_score <  30) ++auto_score; }
        else if (internal > 200 && internal > headset + 150) { if (auto_score > -30) --auto_score; }
        else if (auto_score > 0) --auto_score;
        else if (auto_score < 0) ++auto_score;
        active_src = (auto_score > 0) ? 1 : 0;
    }

    if (active_src == 1) {
        for (size_t i = 0; i < frames; ++i) {
            out[i] = slot_buf[i * MIC_SLOTS + SLOT_HEADSET];
            mic_buffer[i] = out[i] >> 4;
        }
    } else {
        for (size_t i = 0; i < frames; ++i) {
            out[i] = (int16_t)(((int32_t)slot_buf[i * MIC_SLOTS + SLOT_INT_MIC1] +
                                (int32_t)slot_buf[i * MIC_SLOTS + SLOT_INT_MIC2]) >> 1);
        }
    }
    for (size_t i = frames; i < len; ++i) out[i] = out[frames - 1];
    */

    return true;
}


bool get_ES7210_data(void) {

        auto data = &rec_data[rec_record_idx * record_length];
        if (mic_read(data, record_length))  return true;
        else return false;


        /*
        static constexpr int shift = 6;
        auto data = &rec_data[rec_record_idx * record_length];
        if (mic_read(data, record_length)) {
            data = &rec_data[draw_record_idx * record_length];

            for (int32_t x = 0; x < record_length ; ++x) {

              //  M5.Display.writeFastVLine(x, prev_y[x], prev_h[x],
                                            //  TFT_BLACK);
                int32_t y1 = (data[x] >> shift);
                int32_t y2 = (data[x + 1] >> shift);
                if (y1 > y2) {
                    int32_t tmp = y1;
                    y1          = y2;
                    y2          = tmp;
                }
                int32_t y = ((1280) >> 1) + y1;
                int32_t h = ((1280) >> 1) + y2 + 1 - y;

                prev_y[x] = y;
                prev_h[x] = h;
                mic_buffer[x] = data[x] >> 4;
               // M5.Display.writeFastVLine(x, prev_y[x], prev_h[x], WHITE);
            }

           
            if (++draw_record_idx >= record_number) {
                draw_record_idx = 0;
            }
            if (++rec_record_idx >= record_number) {
                rec_record_idx = 0;
            }

            return true;
        }

        else return false;
        */
    

} 