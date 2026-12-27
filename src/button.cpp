#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>
#include <Wire.h>
#include "si5351.h"
#include "main.h"
#include "traffic_manager.h"
#include "Process_DSP.h"
#include <SPI.h>
#include <EEPROM.h>
#include <Wire.h>

#include "button.h"
#include "Display.h"
#include "gen_ft8.h"
#include "traffic_manager.h"
#include "decode_ft8.h"
#include "Process_DSP.h"
#include "ADIF.h"
#include "main.h"
#include "PskInterface.h"
#include "autoseq_engine.h"

#define RxSw_PIN 6
#define TxSw_PIN 17

#define CQSOTA 16
#define CQPOTA 17
#define QRPP 18
#define StandardCQ 15
#define FreeText1 19
#define FreeText2 20
#define CQFree 4

#define USB 2

Si5351 si5351;
uint64_t Si4732_freq = 32768;  //clock for si4732

const int button_delay = 5;

uint16_t draw_x, draw_y, touch_x, touch_y;


#define ft8_shift 6.25

uint16_t display_cursor_line;

uint8_t RX_volume;
int RF_Gain;

int FT8_Message_Touch;

int Beacon_On;
int Auto_Sync;
int Auto_QSO;

uint16_t start_freq;
int Arm_Tune;
int Clock_Correction;
int32_t cal_factor = 2000;
int bfo_offset;
int BandIndex;
int Band_Minimum;
int QSO_Fix;
int CQ_Mode_Index;
int Free_Index;
int Map_Index;
int Skip_Tx1;

uint16_t tx, ty;
uint32_t last_touch;



ButtonStruct sButtonData[] = {
    {// button 17 Standard CQ
     /*text0*/ " CQ ",
     /*text1*/ " CQ ",
     /*blank*/ "    ",
     /*Active*/ 0,
     /*Displayed*/ 1,
     /*state*/ 1,
     /*x*/ 0,
     /*y*/ line3,
     /*w*/ button_width,
     /*h*/ button_height},

    {// button 18 CQ SOTA
     /*text0*/ "SOTA",
     /*text1*/ "SOTA",
     /*blank*/ "    ",
     /*Active*/ 0,
     /*Displayed*/ 1,
     /*state*/ 0,
     /*x*/ 100,
     /*y*/ line3,
     /*w*/ button_width,
     /*h*/ button_height},

    {// button 19 CQ POTA
     /*text0*/ "POTA",
     /*text1*/ "POTA",
     /*blank*/ "    ",
     /*Active*/ 0,
     /*Displayed*/ 1,
     /*state*/ 0,
     /*x*/ 200,
     /*y*/ line3,
     /*w*/ button_width,
     /*h*/ button_height},

    {// button 20 CQ QRP
     /*text0*/ "QRP ",
     /*text1*/ "QRP ",
     /*blank*/ "   ",
     /*Active*/ 0,
     /*Displayed*/ 1,
     /*state*/ 0,
     /*x*/ 300,
     /*y*/ line3,
     /*w*/ button_width,
     /*h*/ button_height},
    // Dummy entries to prevent OOB accesses (indices 4..22)
    {// dummy 4
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 5
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 6
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 7
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 8
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 9
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 10
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 11
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 12
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 13
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 14
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 15
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 16
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 17
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 18
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 19
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 20
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 21
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height},
    {// dummy 22
     /*text0*/ "", /*text1*/ "", /*blank*/ "    ", /*Active*/ 0, /*Displayed*/ 0, /*state*/ 0, /*x*/ 0, /*y*/ 0, /*w*/ button_width, /*h*/ button_height}
    };

FreqStruct sBand_Data[NumBands] = {

    {14074,
     "14074"},

    {18100,
     "18100"},

    {21074,
     "21074"},

    {24915,
     "24915"},

    {28074,
     "28074"}};


void transmit_sequence(void)
{
  digitalWrite(RxSw_PIN, HIGH);
  delay(10);
  digitalWrite(TxSw_PIN, LOW);
  delay(10); 
}

void receive_sequence(void)
{
  digitalWrite(TxSw_PIN, HIGH);
  delay(10); 
  digitalWrite(RxSw_PIN, LOW);
  delay(10);
}





void terminate_transmit_armed(void)
{
  ft8_receive_sequence();
}

int testButton(uint8_t index)
{
  if ((draw_x > sButtonData[index].x) && (draw_x < sButtonData[index].x + sButtonData[index].w) && (draw_y > sButtonData[index].y) && (draw_y <= sButtonData[index].y + sButtonData[index].h))
  {
    return 1;
  }
  else
    return 0;
}

int FT8_Touch(int draw_x, int draw_y)
{
  int y_test;

  if (draw_x < 300 && (draw_y > 200 && draw_y < 700) && Beacon_On == 0)
  {
    y_test = draw_y - 200;

    FT_8_TouchIndex = y_test / LINE_HT;
    return 1;
  }
  else
    return 0;
}

int Xmit_message_Touch(int draw_x, int draw_y)
{
  return ((draw_x > 400 && draw_x < 640) && (draw_y > 380 && draw_y < 550));
}

void check_WF_Touch(int draw_x , int draw_y )
{
  if (draw_x < 600 && draw_y < 90)
  {
    display_cursor_line = draw_x;
    cursor_line = display_cursor_line / 2;
    cursor_freq = (uint16_t)((float)(cursor_line + ft8_min_bin) * ft8_shift);
    show_variable(cursor_freq_X , cursor_freq_line, cursor_freq);
  }
}

void set_display_startup_freq(void)
{
  display_cursor_line = 224;
  cursor_line = display_cursor_line / 2;
  cursor_freq = (uint16_t)((float)(cursor_line + ft8_min_bin) * ft8_shift);
  show_variable(cursor_freq_X , cursor_freq_line, cursor_freq);
}


void display_Free_Text(void)
{

  M5.Display.setTextSize(3);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);

  M5.Display.setCursor(100, line4 + 20);
  M5.Display.write(Free_Text1, 14);

  M5.Display.setCursor(100, line5 + 20);
  M5.Display.write(Free_Text2, 14);
  
}

void reset_buttons(int btn1, int btn2, int btn3, const char *button_text)
{
  sButtonData[btn1].state = 0;
  drawButton(btn1);
  sButtonData[btn2].state = 0;
  drawButton(btn2);
  sButtonData[btn3].state = 0;
  drawButton(btn3);
  sButtonData[4].text0 = button_text;
  drawButton(4);
}

void update_CQFree_button()
{
  sButtonData[CQFree].state = 0;
  drawButton(CQFree);
}

void erase_Cal_Display(void)
{
  clear_reply_message_box();
  M5.Display.fillRect(0, 100, 600, 280, TFT_BLACK); // move tune to left hand pane
  erase_CQ();
  for (int i = 11; i < 23; i++)
    sButtonData[i].Active = 0;
}


void Set_Cursor_Frequency(void)
{
  cursor_freq = (uint16_t)((float)(cursor_line + ft8_min_bin) * ft8_shift);

  show_variable(670, cursor_freq_line, cursor_freq);
}

const uint64_t F_boot = 11229600000ULL;

  void start_Si5351(void)
{
  si5351.init(SI5351_CRYSTAL_LOAD_0PF, 26000000, 0);
  //si5351.init(SI5351_CRYSTAL_LOAD_0PF, 25000000, -3600000);
  si5351.drive_strength(SI5351_CLK0, SI5351_DRIVE_8MA);
  si5351.drive_strength(SI5351_CLK1, SI5351_DRIVE_2MA);
  si5351.drive_strength(SI5351_CLK2, SI5351_DRIVE_2MA);
  si5351.set_freq(F_boot, SI5351_CLK1);
  delay(10);
  si5351.output_enable(SI5351_CLK1, 1);
  delay(20);
  si5351.set_freq(Si4732_freq * 100U, SI5351_CLK1);
}


void init_RxSW(void){
    pinMode(RxSw_PIN, OUTPUT);
    digitalWrite(RxSw_PIN, LOW); // Start with the relay open/de-energized
    Serial.println("RxSw_PIN");
    delay(10);
    pinMode(TxSw_PIN, OUTPUT);
    digitalWrite(TxSw_PIN, HIGH);
    Serial.println("TxSw_PIN");
    delay(10);
}

void FT8_Sync(void)
{
	start_time = millis();
	ft8_flag = 1;
	FT_8_counter = 0;
	ft8_marker = 1;
   WF_counter = 0;
}