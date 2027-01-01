#ifndef SSB_RECEIVER_H
#define SSB_RECEIVER_H

#include <Arduino.h>

void initSi4732SSB(uint16_t initialFreqKHz);
void set_SI4732_Volume(uint8_t volume);
void tuneSi4732_M5I2C(uint16_t freqKHz, uint8_t sideband);

#endif // SSB_RECEIVER_H