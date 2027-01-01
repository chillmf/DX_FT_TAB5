
/*
 * ADIF.c
 *
 *  Created on: Jun 18, 2023
 *      Author: Charley
 */
#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>
#include <SPI.h>
#include <SD.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "si5351.h"
#include "button.h"
#include "Display.h"
#include "ADIF.h"
#include "gen_ft8.h"
#include "decode_ft8.h"
#include "main.h"
#include "Geodesy.h"

static char log_rtc_date_string[9];
static char log_rtc_time_string[9];
static char display_rtc_time_string[9];

static char file_name_string[24];

static float Station_Latitude, Station_Longitude;

static File Log_File;

static void make_date(void)
{
  auto dt = M5.Rtc.getDateTime();
  sprintf(log_rtc_date_string, "%04i%02i%02i", dt.date.year,dt.date.month,dt.date.date);
}

void make_time(void)
{
 auto dt = M5.Rtc.getDateTime();
  sprintf(log_rtc_time_string, "%02i%02i%02i", dt.time.hours,dt.time.minutes,dt.time.seconds);
  sprintf(display_rtc_time_string, "%2.2i:%2.2i:%2.2i", dt.time.hours,dt.time.minutes,dt.time.seconds);
  
}

void make_File_Name(void)
{
  make_date();
  sprintf((char *)file_name_string, "%s.adi", log_rtc_date_string);
}

static void write_log_data(char *data)
{
  // Keep the log file open between QSOs instead of opening/closing it for every
  // record (SD open/close is slow and wears the card). Log_File is opened by
  // Open_Log_File()/Init_Log_File(); reopen lazily if it ever goes invalid.
  if (!Log_File) {
    Log_File = SD.open(file_name_string, FILE_APPEND);
    if (!Log_File) return;
  }
  Log_File.println(data);
}

void Open_Log_File(void){

  // The SD card is mounted once at startup by open_stationData_file(). Do not
  // re-run M5.begin() or re-init the SPI/SD bus here: Open_Log_File() is called
  // per QSO and on hour rollover, and the old re-init used hardcoded pins and
  // re-ran the whole M5 stack. Just open (and seed) the log file.
  //
  // Close any previously open handle (on hour rollover the file name changes)
  // and keep the new one open: write_log_data() appends to it without reopening.
  if (Log_File) Log_File.close();
  Log_File = SD.open(file_name_string, FILE_APPEND);
  if (Log_File) {
  
    if (Log_File.size() == 0)
    {
      Log_File.println("ADIF EXPORT");
      Log_File.println("<eoh>");
    }

    // Intentionally NOT closed here: write_log_data() keeps it open.
  }

  }





void Init_Log_File(void)
{
  make_File_Name();
  Open_Log_File();
}



static unsigned num_digits(int num)
{
  // Characters in the formatted integer; a leading '-' counts as one. The old
  // range-table returned 0 for |num| >= 1000, silently dropping the RSL field.
  if (num == 0)
    return 1;
  unsigned count = (num < 0) ? 1 : 0;
  unsigned long n = (num < 0) ? (unsigned long)(-(long long)num) : (unsigned long)num;
  while (n > 0)
  {
    count++;
    n /= 10;
  }
  return count;
}

static const char *trim_front(const char *ptr)
{
  while (isspace((int)*ptr))
    ++ptr;
  return ptr;
}

static unsigned num_chars(const char *ptr)
{
  return (unsigned)strlen(trim_front(ptr));
}

void write_ADIF_Log()
{
  static char log_line[300];
  char freq[10];

  make_time();
  make_date();

  sprintf(freq, "%u.%03u", sBand_Data[BandIndex].Frequency / 1000, sBand_Data[BandIndex].Frequency % 1000);

  int offset = sprintf(log_line, "<call:%1u>%s ", num_chars(Target_Call), trim_front(Target_Call));
  int target_locator_len = num_chars(Target_Locator);
  if (target_locator_len > 0)
    offset += sprintf(log_line + offset, "<gridsquare:%1u>%s ", target_locator_len, trim_front(Target_Locator));
  offset += sprintf(log_line + offset, "<mode:3>FT8<qso_date:%1u>%s ", num_chars(log_rtc_date_string), trim_front(log_rtc_date_string));
  offset += sprintf(log_line + offset, "<time_on:%1u>%s ", num_chars(log_rtc_time_string), trim_front(log_rtc_time_string));
  offset += sprintf(log_line + offset, "<freq:%1u>%s ", num_chars(freq), trim_front(freq));
  offset += sprintf(log_line + offset, "<station_callsign:%1u>%s ", num_chars(Station_Call), trim_front(Station_Call));
  offset += sprintf(log_line + offset, "<my_gridsquare:%1u>%s ", num_chars(Station_Locator), trim_front(Station_Locator));

  int rsl_len = num_digits(Target_RSL);
  if (rsl_len > 0)
    offset += sprintf(log_line + offset, "<rst_sent:%1u:N>%i ", rsl_len, Target_RSL);

  rsl_len = num_digits(Station_RSL);
  if (rsl_len > 0)
    offset += sprintf(log_line + offset, "<rst_rcvd:%1u:N>%i ", rsl_len, Station_RSL);

  int remaining = (int)sizeof(log_line) - offset;
  if (remaining > 0)
    snprintf(log_line + offset, remaining, "<tx_pwr:4>0.5 <eor>");

  write_log_data(log_line);
  if (Auto_QSO) store_logged_CQ_Call(Target_Call);


char received_message[64];
        snprintf(received_message, sizeof(received_message), "%s %s %s", Target_Call, Target_Locator, display_rtc_time_string);
        strncpy(current_message, received_message, sizeof(current_message) - 1);
        current_message[sizeof(current_message) - 1] = '\0';
        update_message_log_display(1);
        display_logged_messages();

}

void set_Station_Coordinates()
{
  LatLong ll = QRAtoLatLong(Station_Locator);
  if (ll.isValid)
  {
    Station_Latitude = ll.latitude;
    Station_Longitude = ll.longitude;
  }
  else
  {
    Station_Latitude = Station_Longitude = 0.0;
  }
}




