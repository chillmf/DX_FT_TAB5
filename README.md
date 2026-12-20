# DX_FT8_TAB5

![alt text](image.png)




## This is a port of DX_FT8 From the STM32F Board to the Tab5 Board.
The original work was done several
years ago with a great team of collaborators.
Here is a link to the previous work:
https://github.com/chillmf/DX-FT8-Transceiver-Source-Code_V2

Recently a really nice board has become popular, The Stack5 TAB5.
This board uses an ESP32-P4 processor and it has a great display.
Further, it includes a pluggable battery so that the only connection
you need to make is the antenna. This is a true handheld FT8 Rig.

## This will make carrying along on a airline flight easier.

Here is KiCad 3D view of the current PCB Board Design. Please note that the photo shown above is the proof of concept versions of 
the board which included a SGLT5000 Codec. This version worked well but including the Codec really drove up the price for the 
Board Fabrication. 

During commissioning of the first board I found that I could get equally good decoding by using the TAB5 Board Internal 
ES7210 Codec. This reduces the per board price by $20.

![alt text](image-1.png)

Measurement shows that the power output using Barb's ADX Board Design  is right at 400 mWatt
and the Tab5 Built In Battery supports continuous operation for 4 Hours. The ADX Designe supports 
operation from 20 Meters through 10 Meters.

## Here are some photos of the hardware interface between the DF_FT8_TAB5 Board and the TAB5 


                                      
![alt text](image-3.png)

In order to interface the Received Audio from the DX_FT8_TAB5 Board into the TAB5 Internal ES7210 a simple Four Pole 3.5 mm plug is
all that is required as shown above.

## DX_FT8_TAB5 Board Schematic

Heres is a link to the Board Schematic.

[View PDF Document](./Hardware_Details/Schematic_DX_FT8_Si4732_ES7210.pdf)


## Getting Started
To get started you will need to create and store your station data in a file located on an SD Card. Here is an example of the contents
of the file.

![alt text](image-4.png)

You will need to enter your station details in order to make FT8 contacts. Create the file using a basic text editor and save it with
the file name of "StationData.ini.

The Section Marked [Wifi] is required for setting the Tab5 Board Real Time Clock, RTC, via an Internet Connection to a Network Time Protocol Server.

You will certainly will want to set the RTC when you first commission your Tab5 with this application. The last line in this Section,
"WIFI_RTC_SET=OFF", controls the operation of Resetting of the RTC.  When this line is set to WIFI_RTC_SET=ON, the RTC will be
reset each time the application is booted up. The time to set the RTC via your Internet Conneciton can take some time to complete.
When the line is set to "WIFI_RTC_SET=OFF" the resetting of the RTC is bypassed.

## Installing Firmware
Please use this document to guide you on how to install the DC_FT8_TAB5 Firmware:
[View PDF Document](./Firmware/Tab5_Bin_File_Flashing_Instructions.pdf)

And, the current firmware file is included in the same folder in this Repository labelled as "Firmware" and shown below:

![alt text](image-6.png)

## Cheat Sheats
Here is a link to a Document which explains how to use the DX_FT8_TAB5 Application:
[View PDF Document](./Cheat_Sheet/Cheat_Sheet_19_DEC_2026.pdf)

## Finally
To make sure, here is a link to where you may purchase a TAB5 Board
https://shop.m5stack.com/products/m5stack-tab5-iot-development-kit-esp32-p4?srsltid=AY6E961KluqHsX63Bt2POokcOyumqUdvFITcYUvxHY_QF9TUiDgfGGwZ