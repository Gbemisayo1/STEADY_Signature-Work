#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED DISPLAY SETTINGS
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// RASPBERRY PI PICO 2 I2C PINS
#define SDA_PIN 4
#define SCL_PIN 5

// OLED DISPLAY OBJECT
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);


// FLEX SENSOR PINS
const int thumbFlexPin = 26;
const int indexFlexPin = 27;
const int middleFlexPin = 28;


// CUTTING STAGES
const int TOTAL_STAGES = 3;

const char* stageNames[TOTAL_STAGES] = {
  "APPROACH",
  "GRASP",
  "STABILIZE"
};

int currentStage = -1;


// SENSOR READINGS
int thumbReading = 0;
int indexReading = 0;
int middleReading = 0;


// NUMBER OF READINGS TO AVERAGE
const int numberOfSamples = 10;


// FLEX POSITION CLASSIFICATION
enum FlexPosition {
  Flex_Unknown,
  Flex_Straight,
  Flex_SlightlyBent,
  Flex_FullyBent
};

FlexPosition thumbPosition = Flex_Unknown;
FlexPosition indexPosition = Flex_Unknown;
FlexPosition middlePosition = Flex_Unknown;

FlexPosition overallPosition = Flex_Unknown;


// ALERT STATUS
bool alertActive = false;


// TRANSITION SETTINGS
int candidateStage = -1;
unsigned long transitionStartTime = 0;

const unsigned long transitionDelay = 500;


// SENSOR SAMPLING SETTINGS
unsigned long lastReadTime = 0;
const unsigned long sensorInterval = 100;


// SERIAL MONITOR SETTINGS
unsigned long lastPrintTime = 0;
const unsigned long printInterval = 500;


// FUNCTION DECLARATIONS
void readSensors();
void classifySensors();
FlexPosition classifyFinger(int reading,
                             int straightMin, int straightMax,
                             int partialMin, int partialMax,
                             int fullMin, int fullMax);

FlexPosition classifyOverallPosition();
void updateCuttingStage();
void confirmStageChange(bool condition, int nextStage);

void showHomeScreen();
void showStage(int stageIndex);
void showAlert();

void checkSerialCommands();
void printSensorData();

const char* getPositionName(FlexPosition position);


// SETUP
void setup() {

  Serial.begin(115200);
  delay(1500);

  analogReadResolution(12);

  // INITIALISE I2C
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();


  // INITIALISE OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {

    Serial.println("OLED connection failed");

    while (true) {
      delay(100);
    }
  }


  // SERIAL MONITOR INFORMATION
  Serial.println("STEADY - Automatic Stage Detection");
  Serial.println();

  Serial.println("Available stages:");
  Serial.println("APPROACH, GRASP, STABILIZE");
  Serial.println();

  Serial.println("A = Display alert");
  Serial.println("C = Clear alert and return to stage");
  Serial.println();

  Serial.println("Time,Thumb,Index,Middle,Overall Position,Stage");


  // DISPLAY HOME SCREEN
  showHomeScreen();
}


// MAIN LOOP
void loop() {

  // CHECK SERIAL COMMANDS
  checkSerialCommands();


  // READ AND CLASSIFY SENSORS
  if (millis() - lastReadTime >= sensorInterval) {

    lastReadTime = millis();

    readSensors();

    classifySensors();


    // UPDATE STAGE IF NO ALERT IS ACTIVE
    if (!alertActive) {
      updateCuttingStage();
    }
  }


  // PRINT SENSOR INFORMATION
  if (millis() - lastPrintTime >= printInterval) {

    lastPrintTime = millis();

    printSensorData();
  }
}


// READ ALL THREE FLEX SENSORS
void readSensors() {

  long thumbTotal = 0;
  long indexTotal = 0;
  long middleTotal = 0;


  // COLLECT 10 READINGS FROM EACH SENSOR
  for (int i = 0; i < numberOfSamples; i++) {

    thumbTotal += analogRead(thumbFlexPin);

    indexTotal += analogRead(indexFlexPin);

    middleTotal += analogRead(middleFlexPin);

    delay(5);
  }


  // CALCULATE AVERAGE READINGS
  thumbReading = thumbTotal / numberOfSamples;

  indexReading = indexTotal / numberOfSamples;

  middleReading = middleTotal / numberOfSamples;
}


// CLASSIFY ONE FINGER
FlexPosition classifyFinger(
  int reading,
  int straightMin, int straightMax,
  int partialMin, int partialMax,
  int fullMin, int fullMax
) {

  if (reading >= straightMin && reading <= straightMax) {

    return Flex_Straight;
  }

  else if (reading >= partialMin && reading <= partialMax) {

    return Flex_SlightlyBent;
  }

  else if (reading >= fullMin && reading <= fullMax) {

    return Flex_FullyBent;
  }

  else {

    return Flex_Unknown;
  }
}


// CLASSIFY ALL THREE FINGERS
void classifySensors() {

  // THUMB
  thumbPosition = classifyFinger(
    thumbReading,
    199, 214,
    225, 280,
    315, 384
  );


  // INDEX
  indexPosition = classifyFinger(
    indexReading,
    146, 154,
    156, 171,
    174, 203
  );


  // MIDDLE
  middlePosition = classifyFinger(
    middleReading,
    154, 163,
    243, 283,
    315, 345
  );


  // DETERMINE OVERALL HAND POSITION
  overallPosition = classifyOverallPosition();
}


// TWO-OUT-OF-THREE CLASSIFICATION
FlexPosition classifyOverallPosition() {

  int straightCount = 0;
  int slightlyBentCount = 0;
  int fullyBentCount = 0;


  // COUNT STRAIGHT FINGERS
  if (thumbPosition == Flex_Straight) {
    straightCount++;
  }

  if (indexPosition == Flex_Straight) {
    straightCount++;
  }

  if (middlePosition == Flex_Straight) {
    straightCount++;
  }


  // COUNT SLIGHTLY BENT FINGERS
  if (thumbPosition == Flex_SlightlyBent) {
    slightlyBentCount++;
  }

  if (indexPosition == Flex_SlightlyBent) {
    slightlyBentCount++;
  }

  if (middlePosition == Flex_SlightlyBent) {
    slightlyBentCount++;
  }


  // COUNT FULLY BENT FINGERS
  if (thumbPosition == Flex_FullyBent) {
    fullyBentCount++;
  }

  if (indexPosition == Flex_FullyBent) {
    fullyBentCount++;
  }

  if (middlePosition == Flex_FullyBent) {
    fullyBentCount++;
  }


  // CHECK WHICH POSITION HAS AT LEAST TWO FINGERS
  if (straightCount >= 2) {

    return Flex_Straight;
  }

  else if (slightlyBentCount >= 2) {

    return Flex_SlightlyBent;
  }

  else if (fullyBentCount >= 2) {

    return Flex_FullyBent;
  }

  else {

    return Flex_Unknown;
  }
}


// UPDATE CUTTING STAGE
void updateCuttingStage() {

  int nextStage = -1;


  // STRAIGHT = APPROACH
  if (overallPosition == Flex_Straight) {

    nextStage = 0;
  }


  // SLIGHTLY BENT = GRASP
  else if (overallPosition == Flex_SlightlyBent) {

    nextStage = 1;
  }


  // FULLY BENT = STABILIZE
  else if (overallPosition == Flex_FullyBent) {

    nextStage = 2;
  }


  // CONFIRM STAGE CHANGE
  if (nextStage != -1 && nextStage != currentStage) {

    confirmStageChange(true, nextStage);
  }

  else {

    confirmStageChange(false, nextStage);
  }
}


// CONFIRM STAGE CHANGE
void confirmStageChange(bool condition, int nextStage) {

  if (!condition) {

    candidateStage = -1;

    return;
  }


  // START TIMER WHEN A NEW POSITION IS DETECTED
  if (candidateStage != nextStage) {

    candidateStage = nextStage;

    transitionStartTime = millis();
  }


  // CONFIRM AFTER 500 MS
  if (millis() - transitionStartTime >= transitionDelay) {

    if (currentStage != nextStage) {

      currentStage = nextStage;

      showStage(currentStage);

      Serial.print("Stage changed to: ");

      Serial.println(stageNames[currentStage]);
    }

    candidateStage = -1;
  }
}


// HOME SCREEN
void showHomeScreen() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextWrap(false);


  // OUTER BORDER
  display.drawRoundRect(2, 2, 124, 60, 5, SSD1306_WHITE);


  // MAIN TITLE
  display.setTextSize(2);

  display.setCursor(28, 14);

  display.println("STEADY");


  // DIVIDER
  display.drawLine(14, 37, 114, 37, SSD1306_WHITE);


  // TAGLINE
  display.setTextSize(1);

  display.setCursor(28, 43);

  display.println("YOUR CUTTING");

  display.setCursor(37, 53);

  display.println("ASSISTANT");


  display.display();
}


// DISPLAY CURRENT STAGE
void showStage(int stageIndex) {

  display.clearDisplay();


  // PROJECT NAME
  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  // STAGE NUMBER
  display.setCursor(85, 0);

  display.print(stageIndex + 1);

  display.print("/");

  display.println(TOTAL_STAGES);


  // SEPARATOR
  display.drawLine(0, 14, 127, 14, SSD1306_WHITE);


  // HEADER
  display.setCursor(0, 23);

  display.println("CURRENT STAGE:");


  // STAGE NAME
  display.setTextSize(2);

  display.setCursor(0, 42);

  display.println(stageNames[stageIndex]);


  display.display();
}


// ALERT SCREEN
void showAlert() {

  display.clearDisplay();

  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  display.drawLine(0, 14, 127, 14, SSD1306_WHITE);


  display.setTextSize(2);

  display.setCursor(0, 21);

  display.println("ISSUE");

  display.setCursor(0, 39);

  display.println("DETECTED!");


  display.display();
}


// CHECK SERIAL COMMANDS
void checkSerialCommands() {

  if (Serial.available() > 0) {

    char command = Serial.read();


    // ACTIVATE ALERT
    if (command == 'A' || command == 'a') {

      alertActive = true;

      candidateStage = -1;

      showAlert();

      Serial.println("Manual alert activated.");
    }


    // CLEAR ALERT
    else if (command == 'C' || command == 'c') {

      alertActive = false;

      candidateStage = -1;

      if (currentStage >= 0) {

        showStage(currentStage);
      }

      else {

        showHomeScreen();
      }

      Serial.println("Alert cleared.");
    }
  }
}


// GET POSITION NAME
const char* getPositionName(FlexPosition position) {

  if (position == Flex_Straight) {
    return "STRAIGHT";
  }

  else if (position == Flex_SlightlyBent) {
    return "SLIGHTLY_BENT";
  }

  else if (position == Flex_FullyBent) {
    return "FULLY_BENT";
  }

  else {
    return "UNCERTAIN";
  }
}


// PRINT SENSOR INFORMATION
void printSensorData() {

  Serial.print(millis());

  Serial.print(",");

  Serial.print(thumbReading);

  Serial.print(",");

  Serial.print(indexReading);

  Serial.print(",");

  Serial.print(middleReading);

  Serial.print(",");

  Serial.print(getPositionName(overallPosition));

  Serial.print(",");


  // DISPLAY CURRENT STAGE
  if (currentStage >= 0) {

    Serial.println(stageNames[currentStage]);
  }

  else {

    Serial.println("HOME");
  }
}
