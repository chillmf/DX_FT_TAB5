/*
 * WF_Table.h
 *
 *  Created on: Dec 25, 2018
 *      Author: user
 */

#ifndef WF_TABLE_H_
#define WF_TABLE_H_

#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>

// True 24-bit RGB888 palette (0xRRGGBB) for M5GFX uint32_t functions
const uint32_t WFPalette[17] = {
    0x000000, // 0:  Black (noise floor)
    0x000020, // 1:  Midnight Blue
    0x000060, // 2:  Deep Blue
    0x0000B0, // 3:  Medium Blue
    0x0040FF, // 4:  Bright Blue
    0x00A0FF, // 5:  Sky Blue
    0x00FFFF, // 6:  Cyan
    0x00FF80, // 7:  Spring Green
    0x00FF00, // 8:  Pure Green
    0x80FF00, // 9:  Lime / Chartreuse
    0xFFFF00, // 10: Yellow
    0xFFC000, // 11: Gold / Amber
    0xFF8000, // 12: Orange
    0xFF3000, // 13: Red-Orange
    0xFF0000, // 14: Pure Red
    0xFF60B0, // 15: Hot Pink / Magenta peak
    0xFFFFFF  // 16: White (strongest FT8 trace)
};


const int marker_line_colour_index = 16; // GRAY index in WFPalette

#endif /* WF_TABLE_H_ */

