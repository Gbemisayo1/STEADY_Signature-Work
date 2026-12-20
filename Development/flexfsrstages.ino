#include <Wire.h>
#include <Adafruit_ADS1X15.h>

// Create ADS1115 object
Adafruit_ADS1115 ads;


// FLEX SENSOR PINS (Raspberry Pi Pico 2)
const int flexThumbPin = 26;
const int flexIndexPin = 27;
const int flexMiddlePin = 28;


// FSR SENSOR CHANNELS (ADS1115)
const int fsrMiddleChannel = 1;  // A1
const int fsrIndexChannel = 2;   // A2
const int fsrThumbChannel = 3;   // A3


// FLEX SENSOR READINGS
int thumbFlexReading = 0;
int indexFlexReading = 0;
int middleFlexReading = 0;


// FSR SENSOR READINGS
int16_t thumbFSRReading = 0;
int16_t indexFSRReading = 0;
int16_t middleFSRReading = 0;


// Number of readings to average
const int numberOfReadings = 10;


// Current stage label
String currentLabel = "not set";


void setup() {

  Serial.begin(115200);

  // Set Pico 2 ADC resolution
  analogReadResolution(12);


  // Set up I2C communication
  Wire.setSDA(4);
  Wire.setSCL(5);
  Wire.begin();


  // Start ADS1115
  if (!ads.begin(0x48, &Wire)) {
    Serial.println("ADS1115 not detected!");
    while (1);
  }


  // Set ADS1115 gain
  ads.setGain(GAIN_ONE);

  // Set ADS1115 sampling rate
  ads.setDataRate(RATE_ADS1115_860SPS);


  Serial.println("STEADY - Six Sensor Data Collection");

  Serial.println();
  Serial.println("Select cutting stage:");
  Serial.println("0 = APPROACH");
  Serial.println("1 = GRASP");
  Serial.println("2 = STABILIZE");

  Serial.println();

  Serial.println("time(ms),stage,thumb_FSR,thumb_flex,index_FSR,index_flex,middle_FSR,middle_flex");

}


void loop() {

  // Check for stage selection from Serial Monitor
  if (Serial.available() > 0) {

    char command = Serial.read();

    if (command == '0') {
      currentLabel = "APPROACH";
      Serial.println("Readings changed to APPROACH");
    }

    else if (command == '1') {
      currentLabel = "GRASP";
      Serial.println("Readings changed to GRASP");
    }

    else if (command == '2') {
      currentLabel = "STABILIZE";
      Serial.println("Readings changed to STABILIZE");
    }
  }


  // Reset total readings
  long thumbFlexTotal = 0;
  long indexFlexTotal = 0;
  long middleFlexTotal = 0;

  long thumbFSRTotal = 0;
  long indexFSRTotal = 0;
  long middleFSRTotal = 0;


  // Collect 10 readings from all six sensors
  for (int i = 0; i < numberOfReadings; i++) {

    // Read flex sensors directly from Pico 2
    thumbFlexTotal += analogRead(flexThumbPin);

    indexFlexTotal += analogRead(flexIndexPin);

    middleFlexTotal += analogRead(flexMiddlePin);


    // Read FSR sensors through ADS1115
    thumbFSRTotal += ads.readADC_SingleEnded(fsrThumbChannel);

    indexFSRTotal += ads.readADC_SingleEnded(fsrIndexChannel);

    middleFSRTotal += ads.readADC_SingleEnded(fsrMiddleChannel);

  }


  // Calculate average flex readings
  thumbFlexReading = thumbFlexTotal / numberOfReadings;

  indexFlexReading = indexFlexTotal / numberOfReadings;

  middleFlexReading = middleFlexTotal / numberOfReadings;


  // Calculate average FSR readings
  thumbFSRReading = thumbFSRTotal / numberOfReadings;

  indexFSRReading = indexFSRTotal / numberOfReadings;

  middleFSRReading = middleFSRTotal / numberOfReadings;


  // Print readings only after a stage has been selected
  if (currentLabel != "not set") {

    Serial.print(millis());
    Serial.print(",");

    Serial.print(currentLabel);
    Serial.print(",");


    // THUMB: FSR and Flex
    Serial.print(thumbFSRReading);
    Serial.print(",");

    Serial.print(thumbFlexReading);
    Serial.print(",");


    // INDEX: FSR and Flex
    Serial.print(indexFSRReading);
    Serial.print(",");

    Serial.print(indexFlexReading);
    Serial.print(",");


    // MIDDLE: FSR and Flex
    Serial.print(middleFSRReading);
    Serial.print(",");

    Serial.println(middleFlexReading);

  }


  // Short delay before next collection
  delay(100);

}

