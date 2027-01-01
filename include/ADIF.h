/*
 * ADIF.h
 *
 *  Created on: Jun 18, 2023
 *      Author: Charley
 */

#ifndef ADIF_H_
#define ADIF_H_

#include <SD.h>

void write_ADIF_Log(void);
void Init_Log_File(void);

void set_Station_Coordinates();

#endif /* ADIF_H_ */
