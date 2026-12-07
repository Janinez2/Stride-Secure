# Lab Notebook

## Date - RFA

## Date - Project Proposal

## Date - Component Selection

## date - Team Contract

## Date - Design Document

## Date - Design Review

## Date - Github Setup

## Oct 14th - Breadboard Demo

## Oct 19th 
Objectives: The goal is to clean up the breadboard demo code in VScode.

Work Done: Migrated code from Arduino IDE to function on VScode with the arduino extension. There were some configuration issues that I was not initally familiar with. I needed to install an the Arduino Community Edition and the Arduino CLI. I also needed add the path of the CLI to the arduino.json file to enable verifying and uploading code to the Arduino DUE.

## Nov 1st 
Objective: Read data from IMU and Proximity sensor, and transmit data to mobile app.

Work Done: Soldered Arduino Nano 33 IoT dev board and started reading data from the IMU and proximity sensor. To set the threshold for tilt angle, the threshold is decided in degrees as sin(30 deg) = 0.5 to get the acceleration threshold 

## Nov 9th:
Objective: Add threshold setting and fall detection

Work Done:

## Nov 17th
Objective: data validation and analytics updates

Work Done: added csv export function, tested imu data for fall detection function. 

## Nov 29th
Objective: make Mock Presentation slides

Work Done: added bullets to software slides and 

## Dec 1st
Objective: program the pcbs

Works Done:
debugged the pcb found ou tht en pin is floating, it shouldn't be. 
- need to add walking speed average and current
- adjust threshold stuff for proper walker use and standard deviation
- on/off button tentative (test pls)
- speaker (test pls)

- solder and test lock out after mock demo


future work:
- add reset button
- wire en pin, IO0 pin and double check thr programming pins
- add on off status light
- add programming light?

## Dec 2th
objective: add button on off stuff and add volume led controls change the 

Works Done: 
