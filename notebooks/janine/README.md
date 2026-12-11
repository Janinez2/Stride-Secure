# Lab Notebook

## Aug 29th
Objective: Start brainstorming project ideas

Work Done: Created a shared doc with my group to brainstorm possible project ideas. These are the ideas we ended up with:
    - Text to braille for the blind
    - ASL gloves to translate ASL to English
    - Optimized walking cane for visually impared indivduals
    - Bike helmet with crash detection
    - Sleep disorder detector

## Sept 2th
Objective: Write RFAs and pick a project

Work Done: We stared to write RFAs for the ASL Gloves and Sleep Disorder project ideas.

## Sept 8th
Objective: Meet Stride Secure team

Work Done: After the team proposed their project in the class, we emailed the team to express our interest in working with them. 

## Sept 9th
objective: Select a project and submit an RFA

Work Done: We spoke to an MBA student on the Stride Secure team to discuss our compatibility with their team. We also wrote an RFA for the project approval that was due the next day. 

## Sept 14th - Sept 18th
Objective: Meet with TA and start project proposal

Work Done: We meet with our TA for the first time to discuss our project proposal and the soldering assignment. We also started writting the project proposal. I made a preliminary block diagram based on the functionality the Stride Secure team was requesting. I also worked on writting the different subsystems and editing for the other sections.

<img src="Proposal_Block_Diagram.png" width="600">

## Sept 21st - Sept 26th 
Objective: Write a team contract and brainstorm components needed for the project

Work Done: We wrote a team contract with the provided example as a template for formatting. I mainly helped with editing since I agreeded with rules Nick and Harrison came up with.

For component selection, we brainstormed which components would be needed to execute the functionality the Stride Secure team would like. For these we also wanted to outline which features would be possible to execute in one semester. Some of the components we brainstorm are:
    - Microcontroller
    - Battery: ideally rechargable
    - Proximity Sensor (can be off-board and wired)
    - IMU
    - Bluetooth transmitter & receiver
    - Speaker - speech based reminders, needs to be good enough to play a speech signal coherently; Likely need an amplifier
    - LEDs - just glue into holes in housing, wire to PCB
    - Buttons

## Oct 2nd 
Objective: Write a design document

Work Done: We used the project proposal as an outline for the document and the example given by the class as a reference. I mainly worked on the visual aid, block diagram, and subsystem requirements. 

<img src="design_block_diagram.png" width="600">

## Oct 7th 
Objective: Present Design Review and set up a github repo

Work Done: Presented for the design review in the morning. Later in the day I set up a github repo for our code base.

## Oct 13th 
Objective: Code for the breadboard demo

Work Done: I borrowed a Arduino DUE to run the code for the breadboard demo. We just got a breadboard, led and proxity sensor. The further away the proximity sensor reads the faster the led is programmed to flash. The code was done in Arduino IDE for simplicity and reliability in case the vscode extensions was missing some packages needed to program the Arduino DUE. The code was set to print the distances read to the terminal. 

This is the breadboard setup and the distances are printed in my terminal in the background:
<img src="breadboard_demo.PNG" width="600">

## Oct 19th 
Objectives: The goal is to clean up the breadboard demo code in VScode.

Work Done: Migrated code from Arduino IDE to function on VScode with the arduino extension. There were some configuration issues that I was not initally familiar with. I needed to install an the Arduino Community Edition and the Arduino CLI. I also needed add the path of the CLI to the arduino.json file to enable verifying and uploading code to the Arduino DUE.

## Oct 20th
Objective: Develop a mobile app that can connect to the device

Work Done: I had AI walk me through how to setup a mobile app for both android and IOS based phones. For a mobile app AI suggested to create a native mobile app which ended up installing the base code in the BleControl folder. However I realized that I do not have access to software required to publish the app for an IOS phone. For publishing code for IOS I would need Xcode which is only available on a macos laptop or through a $99/year subscription. I have a windowsOS laptop and I also do not have an Android phone to test the app with, so I decided to switch to a React based website hosted on Github Pages. The web app was created using Vite using the suggestion AI gave me. Github pages allows me to host the page for free and it makes the app accessible through a mobile device and through a laptop. The only small caveat to this is that the website needs to accessed through a bluetooth browser on a phone which usually requires a user to download a specific app like BlueFly. The website is not set up so that App.tsx resders the metrics dashboard and ble.ts manages BLE communication.

I also added KiCAD files to the repo for the rest of the Stride Secure team to reference. 

## Nov 1st 
Objective: Read data from IMU and Proximity sensor, and transmit data to mobile app.

Work Done: Soldered Arduino Nano 33 IoT dev board and started reading data from the IMU and proximity sensor. To set the threshold for tilt angle, the threshold is decided in degrees as sin(30 deg) = 0.5 to get the acceleration threshold. Added average distance metrics and over threshold count to the firmware and web app. The average distance is calculated by keeping a running total and running count of how many distance measurements have been taken. The total is divided by the count to get the average distance. This is specifically to save memory on the arduino and for computational efficiency. Rather than keep a whole table of measurements to continuously check, this saves memory by maintaining two variables and executing low cost calculations. The sudo code is outlined below.

```
// Running distance statistics for valid sensor readings.
double distanceSumCm = 0.0;
unsigned long distanceSampleCount = 0;

/*
.
. other code
.
*/

void Loop(){
/*...*/
double averageDistanceCm = distanceSampleCount > 0
    ? distanceSumCm / distanceSampleCount
    : -1.0;
/*...*/
}
```
I also added a tilt status. Based on the imu acceleration data that results in the tilt I can display the angle of the walker to the user on the web app. If the angle is beyond the set 30 degree thresholds then the tilt status will be marked as "too forward", "too backward", "too right", or "too left". The code for this is shown below.

```
const char* imuData(){
  IMU.readAcceleration(x, y, z);

  const char* status = "Level";
  if (y > plusThreshold) {
    status = "Too backward";
  } else if (y < minusThreshold) {
    status = "Too forward";
  } else if (x < minusThreshold) {
    status = "Too right";
  } else if (x > plusThreshold) {
    status = "Too left";
  }

  if (y > plusThreshold || y < minusThreshold ||
      x < minusThreshold || x > plusThreshold) {
    Serial.println(status);
    digitalWrite(tiltPin, HIGH);
    delay(10);
    digitalWrite(tiltPin, LOW);
  }
  return status;
}
```

## Nov 10th:
Objective: Add threshold setting and fall detection

Work Done: Using copilot, I added a threshold setting feature in the web app. The default threshold is set to 40 in the firmware code, but it can now be adjusted by the user via the web app. Also using copilot I added fall detection that detects a fall if acceleration is above 0.5Gs. Realistically a user and walker will never be in complete free fall at 1G so I choose to reduce the threshold for the fall detection. I also changed some of the app.css file to make the colors uniform and standard across the website. 

## Nov 17th
Objective: Data validation and analytics updates

Work Done: I had copilot added a csv export function so that a physical therapist can export collected data for further analysis. I also added tilt to be part of fall detection, so if the walker is tilted past a certain angle the user will be alerted to a fall even if the acceleration is below 0.5G. 

## Nov 18th
Objective: Solder components to the PCB 

Work Done: We soldered all surface mount components to the PCB, but did not have all through hole components to finish soldering on the same day. The components that were missing were the female connectors and banana connectors. The pcb had layouts for tip jack connectors, but we need banana connectors so Nick is ordering some.

## Nov 29th
Objective: Start Mock Presentation slides and Final Paper

Work Done: I added a few bullet points to the slides covering software content. I also added screenshots of the walker data that can be collected as a csv and of the web app. I started the final paper by making sure the formatting matched the rubric requirements. I also updated the cost section with updated part numbers, quantities, and the resulting prices.

## Nov 30th
Objective: Mock presentation and finish soldering all through hole components to the primary PCB.

Work Done: In the morning Nick and I presented for our Mock Presentation. Later in the Day Nick and I soldered female connectors and a usb connector to the primary PCB. We also soldered the surface mount components to the secondary PCB that arrived a day before fall break. While checking the primary PCB for connections, part of the board wasn't getting power so we debugged the board for a bit. It turned out to be an inductor that had poor connection. This was fixed with some quick soldering. We did not finish soldering the secondary board through hole components, but the power system onboard was working good.

## Dec 1st
Objective: Finish soldering through hole components to the secondary PCB and begin programming the pcbs.

Works Done: I soldered the remaining through hole components on the secondary PCB. The pcbs can be powered with the UCB providing DC voltage and I tried to connect to the pcbs to program the boards. While doing so I could not get a COM on my laptop for the secondary board to connect to. This means by laptop is not able to recongize the ESP32S3 as a device it is connected to. It is not an issue of the cable used to connect my laptop and the board since I have previously used it to program other devices. Upon further inspection of the board and the PCB schematic in KiCAD I noticed that the en pin for the ESP32S3 is floating and has no connection. I brought this up to my partners and we tried to manually enable the microcontroller with wired connections to the enable pin and IO0 pin needed for programming the ESP32S3. This was unsucessful and I was still not able to get a COM on my laptop for the device. I also can't get a COM for the Primary PCB. We debugged the board more and the programming pins were flipped on the PCB so we cannot program the Primary PCB either.

For going forward before our final demo I would like to change the distance threshold settings to be a set distance from the walker and a standard deviation that can be set to provide a range of distances the user can be from. I also want to add an on/off feature with the onboard buttons so that the user can turn the device on and off. Nick is planning to solder the banana jack connectors to the Secondary PCB and test undervoltage lock out on the BMS after the Mock demo.

If we design another PCB in the future I would add a reset button to reset the microcontroller for programming, a status light to show if the board is getting power, and check all the programming pins in depth to ensure programming the chip is possible.

## Dec 3th
Objective: The goal is to add button to turn the device on/off and add program the board to show the current volume on the LEDs. Also integrate the dev board (arduino) to work in the walker.

Work Done: We tried to integrate with the walker, the proximity sensor wasn't working, so we bought a new one at the Supply Shop (RCWL-1601). I was not able to see the distance reading on the webpage. The distance readings would spike and alternate throug 32 cm, 56cm, and 16 cm. These numbers weren't exact, but it would continously cycle through them even if there was not an object to detect. The bluetooth transmissions also stopped working, but they were working previously. I think ECEB is cursed and I ended up taking a break from it for a few hours to work on a different class. 

When debugging the issues later in the day I flashed the arduino with code from september in Arduino IDE to see if it is a hardware issue with the sensors or a software issue. I am able to get accurate distance readings so, it is a software issue. I was not able to find a specific line of code that was causing the data transmission issues, but as far as I could debug it was an issue with the delay that the proximity sensor uses to wait for detecting distance to a user. This delay was causing the data transmission to be delayed or not transmitted at all. I ended up branching from a previous commit in testing branch to make the debug branch that I knew the features were working from and slowly added all the features back in. To fix the transmission issue I used a different delay its delayMicroseconds(10) instead of just delay(10). 

![alt text](onboard_wiring.png)

After fixing the proximity detection and BLE transmissions I needed to add fall detection back to the firmware and the distance threshold setting feature in the web app. After adding the two features back I changed the led flashing for the distance alerts to use two led on one side of the walker and for the imu/tilt/fall alerts to flash the other two leds. The mechanical housing with the LEDs and the buttons is shown in the photo above. I also added functionality for the top push button to turn the device on and off. Since the device is currently being powered by a power bank and usb cord I can't add the button between the circuit to turn the arduino on and off, but I did make the button turn on and off all sensing and bluetooth transmissions. Some of the code implementing this is shown below in the left picture. The device is able to automatically reconnect with the web app after disconnecting. There was a small issue with turning on and off the BLE transmissions since each time the device starts up it registers the data packets and commands as services that the web app as access to. When the transmissions stop it needs to reregister the services again, but it thinks it already has, so that was a change I need to adjust to the BLE transmissions. The on/off button is a toggle so it was easy to set the high state as on and low state as off. Most of this code was generated by AI for the sake of time. It generated the code based on specifications I 
gave it.

I also wired all the components to the arduino nano in the mechanical housing and it can be seen in the picture on the right below.
<img src="ble_power_code.png" width="400"><img src="onboard_wiring.png" width="400">

## Dec 4th
Objective: Finish adding functionality and go do final demo.

Work Done: I needed to add the volume control buttons and the volume level with the four led on top of the device. Since the button is a toggle I set the volume to register an increase or decrease when there is a bit change. The code is shown in the left photo below. The middle button on the device is used to indicate volume up and the lower button is used to idicate volume down. When the volume up button is pressed it increasingly flashes more leds and just flashes all four if its at the maximum already. The opposite is set for the volume down button and the code to implement this is in the right photo below. The logic to check for a bit change was done with AI. 

<img src="vol_logic_code.png" width="400"><img src="vol_led_code.png" width="250">

For final demo I made sure software was properly flashed on the device and the web app was ready for demo. 

## Dec 6th 
Objective: Finish slides for final presentation

Work done: I added more information to the processing subsystem slides and updated parts for the block diagram. During the mock presentation we were given feedback that the software and power slide were a bit busy so we split up the information onto multiple slides. 

## Dec 9th
Objective: Final Paper

Work Done: I finished the cost section and work on the design section. Mainly updating the processing subsystem and updating other subsystems to match our final results.
