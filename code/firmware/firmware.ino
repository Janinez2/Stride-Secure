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

const float fallTiltThresholdDegrees = 60.0f;
const float freeFallThresholdG = 0.5f;
const float impactThresholdG = 2.5f;
const float rotationThresholdDps = 180.0f;
const unsigned long fallSequenceWindowMs = 1000;
const unsigned long rotationWindowMs = 500;
const unsigned long fallAlertDurationMs = 5000;

bool hasAccelerationSample = false;
bool freeFallInProgress = false;
bool highRotationRecently = false;
bool tiltWarningActive = false;
float tiltDegrees = -1.0f;
unsigned long freeFallStartedAt = 0;
unsigned long highRotationAt = 0;
unsigned long fallDetectedUntil = 0;
const char* tiltStatus = "No IMU data";
bool fallDetected = false;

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
    192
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
unsigned long distanceOutOfRangeCount = 0;
float targetDistanceCm = 25.0f;
float distanceStdDevCm = 15.0f;
float lastDistanceCm = -1.0f;
unsigned long distanceFlashIntervalMs = 500;
unsigned long lastDistanceFlashAt = 0;
bool distanceLedsOn = false;
bool distanceWarningActive = false;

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

float minimumDistanceCm() {
  return fmaxf(0.0f, targetDistanceCm - distanceStdDevCm);
}

float maximumDistanceCm() {
  return targetDistanceCm + distanceStdDevCm;
}

bool isDistanceOutOfRange(float distance) {
  return distance < minimumDistanceCm() ||
    distance > maximumDistanceCm();
}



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

    if (isDistanceOutOfRange(distance)) {
      int rate = map((int)distance, 40, 200, 500, 10);  // from range of 40cm-200cm, respectively flash at a rate of 500ms-10ms intervals
      distanceFlashIntervalMs = constrain(rate, 10, 500);
    }

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");
    return distance;
  }

  return -1.0;
}

void updateDistanceIndicator() {
  const bool warningActive =
    lastDistanceCm >= 0.0f && isDistanceOutOfRange(lastDistanceCm);

  if (!warningActive) {
    if (distanceWarningActive) {
      distanceLedsOn = false;
      digitalWrite(led1, LOW);
      digitalWrite(led2, LOW);
    }
    distanceWarningActive = false;
    return;
  }

  distanceWarningActive = true;
  const unsigned long now = millis();
  if (now - lastDistanceFlashAt >= distanceFlashIntervalMs) {
    lastDistanceFlashAt = now;
    distanceLedsOn = !distanceLedsOn;
    digitalWrite(led1, distanceLedsOn ? HIGH : LOW);
    digitalWrite(led2, distanceLedsOn ? HIGH : LOW);
  }
}

float calculateTiltDegrees() {
  if (!hasAccelerationSample) {
    return -1.0f;
  }

  return atan2f(
    sqrtf(x * x + z * z),
    -y
  ) * 180.0f / PI;
}

const char* calculateTiltStatus() {
  // The former -Y "Too forward" pose is now level; Z measures forward/back tilt.
  if (z > plusThreshold) {
    tiltWarningActive = true;
    return "Too forward";
  } else if (z < minusThreshold) {
    tiltWarningActive = true;
    return "Too backward";
  } else if (x < minusThreshold) {
    tiltWarningActive = true;
    return "Too right";
  } else if (x > plusThreshold) {
    tiltWarningActive = true;
    return "Too left";
  } else if (y > minusThreshold) {
    tiltWarningActive = true;
    return "Too backward";
  }

  tiltWarningActive = false;
  return "Level";
}

bool fallDetect() {
  const unsigned long now = millis();

  if (IMU.gyroscopeAvailable()) {
    float gyroX, gyroY, gyroZ;
    IMU.readGyroscope(gyroX, gyroY, gyroZ);
    const float rotationMagnitude = sqrtf(
      gyroX * gyroX + gyroY * gyroY + gyroZ * gyroZ
    );
    if (rotationMagnitude >= rotationThresholdDps) {
      highRotationAt = now;
      highRotationRecently = true;
    }
  }

  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    hasAccelerationSample = true;
    tiltDegrees = calculateTiltDegrees();
    tiltStatus = calculateTiltStatus();

    const float accelerationMagnitude = sqrtf(x * x + y * y + z * z);
    if (tiltDegrees > fallTiltThresholdDegrees) {
      fallDetectedUntil = now + fallAlertDurationMs;
      freeFallInProgress = false;
    } else if (accelerationMagnitude < freeFallThresholdG) {
      if (!freeFallInProgress) {
        freeFallStartedAt = now;
        freeFallInProgress = true;
      }
    } else if (
      accelerationMagnitude >= impactThresholdG &&
      ((freeFallInProgress &&
        now - freeFallStartedAt <= fallSequenceWindowMs) ||
       (highRotationRecently &&
        now - highRotationAt <= rotationWindowMs))
    ) {
      fallDetectedUntil = now + fallAlertDurationMs;
      freeFallInProgress = false;
    }
  }

  if (freeFallInProgress &&
      now - freeFallStartedAt > fallSequenceWindowMs) {
    freeFallInProgress = false;
  }
  if (highRotationRecently &&
      now - highRotationAt > rotationWindowMs) {
    highRotationRecently = false;
  }

  return (long)(fallDetectedUntil - now) > 0;
}

void resetFallDetection() {
  hasAccelerationSample = false;
  freeFallInProgress = false;
  highRotationRecently = false;
  tiltWarningActive = false;
  tiltDegrees = -1.0f;
  freeFallStartedAt = 0;
  highRotationAt = 0;
  fallDetectedUntil = 0;
  tiltStatus = "No IMU data";
  fallDetected = false;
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

bool parseNonNegativeDistance(String value, float& distance) {
  value.trim();
  if (value.length() == 0) {
    return false;
  }

  const char* start = value.c_str();
  char* end = nullptr;
  distance = strtof(start, &end);

  return end != start &&
    *end == '\0' &&
    isfinite(distance) &&
    distance >= 0.0f;
}

void setDistanceSettings(String value) {
  const int separator = value.indexOf(',');
  if (separator <= 0 || separator >= value.length() - 1) {
    Serial.println("Invalid distance settings; expected target,standard deviation.");
    return;
  }

  float target = 0.0f;
  float standardDeviation = 0.0f;
  if (!parseNonNegativeDistance(value.substring(0, separator), target) ||
      !parseNonNegativeDistance(value.substring(separator + 1), standardDeviation) ||
      !isfinite(target + standardDeviation)) {
    Serial.println("Distance and standard deviation must be non-negative finite values.");
    return;
  }

  targetDistanceCm = target;
  distanceStdDevCm = standardDeviation;
  Serial.print("Allowed distance range: ");
  Serial.print(minimumDistanceCm());
  Serial.print(" to ");
  Serial.print(maximumDistanceCm());
  Serial.println(" cm");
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
    "{\"distance_cm\":-1,\"average_cm\":-1,\"tilt_status\":\"No IMU data\",\"tilt_degrees\":-1,\"fall_detected\":false,\"out_of_range_count\":0}"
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

  resetFallDetection();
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
  fallDetected = fallDetect();
  updateDistanceIndicator();

  // Check for commands from the mobile app
  if (commandCharacteristic.written()) {
    String command = commandCharacteristic.value();
    handleCommand(command);
  }

  // Check for threshold adjustments from the mobile app
  if (thresholdCharacteristic.written()){
    String value = thresholdCharacteristic.value();
    setDistanceSettings(value);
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

    float distance = proxData();
    lastDistanceCm = distance;

    if (distance >= 0.0) {
      distanceSumCm += distance;
      distanceSampleCount++;

      if (isDistanceOutOfRange(distance)) {
        distanceOutOfRangeCount++;
      }
    }

    double averageDistanceCm = distanceSampleCount > 0
      ? distanceSumCm / distanceSampleCount
      : -1.0;

    if (tiltWarningActive) {
      Serial.println(tiltStatus);
      digitalWrite(led3, HIGH);
      digitalWrite(led4, HIGH);
      delay(10);
      digitalWrite(led3, LOW);
      digitalWrite(led4, LOW);
    }

    char payload[192];

    snprintf(
      payload,
      sizeof(payload),
      "{\"distance_cm\":%.1f,\"average_cm\":%.1f,\"tilt_status\":\"%s\",\"tilt_degrees\":%.1f,\"fall_detected\":%s,\"out_of_range_count\":%lu}",
      distance,
      averageDistanceCm,
      tiltStatus,
      tiltDegrees,
      fallDetected ? "true" : "false",
      distanceOutOfRangeCount
    );

    if (bleActive && BLE.connected()) {
      telemetryCharacteristic.writeValue(payload);

      Serial.print("Transmitting: ");
      Serial.println(payload);
    }
  }

}
