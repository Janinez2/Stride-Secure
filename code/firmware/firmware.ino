#include <Arduino_LSM6DS3.h>
#include <ArduinoBLE.h>
#include <math.h>

// ----------------------------
// Pin assignments
// ----------------------------
const int trigPin = A1;
const int echoPin = A0;
#define led1 7
#define led2 8
#define led3 9
#define led4 10
const int ledPin = LED_BUILTIN;
#define powerButton 6
#define volUpButton 5
#define volDownButton 4

// ----------------------------
// IMU initializaiton
// ----------------------------
float x, y, z;
float plusThreshold = 0.5, minusThreshold = -0.5;   //sin(15 degrees) = 0.2588, sin(30 deg) = 0.5

// ----------------------------
// BLE UUIDs
// ----------------------------
const char* SERVICE_UUID =
    "12345678-1234-5678-1234-56789abcdef0";

const char* COMMAND_UUID =
    "12345678-1234-5678-1234-56789abcdef1";

const char* TELEMETRY_UUID =
    "12345678-1234-5678-1234-56789abcdef2";

const char* THRESHOLD_UUID =
    "12345678-1234-5678-1234-56789abcdef3";

// ----------------------------
// BLE service and characteristics
// ----------------------------
BLEService deviceService(SERVICE_UUID);

BLEStringCharacteristic commandCharacteristic(
    COMMAND_UUID,
    BLEWrite,
    32
);

BLEStringCharacteristic telemetryCharacteristic(
    TELEMETRY_UUID,
    BLENotify,
    128
);

BLEStringCharacteristic thresholdCharacteristic(
    THRESHOLD_UUID,
    BLEWrite,
    32  // 32 bits enough for double and triple digits?
);

// for main code
unsigned long lastTelemetryTime = 0;

// Running distance statistics for valid sensor readings.
float distanceSumCm = 0.0;
unsigned long distanceSampleCount = 0;
unsigned long distanceOverCount = 0;
float distanceThreshold = 25;
float distancestd = 15;

// for volume controls
int currentVol = 0;
const int minVol = 0;
const int maxVol = 4;

struct ButtonState {
  bool stableState = HIGH;
  bool lastReading = HIGH;
  unsigned long lastChange = 0;
};

ButtonState upButton;
ButtonState downButton;

const unsigned long debounceTime = 30;



// ----------------------------
// Sensor readings
// ----------------------------
float proxData(){
  // Send an ultrasonic pulse.
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Measure the echo duration.
  long duration = pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) {
    Serial.println("No object detected");
  } else {
    // Speed of sound: approximately 0.0343 cm/us.
    float distance = duration * 0.0343 / 2.0;

    if (distance > distanceThreshold) {  //anything greater than 40cm makes led flash
      int rate = map((int)distance, 40, 200, 500, 10);  // from range of 40cm-200cm, respectively flash at a rate of 500ms-10ms intervals
      rate = constrain(rate, 10, 500);

      digitalWrite(led1, LOW);
      digitalWrite(led2, LOW);
      delay(rate);
      digitalWrite(led1, HIGH);
      digitalWrite(led2, HIGH);
      delay(rate);
      digitalWrite(led1, LOW);
      digitalWrite(led2, LOW);
    }

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");
    return distance;
  }

  return -1.0;
}

const char* imuData(){
  if (!IMU.accelerationAvailable()) {
    return "No IMU data";
  }

  IMU.readAcceleration(x, y, z);
  

  // The former -Y "Too forward" pose is now level; Z measures forward/back tilt.
  const char* status = "Level";
  if (z > plusThreshold) {
    status = "Too backward";
  } else if (z < minusThreshold) {
    status = "Too forward";
  } else if (x < minusThreshold) {
    status = "Too right";
  } else if (x > plusThreshold) {
    status = "Too left";
  } else if (y > minusThreshold) {
    status = "Too backward";
  }

  if (z > plusThreshold || z < minusThreshold ||
      x < minusThreshold || x > plusThreshold ||
      y > minusThreshold) {
    Serial.println(status);
    digitalWrite(led3, HIGH);
    digitalWrite(led4, HIGH);
    delay(10);
    digitalWrite(led3, LOW);
    digitalWrite(led4, LOW);
  }

  return status;
}

// ----------------------------
// LED handler
// ----------------------------
void handleCommand(String command) {
    command.trim();

    if (command == "LED_ON") {
        digitalWrite(ledPin, HIGH);
        Serial.println("LED turned ON");
    }
    else if (command == "LED_OFF") {
        digitalWrite(ledPin, LOW);
        Serial.println("LED turned OFF");
    }
    else {
        Serial.print("Unknown command: ");
        Serial.println(command);
    }
}

void setThreshold(String value){
  if (value.length() == 0){ return;}

  distanceThreshold = value.toFloat();
}

bool buttonChanged(int pin, ButtonState &button) {
  bool reading = digitalRead(pin);

  if (reading != button.lastReading) {
    button.lastChange = millis();
    button.lastReading = reading;
  }

  if (millis() - button.lastChange >= debounceTime) {
    if (reading != button.stableState) {
      button.stableState = reading;
      return true;
    }
  }

  return false;
}

void setVolume(){

  if(currentVol == 1){
    digitalWrite(led1, LOW);
    delay(2);
    digitalWrite(led1, HIGH);
    delay(200);
    digitalWrite(led1, LOW);
  }
  else if(currentVol == 2){
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    delay(2);
    digitalWrite(led1, HIGH);
    digitalWrite(led2, HIGH);
    delay(200);
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
  }
  else if(currentVol == 3){
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);
    delay(2);
    digitalWrite(led1, HIGH);
    digitalWrite(led2, HIGH);
    digitalWrite(led3, HIGH);
    delay(200);
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);
  }
  else if(currentVol == 4){
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);
    digitalWrite(led4, LOW);
    delay(2);
    digitalWrite(led1, HIGH);
    digitalWrite(led2, HIGH);
    digitalWrite(led3, HIGH);
    digitalWrite(led4, HIGH);
    delay(200);
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);
    digitalWrite(led4, LOW);
  }
  else{
    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);
    digitalWrite(led4, LOW);
  }

}

//BLE controls

bool bleActive = false;
bool imuActive = false;
bool systemActive = false;
bool serviceConfigured = false;

bool startBLE() {
  if (!BLE.begin()) {
    Serial.println("BLE initialization failed!");
    return false;
  }

  BLE.setLocalName("Nano 33 IoT");
  

  if(!serviceConfigured){
    deviceService.addCharacteristic(commandCharacteristic);
    deviceService.addCharacteristic(telemetryCharacteristic);
    deviceService.addCharacteristic(thresholdCharacteristic);
    
    

    serviceConfigured = true;
  }
   
  BLE.setAdvertisedService(deviceService);
  BLE.addService(deviceService);
  

  telemetryCharacteristic.writeValue(
    "{\"distance_cm\":-1,\"average_cm\":-1,\"tilt_status\":\"No IMU data\",\"over_count\":0}"
  );

  BLE.advertise();

  bleActive = true;
  Serial.println("BLE advertising started");

  return true;
}

void stopBLE() {
  BLE.end();
  serviceConfigured = false;
  bleActive = false;

  Serial.println("BLE stopped");
}

//system activation and deactivation

bool activateSystem() {
  Serial.println("Activating Stride-Secure");

  if (!IMU.begin()) {
    Serial.println("IMU initialization failed");
    return false;
  }

  imuActive = true;

  if (!startBLE()) {
    IMU.end();
    imuActive = false;
    return false;
  }

  systemActive = true;
  lastTelemetryTime = millis() - 500;

  return true;
}

void deactivateSystem() {
  Serial.println("Deactivating Stride-Secure");

  if (bleActive) {
    stopBLE();
  }

  if (imuActive) {
    IMU.end();
    imuActive = false;
  }

  digitalWrite(trigPin, LOW);
  digitalWrite(led1, LOW);
  digitalWrite(led2, LOW);
  digitalWrite(led3, LOW);
  digitalWrite(led4, LOW);

  systemActive = false;
}


// ----------------------------
// Setup
// ----------------------------
void setup() {
    Serial.begin(9600);

    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);
    pinMode(led1, OUTPUT);
    pinMode(led2, OUTPUT);
    pinMode(led3, OUTPUT);
    pinMode(led4, OUTPUT);
    pinMode(ledPin, OUTPUT);

    pinMode(powerButton, INPUT_PULLUP);
    pinMode(volUpButton, INPUT_PULLUP);
    pinMode(volDownButton, INPUT_PULLUP);

    digitalWrite(ledPin, LOW);

    // // Register BLE characteristics with service once
    // deviceService.addCharacteristic(commandCharacteristic);
    // deviceService.addCharacteristic(telemetryCharacteristic);
    // deviceService.addCharacteristic(thresholdCharacteristic);

    // Initialize button state tracking
    upButton.stableState = digitalRead(volUpButton);
    upButton.lastReading = upButton.stableState;

    downButton.stableState = digitalRead(volDownButton);
    downButton.lastReading = downButton.stableState;

    Serial.println("Stride-Secure ready");
}

// ----------------------------
// Main loop
// ----------------------------


void loop() {
  bool powerButtonEnabled = (digitalRead(powerButton) == LOW);

  if (powerButtonEnabled && !systemActive) {
    activateSystem();
  }

  if (!powerButtonEnabled && systemActive) {
    deactivateSystem();
  }

  //system off
  if(!systemActive) 
    return;


  //BLE processing
  BLE.poll();

  // Check for commands from the mobile app
  if (commandCharacteristic.written()) {
    String command = commandCharacteristic.value();
    handleCommand(command);
  }

  // Check for threshold adjustments from the mobile app
  if (thresholdCharacteristic.written()){
    String value = thresholdCharacteristic.value();
    setThreshold(value);
  }

  // ----------------------------
  // Volume / threshold buttons
  // ----------------------------

  if (buttonChanged(volUpButton, upButton)) {
    currentVol ++;

    if (currentVol > maxVol){
      currentVol = maxVol;
    }

    setVolume();
  }

  if (buttonChanged(volDownButton, downButton)) {
    currentVol --;

    if (currentVol < minVol){
      currentVol = minVol;
    }

    setVolume();
  }

  
  // Send sensor data every 500 ms
  if (millis() - lastTelemetryTime >= 500) {

    lastTelemetryTime = millis();

    const char* tiltStatus = imuData();
    float distance = proxData();

    if (distance >= 0.0) {
      distanceSumCm += distance;
      distanceSampleCount++;

      if (distance > 40.0) {
        distanceOverCount++;
      }
    }

    double averageDistanceCm = distanceSampleCount > 0
      ? distanceSumCm / distanceSampleCount
      : -1.0;

    char payload[128];

    snprintf(
      payload,
      sizeof(payload),
      "{\"distance_cm\":%.1f,\"average_cm\":%.1f,\"tilt_status\":\"%s\",\"over_count\":%lu}",
      distance,
      averageDistanceCm,
      tiltStatus,
      distanceOverCount
    );

    if (bleActive && BLE.connected()) {
      telemetryCharacteristic.writeValue(payload);

      Serial.print("Transmitting: ");
      Serial.println(payload);
    }
  }

}
