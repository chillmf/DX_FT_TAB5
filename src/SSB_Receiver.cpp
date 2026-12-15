#include <Arduino.h>
#include <Wire.h>
#include <SI4735.h>
#include <patch_ssb_compressed.h> // Included in PU2CLR SI4735 library
#include "SSB_Receiver.h"
#include <M5Unified.h>

#define SI4732_RESET_PIN 16
#define USB_MODE 2        // 1 = LSB, 2 = USB
#define SSB_BW_3KHZ 2    // 0=1.2k, 1=2.2k, 2=3.0k, 3=4.0k, 4=500Hz, 5=1.0k

SI4735 rx;

const uint16_t size_content = sizeof(ssb_patch_content);
const uint16_t cmd_0x15_size = sizeof(cmd_0x15);

void set_SI4732_Volume(uint8_t volume){
    rx.setVolume(volume);
}


void initSi4732SSB(uint16_t initialFreqKHz) {
  // 1. Auto-detect Si4732 I2C address (0x11 or 0x63 depending on SENB pin)
  int16_t si4732Addr = rx.getDeviceI2CAddress(SI4732_RESET_PIN);
  if (si4732Addr == 0) {
    Serial.println("Error: Si4732 not found on I2C bus.");
    return;
  }

  // 2. Power up in AM mode, Analog Audio (routes audio to Pin 1 LOUT), External RCLK
  rx.setup(SI4732_RESET_PIN, 0, POWER_UP_AM, SI473X_ANALOG_AUDIO, XOSCEN_RCLK);
  delay(50);

  // 3. Load the compressed SSB patch into Si4732 RAM
  rx.setI2CFastModeCustom(500000); // Speed up patch upload over I2C
  rx.loadCompressedPatch(ssb_patch_content, size_content, cmd_0x15, cmd_0x15_size, SSB_BW_3KHZ);
  rx.setI2CFastModeCustom(100000); // Restore standard 100 kHz I2C speed
  delay(50);

  // 4. Configure 3 kHz bandwidth and sideband cutoff filter
  // For bandwidths > 2 kHz (like 3 kHz), set sideband cutoff filter to 1
  rx.setSSBAudioBandwidth(SSB_BW_3KHZ);
  rx.setSSBSidebandCutoffFilter(0);
  rx.setSSBAutomaticVolumeControl(1); // Enable AVC
  rx.setSSBDspAfc(1);                 // Disable AM carrier tracking AFC for SSB

  // 5. Tune to desired frequency in USB mode (e.g., 14074 kHz for 20m FT8)
  // Parameters: minFreq, maxFreq, initialFreq, stepKHz, sideband
  rx.setSSB(14000, 29000, initialFreqKHz, 1, USB_MODE);
  rx.setSSBBfo(-80); // Set BFO offset in Hz (adjust if external clock has slight ppm error)
  rx.setVolume(63); // Max analog output level (0–63) to feed your codec
}

void tuneSi4732_M5I2C(uint16_t freqKHz, uint8_t sideband) {
    uint8_t sbFlag = (sideband == 2) ? 0x80 : 0x40; // 0x80 = USB, 0x40 = LSB
    uint8_t tuneArgs[5] = {
        sbFlag,
        (uint8_t)(freqKHz >> 8),
        (uint8_t)(freqKHz & 0xFF),
        0x00, 0x00
    };
    M5.In_I2C.writeRegister(0x11, 0x40, tuneArgs, 5, 400000);
}
