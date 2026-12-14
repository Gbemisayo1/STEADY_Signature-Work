
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>

// OLED settings 
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Raspberry Pi Pico 2 I2C pins
#define SDA_PIN 4
#define SCL_PIN 5

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// ADS1115 Settings (used for fsr)
Adafruit_ADS1115 ads;

// FSR channels
const int fsrThumbChannel = 3;   // A3
const int fsrIndexChannel = 2;   // A2
const int fsrMiddleChannel = 1;  // A1

// Flex Sensor pins (uses raspberry pi directly)
const int flexThumbPin = 26;
const int flexIndexPin = 27;
const int flexMiddlePin = 28;

// Flex readings
int thumbFlexReading = 0;
int indexFlexReading = 0;
int middleFlexReading = 0;

// FSR readings
int16_t thumbFSRReading = 0;
int16_t indexFSRReading = 0;
int16_t middleFSRReading = 0;

// Number of readings to average
const int numberOfReadings = 10;

// Cutting stages 
const int TOTAL_STAGES = 3;

const char* stageNames[TOTAL_STAGES] = {
  "APPROACH",
  "GRASP",
  "STABILIZE"
};

// Current displayed stage
int currentStage = -1;

// Stage classification
const int UNKNOWN_STAGE = -1;
const int APPROACH = 0;
const int GRASP = 1;
const int STABILIZE = 2;

// Sensor thresholds 

// Thumb FSR
const int thumbFSRApproachMax = 11346;
const int thumbFSRGraspMax = 12152;

// Thumb flex
const int thumbFlexStabilizeMax = 225;
const int thumbFlexGraspMax = 231;

// Index FSR
const int indexFSRApproachMax = 11390;
const int indexFSRGraspMax = 12193;

// Index flex 
const int indexFlexApproachMax = 168;
const int indexFlexGraspMax = 179;

// Middle FSR
const int middleFSRApproachMax = 11273;
const int middleFSRGraspMax = 12052;

// Middle flex
const int middleFlexApproachMax = 515;
const int middleFlexGraspMax = 681;

// Stage score 
int approachScore = 0;
int graspScore = 0;
int stabilizeScore = 0;

// Minimum sensor reading duration to change the screen
const int minimumStageScore = 4;

// Alert setting 
bool alertActive = false;

// Stage transition
int candidateStage = -1;

unsigned long transitionStartTime = 0;

const unsigned long transitionDelay = 500;

// Start up setting  

unsigned long startupTime = 0;

const unsigned long startupDelay = 5000;

bool startupComplete = false;

// Smapling setting
unsigned long lastReadTime = 0;

const unsigned long sensorInterval = 100;

unsigned long lastPrintTime = 0;

const unsigned long printInterval = 500;


void setup() {

  Serial.begin(115200);

  delay(1500);

  // Set Pico ADC resolution
  analogReadResolution(12);


  // Initialise I2C
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();


  // Initialise OLED
  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    SCREEN_ADDRESS
  )) {

    Serial.println("OLED connection failed");

    while (true) {
      delay(100);
    }
  }


  // Initialise ADS1115
  if (!ads.begin(0x48, &Wire)) {

    Serial.println("ADS1115 connection failed");

    while (true) {
      delay(100);
    }
  }


  // ADS1115 gain
  ads.setGain(GAIN_ONE);

  // ADS1115 data rate
  ads.setDataRate(RATE_ADS1115_860SPS);


  // Serial information
  Serial.println("STEADY Automatic Stage Detection");

  Serial.println();

  Serial.println("Flex sensors: GP26, GP27, GP28");

  Serial.println("FSR sensors: A3, A2, A1");

  Serial.println();

  Serial.println("A = Display alert");

  Serial.println("C = Clear alert and return to stage");

  Serial.println();

  Serial.println(
    "time,thumb_FSR,thumb_flex,index_FSR,index_flex,middle_FSR,middle_flex,approach_score,grasp_score,stabilize_score,current_stage"
  );


  // Display home screen
  showHomeScreen();

  // Start 5-second countdown
  startupTime = millis();

}


void loop() {

  // Check serial commands
  checkSerialCommands();


  // Wait 5 seconds on home screen
  if (!startupComplete) {

    if (millis() - startupTime >= startupDelay) {

      startupComplete = true;

      Serial.println("Startup complete. Stage detection started.");

    }

    else {
      return;
    }
  }


  // Read and classify sensors
  if (millis() - lastReadTime >= sensorInterval) {

    lastReadTime = millis();

    readSensors();

    classifySensors();

    if (!alertActive) {
      updateCuttingStage();
    }
  }


  // Print sensor information
  if (millis() - lastPrintTime >= printInterval) {

    lastPrintTime = millis();

    printSensorData();
  }

}


void readSensors() {

  // Reset totals
  long thumbFlexTotal = 0;
  long indexFlexTotal = 0;
  long middleFlexTotal = 0;

  long thumbFSRTotal = 0;
  long indexFSRTotal = 0;
  long middleFSRTotal = 0;


  // Collect 10 readings from each sensor
  for (int i = 0; i < numberOfReadings; i++) {

    // Flex sensors
    thumbFlexTotal += analogRead(flexThumbPin);

    indexFlexTotal += analogRead(flexIndexPin);

    middleFlexTotal += analogRead(flexMiddlePin);


    // FSR sensor
    thumbFSRTotal += ads.readADC_SingleEnded(
      fsrThumbChannel
    );

    indexFSRTotal += ads.readADC_SingleEnded(
      fsrIndexChannel
    );

    middleFSRTotal += ads.readADC_SingleEnded(
      fsrMiddleChannel
    );

  }


  // Calculate average flex readings
  thumbFlexReading = thumbFlexTotal / numberOfReadings;

  indexFlexReading = indexFlexTotal / numberOfReadings;

  middleFlexReading = middleFlexTotal / numberOfReadings;


  // Calculate average FSR readings
  thumbFSRReading = thumbFSRTotal / numberOfReadings;

  indexFSRReading = indexFSRTotal / numberOfReadings;

  middleFSRReading = middleFSRTotal / numberOfReadings;

}

// classify thumb flex 
int classifyThumbFlex() {

  if (thumbFlexReading >= 232) {
    return APPROACH;
  }

  else if (thumbFlexReading >= 226 &&
           thumbFlexReading <= 231) {
    return GRASP;
  }

  else if (thumbFlexReading <= 225) {
    return STABILIZE;
  }

  return UNKNOWN_STAGE;
}

// Classify index flex 
int classifyIndexFlex() {

  if (indexFlexReading <= indexFlexApproachMax) {
    return APPROACH;
  }

  else if (indexFlexReading <= indexFlexGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}

// Classify middle flex 
int classifyMiddleFlex() {

  if (middleFlexReading <= middleFlexApproachMax) {
    return APPROACH;
  }

  else if (middleFlexReading <= middleFlexGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}

// Classify thumb FSR 
int classifyThumbFSR() {

  if (thumbFSRReading <= thumbFSRApproachMax) {
    return APPROACH;
  }

  else if (thumbFSRReading <= thumbFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}

// Classify index FSR 
int classifyIndexFSR() {

  if (indexFSRReading <= indexFSRApproachMax) {
    return APPROACH;
  }

  else if (indexFSRReading <= indexFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}

// Classify middle FSR 
int classifyMiddleFSR() {

  if (middleFSRReading <= middleFSRApproachMax) {
    return APPROACH;
  }

  else if (middleFSRReading <= middleFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


void addVote(int detectedStage, int weight) {

  if (detectedStage == APPROACH) {
    approachScore += weight;
  }

  else if (detectedStage == GRASP) {
    graspScore += weight;
  }

  else if (detectedStage == STABILIZE) {
    stabilizeScore += weight;
  }

}


void classifySensors() {

  // Reset scores
  approachScore = 0;
  graspScore = 0;
  stabilizeScore = 0;


  // Flex sensor votes 
  // Each flex sensor has weight 2

  addVote(classifyThumbFlex(), 2);

  addVote(classifyIndexFlex(), 2);

  addVote(classifyMiddleFlex(), 2);


  // FSR Sensor votes
  // Each FSR sensor has weight 1

  addVote(classifyThumbFSR(), 1);

  addVote(classifyIndexFSR(), 1);

  addVote(classifyMiddleFSR(), 1);

}


int determineNextStage() {

  int highestScore = approachScore;

  int winningStage = APPROACH;

  bool tied = false;


  // Check GRASP score
  if (graspScore > highestScore) {

    highestScore = graspScore;

    winningStage = GRASP;

    tied = false;
  }

  else if (graspScore == highestScore) {
    tied = true;
  }


  // Check STABILIZE score
  if (stabilizeScore > highestScore) {

    highestScore = stabilizeScore;

    winningStage = STABILIZE;

    tied = false;
  }

  else if (stabilizeScore == highestScore) {
    tied = true;
  }


  // Reject ties
  if (tied) {
    return UNKNOWN_STAGE;
  }


  // Require minimum score
  if (highestScore < minimumStageScore) {
    return UNKNOWN_STAGE;
  }


  return winningStage;

}


void updateCuttingStage() {

  int nextStage = determineNextStage();


  if (nextStage != UNKNOWN_STAGE &&
      nextStage != currentStage) {

    confirmStageChange(true, nextStage);
  }

  else {

    confirmStageChange(false, nextStage);
  }

}


void confirmStageChange(bool condition, int nextStage) {

  if (!condition) {

    candidateStage = -1;

    return;
  }


  // Start timer for a new candidate stage
  if (candidateStage != nextStage) {

    candidateStage = nextStage;

    transitionStartTime = millis();
  }


  // Confirm transition after 500 ms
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


void showHomeScreen() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextWrap(false);


  // Outer border
  display.drawRoundRect(
    2, 2, 124, 60, 5, SSD1306_WHITE
  );


  // Main title
  display.setTextSize(2);

  display.setCursor(28, 14);

  display.println("STEADY");


  // Divider
  display.drawLine(
    14, 37, 114, 37, SSD1306_WHITE
  );


  // Tagline
  display.setTextSize(1);

  display.setCursor(28, 43);

  display.println("YOUR CUTTING");


  display.setCursor(37, 53);

  display.println("ASSISTANT");


  display.display();

}


void showStage(int stageIndex) {

  display.clearDisplay();


  // Project name
  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  // Stage number
  display.setCursor(85, 0);

  display.print(stageIndex + 1);

  display.print("/");

  display.println(TOTAL_STAGES);


  // Separator
  display.drawLine(
    0, 14, 127, 14, SSD1306_WHITE
  );


  // Header
  display.setCursor(0, 23);

  display.println("CURRENT STAGE:");


  // Stage name
  display.setTextSize(2);

  display.setCursor(0, 42);

  display.println(stageNames[stageIndex]);


  display.display();

}


void showAlert() {

  display.clearDisplay();


  // Project name
  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  // Separator
  display.drawLine(
    0, 14, 127, 14, SSD1306_WHITE
  );


  // Alert heading
  display.setTextSize(2);

  display.setCursor(0, 21);

  display.println("ISSUE");


  display.setCursor(0, 39);

  display.println("DETECTED!");


  display.display();

}


void checkSerialCommands() {

  if (Serial.available() > 0) {

    char command = Serial.read();


    if (command == 'A' || command == 'a') {

      alertActive = true;

      candidateStage = -1;

      showAlert();

      Serial.println("Manual alert activated.");
    }


    else if (command == 'C' || command == 'c') {

      alertActive = false;

      candidateStage = -1;

      if (currentStage == -1) {
        showHomeScreen();
      }

      else {
        showStage(currentStage);
      }

      Serial.println("Alert cleared.");
    }

  }

}


void printSensorData() {

  Serial.print(millis());
  Serial.print(",");


  // THUMB
  Serial.print(thumbFSRReading);
  Serial.print(",");

  Serial.print(thumbFlexReading);
  Serial.print(",");


  // INDEX
  Serial.print(indexFSRReading);
  Serial.print(",");

  Serial.print(indexFlexReading);
  Serial.print(",");


  // MIDDLE
  Serial.print(middleFSRReading);
  Serial.print(",");

  Serial.print(middleFlexReading);
  Serial.print(",");


  // Stage scores
  Serial.print(approachScore);
  Serial.print(",");

  Serial.print(graspScore);
  Serial.print(",");

  Serial.print(stabilizeScore);
  Serial.print(",");


  // Current stage
  if (currentStage == -1) {
    Serial.println("HOME");
  }

  else {
    Serial.println(stageNames[currentStage]);
  }

}

